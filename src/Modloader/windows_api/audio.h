#pragma once
#include <vector>
#include <optional>
#include <Modloader/macros.h>


namespace modloader::win::audio {
    // This is a struct holding the 18 bytes of WAVEFORMATEX + some more
    // unneeded bytes that Windows apparently needs in an opaque way
    struct IL2CPP_MODLOADER_DLLEXPORT OpaqueAudioFormat {
        std::vector<std::byte> data{};

        [[nodiscard]]
        std::optional<OpaqueAudioFormat> with_sample_rate(std::uint32_t sample_rate) const;
    };

    IL2CPP_MODLOADER_DLLEXPORT bool initialize_audio_hardware_api();
    IL2CPP_MODLOADER_DLLEXPORT bool uninitialize_windows_audio_api();
    IL2CPP_MODLOADER_DLLEXPORT std::optional<OpaqueAudioFormat> get_current_opaque_audio_format();
    IL2CPP_MODLOADER_DLLEXPORT bool apply_opaque_audio_format(const OpaqueAudioFormat& format);
}