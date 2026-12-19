#include <Core/api/system/message_provider.h>
#include <Modloader/app/methods/AkInitSettings.h>
#include <Modloader/app/methods/AkInitializationSettings.h>
#include <Modloader/app/methods/AkOutputSettings.h>
#include <Modloader/app/methods/AkSoundEngine.h>
#include <Modloader/app/methods/GameSettings.h>
#include <Modloader/app/methods/ToggleSettingsAction.h>
#include <Modloader/app/methods/AkWwiseInitializationSettings_WwiseOutputDeviceOverrideSettings.h>
#include <Modloader/app/methods/Game/UI_Hints.h>
#include <Modloader/interception_macros.h>
#include <Modloader/windows_api/detours.h>


namespace {
    using namespace app::classes;

    /**
     * The third attempt of fixing the recently appearing (approx. August 2026)
     * audio engine crash.
     *
     * It turns out the MSSpatial ("Microsoft Spatial Sound" aka "Windows Spatial Sound")
     * plugin used in this game does not have boundary checks in some memory writes.
     * With some recent version of Windows the Windows API for listing audio endpoints
     * returns no or guessed sample rates for some devices first, and only later returns
     * the actual sample rates for the devices when polling again.
     *
     * The issue is that the MSSpatial plugin allocates its buffer only once. The buffer
     * size depends on the mix sample rate at initialization time of the plugin. When the
     * mix sample rate changes later, the plugin will happily just write past its buffer
     * and there's a good chance that there is some Wwise audio memory pool there, which
     * corrupts that and causes the crash.
     *
     * The MSSpatial plugin always initializes its buffer, so just disabling Windows
     * Spatial Audio in the game settings was not an option. This patch prevents it
     * from loading and makes sure the game bever switches to the spatial audio bus.
     * (tbh I never heard a difference between Spatial and "Normal" audio anyway(?))
     */

    app::AKRESULT__Enum (*(next_aksoundengine_register_plugin_dll))(wchar_t* dll_name, wchar_t* dll_path) = nullptr;
    app::AKRESULT__Enum aksoundengine_register_plugin_dll(wchar_t* dll_name, wchar_t* dll_path) {
        if (std::wcscmp(dll_name, L"MSSpatial") == 0) {
            return app::AKRESULT__Enum::AK_Success;
        }

        return next_aksoundengine_register_plugin_dll(dll_name, dll_path);
    }

    IL2CPP_INTERCEPT(app::AKRESULT__Enum, AkSoundEngine, Init, app::AkInitializationSettings* settings) {
        *reinterpret_cast<void**>(&next_aksoundengine_register_plugin_dll) = reinterpret_cast<void*>(
            modloader::win::memory::resolve_ak_sound_engine_rva(0x68260)
        );

        modloader::win::detours::start_transaction();
        modloader::win::detours::do_intercept(
            "Manual AkSoundEngine_RegisterPluginDLL",
            reinterpret_cast<void**>(&next_aksoundengine_register_plugin_dll),
            reinterpret_cast<void*>(&aksoundengine_register_plugin_dll)
        );
        modloader::win::detours::commit("AkSoundEngine intercept");

        const auto init_settings = AkInitializationSettings::get_initSettings(settings);
        const auto output_settings = AkInitSettings::get_settingsMainOutput(init_settings);

        // Set the default output shareset to the System (non-Spatial) one
        AkOutputSettings::set_audioDeviceShareset(output_settings, AkSoundEngine::GetIDFromString(il2cpp::string_new("System")));

        return next::AkSoundEngine::Init(settings);
    }

    // Don't enable it if a wwiseOutputOverride.json exists in LocalLow
    IL2CPP_INTERCEPT(app::AkWwiseInitializationSettings_WwiseOutputDeviceOverrideSettings_OutputSettings*, AkWwiseInitializationSettings_WwiseOutputDeviceOverrideSettings, LoadOutputSettings) {
        const auto result = next::AkWwiseInitializationSettings_WwiseOutputDeviceOverrideSettings::LoadOutputSettings();
        result->fields.WindowsSpatialEnabled = false;
        return result;
    }

    // Prevent toggling in game options and show a hint
    IL2CPP_INTERCEPT(void, ToggleSettingsAction, Perform, app::ToggleSettingsAction* this_ptr, app::IContext* context) {
        if (this_ptr->fields.Setting == app::ToggleSettingsAction_SettingType__Enum::WindowsSpatial) {
            Game::UI_Hints::Show(
                core::api::system::create_message_provider("Windows Spatial Audio was removed from\nthe game to prevent crashes."),
                app::HintLayer__Enum::HintZone,
                3.f,
                app::Vector3()
            );
            return;
        }

        next::ToggleSettingsAction::Perform(this_ptr, context);
    }

    // Other, more exotic paths (e.g. debug menu)
    IL2CPP_INTERCEPT(void, GameSettings, set_SpatialAudioEnabled, app::GameSettings* this_ptr, bool value) {
        next::GameSettings::set_SpatialAudioEnabled(this_ptr, false);
    }
} // namespace
