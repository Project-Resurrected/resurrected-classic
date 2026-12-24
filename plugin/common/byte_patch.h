// Small code patches, all or nothing: every site is compared with its expected bytes before the first one is written, and must
// not lie in a function the loader has replaced, where nothing runs any more.
#pragma once

#include <D2RLPlugin/api.h>

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <span>

namespace byte_patch {

struct Patch {
    uint64_t rva;  // in the loader 1.3.1 game image, stamp 0x6ab3782c
    const char* what;
    uint32_t size;
    uint8_t expected[64];
    uint8_t bytes[64];
};

// True when the function around `rva` never runs: D2RLoader puts its own in its place with `jmp [slot]` at the entry, and keeps
// all those slots in the image's section .maho. A hook that still runs the original jumps elsewhere (the SDK's to memory outside
// the image, the loader's 0x904b00 to code that comes back), so other jumps count as alive.
inline auto ReplacedByLoader(const uint8_t* image, uint64_t rva) noexcept -> bool {
    const auto read = [image](uint64_t at) noexcept {
        uint32_t value;
        std::memcpy(&value, image + at, sizeof(value));
        return value;
    };
    const uint64_t nt = read(0x3c), optional = nt + 24;
    const uint64_t functions = read(optional + 0x88), end = functions + read(optional + 0x8c) / 12 * 12;  // .pdata
    uint64_t function = functions;
    while (function < end && !(read(function) <= rva && rva < read(function + 4))) {
        function += 12;
    }
    if (function >= end) {
        return false;  // padding, or a function without a frame
    }
    for (uint64_t unwind = read(function + 8); (image[unwind] >> 3 & 4) != 0; unwind = read(function + 8)) {
        function = unwind + 4 + (image[unwind + 2] + 1u & ~1u) * 2;  // a part of a function names the one it belongs to
    }
    uint64_t entry = read(function);
    if (image[entry] == 0xe9) {
        entry += 5 + static_cast<int64_t>(static_cast<int32_t>(read(entry + 1)));
    }
    if (entry >= read(optional + 0x38) || image[entry] != 0xff || image[entry + 1] != 0x25) {
        return false;
    }
    const uint64_t slot = entry + 6 + static_cast<int64_t>(static_cast<int32_t>(read(entry + 2)));
    const uint64_t sections = optional + (read(nt + 20) & 0xffff);
    for (uint64_t s = sections; s < sections + (read(nt + 6) & 0xffff) * 40; s += 40) {
        if (std::memcmp(image + s, ".maho", 6) == 0) {
            return slot >= read(s + 12) && slot < read(s + 12) + static_cast<uint64_t>(read(s + 8));
        }
    }
    return false;
}

// Context is D2RL::PluginContext, or a stand-in in the unit tests. Writes the reason into `report` on failure.
template <class Context>
auto Apply(const Context& context, std::span<const Patch> patches, char* report, size_t size) noexcept -> bool {
    for (const Patch& p : patches) {
        if (!context.CheckExpectedBytes(p.rva, p.expected, p.size)) {
            std::snprintf(report, size, "failed: 0x%llx (%s) is not the expected code; nothing patched",
                          static_cast<unsigned long long>(p.rva), p.what);
            return false;
        }
        if (ReplacedByLoader(reinterpret_cast<const uint8_t*>(context.exeBase), p.rva)) {
            std::snprintf(report, size, "failed: 0x%llx (%s) is in a function the loader replaced, so it never runs; nothing patched",
                          static_cast<unsigned long long>(p.rva), p.what);
            return false;
        }
    }
    for (const Patch& p : patches) {
        if (!context.PatchBytes(p.rva, p.expected, p.size, p.bytes, p.size)) {
            std::snprintf(report, size, "failed: 0x%llx (%s) could not be written; earlier sites stay patched",
                          static_cast<unsigned long long>(p.rva), p.what);
            return false;
        }
    }
    return true;
}

}  // namespace byte_patch
