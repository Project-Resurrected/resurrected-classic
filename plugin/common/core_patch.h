// Patches in D2RCore.dll, the loader's own DLL, which runs its own copies of some game functions. The plugin API patches only
// the game image, so this does it by hand: at plugin load, before a game exists, and only on the loader 1.3.1 build.
#pragma once

#include <cstdint>
#include <cstdio>
#include <cstring>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

namespace core_patch {

constexpr uint32_t Stamp = 0x6ab37824;  // loader 1.3.1-beta

// The module's base, or null with the reason in `report`.
inline auto Base(char* report, size_t size) noexcept -> uint8_t* {
    auto* base = reinterpret_cast<uint8_t*>(GetModuleHandleW(L"D2RCore.dll"));
    if (base == nullptr) {
        std::snprintf(report, size, "failed: D2RCore.dll is not loaded");
        return nullptr;
    }
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(base + reinterpret_cast<const IMAGE_DOS_HEADER*>(base)->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE || nt->FileHeader.TimeDateStamp != Stamp) {
        std::snprintf(report, size, "failed: D2RCore.dll is not the loader 1.3.1 build");
        return nullptr;
    }
    return base;
}

// Keeps this plugin loaded: D2RCore holds a pointer to `function` from now on.
inline auto Pin(const void* function) noexcept -> bool {
    HMODULE self = nullptr;
    return GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
                              static_cast<LPCWSTR>(function), &self) != 0;
}

inline auto Write(uint8_t* at, const void* bytes, size_t size) noexcept -> bool {
    DWORD old = 0;
    if (!VirtualProtect(at, size, PAGE_EXECUTE_READWRITE, &old)) {
        return false;
    }
    std::memcpy(at, bytes, size);
    VirtualProtect(at, size, old, &old);
    FlushInstructionCache(GetCurrentProcess(), at, size);
    return true;
}

}  // namespace core_patch
