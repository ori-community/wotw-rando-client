#include <Modloader/app/methods/AkSoundEngine.h>
#include <Modloader/interception_macros.h>
#include <Modloader/modloader.h>
#include <Modloader/windows_api/audio.h>
#include <thread>

namespace {
    using namespace app::classes;

    /**
     * The following claims are based on a lot of trial and error and not on evidence
     * from code (because we don't have any symbols for AkSoundEngine.dll).
     *
     * It seems like Wwise aka AkSoundEngine crashes if it cannot output a stream with
     * a sampling rate of either 48 or 44.1 kHz.
     * This happens if
     *  1. It cannot acquire an exclusive output stream and
     *  2. the default sample rate of the shared output stream is not 48/44.1 kHz.
     *
     * The 1st can happen if either exclusive streams are disabled in the Windows settings
     * for the audio device or if other applications are playing audio output so no exclusive
     * stream is created.
     * The 2nd can only happen if the audio device supports sample rates above 48 kHz.
     *
     * This "fix" here is rather a workaround: It sets the shared stream sample rate to
     * 48/44.1 kHz before the audio engine initializes and sets it back to whatever it was
     * set to before when the game exits.
     *
     * I have not found a reason why this only started happening recently (around beginning
     * of 2026). I assume it's some change in Windows that resets the default sample rate
     * to the device maximum or some other change that prevents the Windows audio API to not
     * allow 48 kHz streams (or exclusive streams?) anymore. oriShrug
     */

    std::optional<modloader::win::audio::OpaqueAudioFormat> stored_previous_audio_format = std::nullopt;
    common::Droppable::ptr_t on_shutdown_droppable;

    bool try_set_sample_rate(std::uint32_t sample_rate) {
        const auto new_sample_rate = stored_previous_audio_format->with_sample_rate(sample_rate);

        if (!new_sample_rate.has_value()) {
            return false;
        }

        const auto result = modloader::win::audio::apply_opaque_audio_format(*new_sample_rate);

        if (result) {
            modloader::info("wwise_fix", std::format("Set default audio sample rate to {} Hz", sample_rate));
        } else {
            modloader::warn("wwise_fix", std::format("Failed to set default audio sample rate to {} Hz", sample_rate));
        }

        return result;
    }

    IL2CPP_INTERCEPT(app::AKRESULT__Enum, AkSoundEngine, Init, app::AkInitializationSettings* settings) {
        if (modloader::win::audio::initialize_audio_hardware_api()) {
            modloader::info("wwise_fix", "Fetching current audio device format");
            stored_previous_audio_format = modloader::win::audio::get_current_opaque_audio_format();

            if (stored_previous_audio_format.has_value()) {
                const auto reset_and_uninitialize_audio = [] {
                    modloader::info("wwise_fix", "Reverting audio format");
                    modloader::win::audio::apply_opaque_audio_format(*stored_previous_audio_format);
                    modloader::win::audio::uninitialize_windows_audio_api();
                };

                if (try_set_sample_rate(48000) || try_set_sample_rate(44100)) {
                    on_shutdown_droppable = modloader::event_bus().on<modloader::events::Shutdown>([=](auto) {
                        reset_and_uninitialize_audio();
                    });
                } else {
                    reset_and_uninitialize_audio();
                }
            } else {
                modloader::info("wwise_fix", "Could not fetch current audio format, not applying crash fix and hoping for the best");
                modloader::win::audio::uninitialize_windows_audio_api();
            }
        } else {
            modloader::warn("wwise_fix", "Failed to initialize Windows Audio API, cannot apply Wwise crash fix");
        }

        return next::AkSoundEngine::Init(settings);
    }
}