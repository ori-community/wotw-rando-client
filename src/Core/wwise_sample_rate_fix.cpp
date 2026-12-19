#include <Modloader/app/methods/AkSoundEngine.h>
#include <Modloader/interception_macros.h>
#include <Modloader/modloader.h>
#include <assert.h>
#include <thread>

namespace {
    using namespace app::classes;

    /**
     * This is the 2nd attempt of a Wwise crash fix. The first one assumed that
     * having the default audio device on a sample rate != 48 kHz was the issue and
     * corrected that.
     * It turned out that the crash can also happen when a non 48 kHz device (= active
     * audio endpoint) is present. It doesn't need to be the default audio device.
     *
     * This fix still only fixes the symptom. The reason *why* this started happening
     * remains unknown for now.
     * Apparently, the Wwise allocator can return a memory block that has not been allocated
     * properly before. Sometimes it works if that memory block has "good" uninitialized
     * data. If it doesn't, it crashes. This fix checks whether the memory block that would
     * be returned from the allocator is valid, and returns nullptr if it isn't.
     * Wwise seems(?) fine with that.
     */

    extern "C" {
        std::size_t wwise_allocator_continue_address = 0;
        std::size_t wwise_allocator_end_address = 0;
    }

    constexpr uintptr_t WWISE_ALLOCATOR_PATCH_RVA = 0x52327; // unlink instructions
    constexpr uintptr_t WWISE_ALLOCATOR_CONTINUE_RVA = 0x52337; // normal flow after unlink
    constexpr uintptr_t WWISE_ALLOCATOR_END_RVA = 0x52297; // function epilogue (returns rax)
    constexpr size_t PATCH_SIZE = 16;

    // clang-format off
    const uint8_t EXPECTED_ORIGINAL[PATCH_SIZE] = {
        0x49, 0x8B, 0x50, 0x10, // mov rdx, [r8+0x10]
        0x49, 0x8B, 0x40, 0x18, // mov rax, [r8+0x18]
        0x48, 0x89, 0x42, 0x18, // mov [rdx+0x18], rax
        0x48, 0x89, 0x50, 0x10, // mov [rax+0x10], rdx
    };
    // clang-format on

    // Entered via jmp from the patch below.
    extern "C" __attribute__((naked)) void wwise_patch() {
        __asm {
            mov rdx, [r8+10h] // rdx = free_next
            mov rax, [r8+18h] // rax = free_prev
            test rdx, rdx
            je corrupted
            test rax, rax
            je corrupted
            mov [rdx+18h], rax // free_next->free_prev = free_prev
            mov [rax+10h], rdx // free_prev->free_next = free_next
            mov rdi, [wwise_allocator_continue_address]
            jmp rdi
        corrupted:
            xor eax, eax // return NULL
            mov rdi, [wwise_allocator_end_address]
            jmp rdi
        }
    }

    IL2CPP_INTERCEPT(app::AKRESULT__Enum, AkSoundEngine, Init, app::AkInitializationSettings* settings) {
        const auto wwise_allocator_patch_address = modloader::win::memory::resolve_ak_sound_engine_rva(WWISE_ALLOCATOR_PATCH_RVA);

        assert(memcmp(reinterpret_cast<void*>(wwise_allocator_patch_address), EXPECTED_ORIGINAL, PATCH_SIZE) == 0);

        wwise_allocator_continue_address = modloader::win::memory::resolve_ak_sound_engine_rva(WWISE_ALLOCATOR_CONTINUE_RVA);
        wwise_allocator_end_address = modloader::win::memory::resolve_ak_sound_engine_rva(WWISE_ALLOCATOR_END_RVA);

        modloader::win::memory::modify_memory(wwise_allocator_patch_address, PATCH_SIZE, [](auto memory) {
            // 2 bytes mov rdi
            memory[0] = 0x48;
            memory[1] = 0xBF;
            // 8 bytes function pointer
            *reinterpret_cast<uintptr_t*>(&memory[2]) = reinterpret_cast<uintptr_t>(&wwise_patch);
            // 2 bytes jmp rdi
            memory[10] = 0xFF;
            memory[11] = 0xE7;
            // Fill rest with NOP
            std::fill(&memory[12], &memory[PATCH_SIZE], static_cast<uint8_t>(modloader::win::memory::Instruction::NOP));
        });

        return next::AkSoundEngine::Init(settings);
    }
} // namespace
