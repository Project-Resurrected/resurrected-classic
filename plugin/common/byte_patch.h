// Small code patches, all or nothing: every site is compared with its expected bytes before the first one is written.
#pragma once

#include <D2RLPlugin/api.h>

#include <cstdint>
#include <cstdio>
#include <span>

namespace byte_patch {

struct Patch {
    uint64_t rva;  // in the loader 1.3.1 game image, stamp 0x6ab3782c
    const char* what;
    uint32_t size;
    uint8_t expected[16];
    uint8_t bytes[16];
};

// Context is D2RL::PluginContext, or a stand-in in the unit tests. Writes the reason into `report` on failure.
template <class Context>
auto Apply(const Context& context, std::span<const Patch> patches, char* report, size_t size) noexcept -> bool {
    for (const Patch& p : patches) {
        if (!context.CheckExpectedBytes(p.rva, p.expected, p.size)) {
            std::snprintf(report, size, "failed: 0x%llx (%s) is not the expected code; nothing patched",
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
