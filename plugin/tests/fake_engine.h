// Stand-ins for the game's functions: an empty image that jumps to the test's own function at each address it is given.
#pragma once

#include "d2r.h"

#include <windows.h>

#include <cstring>

namespace fake_engine {

inline auto Image() -> uint8_t* {
    static auto* image = static_cast<uint8_t*>(VirtualAlloc(nullptr, 0x600000, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE));
    d2r::imageBase = reinterpret_cast<uint64_t>(image);
    return image;
}

template <class Fn>
void Set(uint64_t rva, Fn* function) {
    uint8_t code[] = {0x48, 0xb8, 0, 0, 0, 0, 0, 0, 0, 0, 0xff, 0xe0};  // mov rax,function / jmp rax
    std::memcpy(code + 2, &function, sizeof(function));
    std::memcpy(Image() + rva, code, sizeof(code));
}

}  // namespace fake_engine
