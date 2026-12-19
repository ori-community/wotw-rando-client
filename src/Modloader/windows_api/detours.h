#pragma once

#include <Modloader/macros.h>
#include <string>

namespace modloader::win::detours {
    IL2CPP_MODLOADER_DLLEXPORT void start_transaction();
    IL2CPP_MODLOADER_DLLEXPORT void* do_intercept(const std::string& debug, void** original_pointer, void* intercept_pointer);
    IL2CPP_MODLOADER_DLLEXPORT void undo_intercept(void** original_pointer, void* intercept_pointer);
    IL2CPP_MODLOADER_DLLEXPORT void commit(std::string_view what);
} // namespace modloader::win::detours
