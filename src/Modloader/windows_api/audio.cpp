#include <initguid.h>

#include <Modloader/windows_api/audio.h>
#include <audioendpoints.h>
#include <mmdeviceapi.h>
#include <propvarutil.h>
#include <thread>
#include <windows.h> // Full Windows API is needed

#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "propsys.lib")
#pragma comment(lib, "mmdevapi.lib")
#pragma comment(lib, "uuid.lib")

namespace modloader::win::audio {
    namespace {
        struct AudioFormat {
            std::vector<std::byte> data;

            static AudioFormat copy_from_opaque_format(const OpaqueAudioFormat& opaque_audio_format) {
                return AudioFormat{
                    .data = opaque_audio_format.data,
                };
            }

            static AudioFormat from_opaque_format(OpaqueAudioFormat&& opaque_audio_format) {
                return AudioFormat{
                    .data = std::move(opaque_audio_format.data),
                };
            }

            WAVEFORMATEX* get_view() { return reinterpret_cast<WAVEFORMATEX*>(data.data()); }

            AudioFormat& set_sample_rate(std::uint32_t sample_rate) {
                const auto view = get_view();
                view->nSamplesPerSec = sample_rate;
                view->nAvgBytesPerSec = sample_rate * view->nBlockAlign;
                return *this;
            }

            OpaqueAudioFormat into_opaque_audio_format() {
                return OpaqueAudioFormat{
                    .data = std::move(data),
                };
            }
        };

        bool com_library_initialized = false;
        IMMDeviceEnumerator* device_enumerator = nullptr;
        IMMDevice* audio_endpoint = nullptr;

        bool initialize_com_library_if_uninitialized() {
            if (com_library_initialized) {
                return true;
            }

            HRESULT result = CoInitializeEx(nullptr, COINIT_MULTITHREADED);

            if (FAILED(result)) {
                return false;
            }

            com_library_initialized = true;
            return true;
        }

        void uninitialize_com_library_if_initialized() {
            if (!com_library_initialized) {
                return;
            }

            CoUninitialize();
        }

        std::optional<AudioFormat> get_current_audio_format() {
            AudioFormat format;
            IPropertyStore* property_store = nullptr;
            HRESULT result = audio_endpoint->OpenPropertyStore(STGM_READ, &property_store);
            if (FAILED(result)) {
                return std::nullopt;
            }

            PROPVARIANT property_value;
            PropVariantInit(&property_value);
            result = property_store->GetValue(PKEY_AudioEngine_DeviceFormat, &property_value);
            if (SUCCEEDED(result)) {
                if (property_value.vt == VT_BLOB && property_value.blob.pBlobData && property_value.blob.cbSize >= sizeof(WAVEFORMATEX)) {
                    const auto blob_data = reinterpret_cast<std::byte*>(property_value.blob.pBlobData);
                    format.data.assign(blob_data, blob_data + property_value.blob.cbSize);
                } else {
                    return std::nullopt;
                }
            }

            PropVariantClear(&property_value);
            property_store->Release();

            return format;
        }

        bool refresh_default_audio_format() {
            IAudioEndpointFormatControl* format_control = nullptr;
            HRESULT result = audio_endpoint->Activate(__uuidof(IAudioEndpointFormatControl), CLSCTX_ALL, nullptr, reinterpret_cast<void**>(&format_control));

            if (SUCCEEDED(result) && format_control) {
                result = format_control->ResetToDefault(ENDPOINT_FORMAT_RESET_MIX_ONLY);
            }

            if (format_control) {
                format_control->Release();
            }

            return SUCCEEDED(result);
        }

        bool apply_audio_format(const AudioFormat& format) {
            IPropertyStore* property_store = nullptr;
            HRESULT result = audio_endpoint->OpenPropertyStore(STGM_READWRITE, &property_store);
            if (FAILED(result)) {
                return false;
            }

            PROPVARIANT property_value;
            PropVariantInit(&property_value);
            property_value.vt = VT_BLOB;
            property_value.blob.cbSize = static_cast<ULONG>(format.data.size());
            property_value.blob.pBlobData = static_cast<BYTE*>(CoTaskMemAlloc(format.data.size()));
            if (property_value.blob.pBlobData) {
                memcpy(property_value.blob.pBlobData, format.data.data(), format.data.size());
                result = property_store->SetValue(PKEY_AudioEngine_DeviceFormat, property_value);
                if (SUCCEEDED(result)) {
                    result = property_store->Commit();
                }
            } else {
                result = E_OUTOFMEMORY;
            }

            PropVariantClear(&property_value);
            property_store->Release();

            return SUCCEEDED(result) && refresh_default_audio_format();
        }
    } // namespace

    std::optional<OpaqueAudioFormat> OpaqueAudioFormat::with_sample_rate(std::uint32_t sample_rate) const {
        OpaqueAudioFormat copy = *this;
        return AudioFormat::from_opaque_format(std::move(copy)).set_sample_rate(sample_rate).into_opaque_audio_format();
    }

    bool initialize_audio_hardware_api() {
        initialize_com_library_if_uninitialized();

        if (!audio_endpoint || !device_enumerator) {
            uninitialize_windows_audio_api();
        }

        HRESULT result = CoCreateInstance(
            __uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator), reinterpret_cast<void**>(&device_enumerator)
        );
        if (FAILED(result)) {
            return false;
        }

        result = device_enumerator->GetDefaultAudioEndpoint(eRender, eMultimedia, &audio_endpoint);

        return SUCCEEDED(result);
    }

    bool uninitialize_windows_audio_api() {
        if (!audio_endpoint || !device_enumerator) {
            return false;
        }

        if (audio_endpoint) {
            audio_endpoint->Release();
        }

        if (device_enumerator) {
            device_enumerator->Release();
        }

        uninitialize_com_library_if_initialized();

        return true;
    }

    std::optional<OpaqueAudioFormat> get_current_opaque_audio_format() {
        auto format = get_current_audio_format();

        if (!format.has_value()) {
            return std::nullopt;
        }

        return format->into_opaque_audio_format();
    }

    bool apply_opaque_audio_format(const OpaqueAudioFormat& format) {
        return apply_audio_format(AudioFormat::copy_from_opaque_format(format));
    }
} // namespace modloader::win::audio
