// Engine addresses found by a unique byte pattern when the plugin loads (the toolkit's sigscan), never by a fixed address.
// An address that is not found exactly once leaves the whole part off.
#pragma once

#include "byte_patch.h"
#include "d2r.h"

#include <span>

namespace sig_patch {

using Entry = sigscan::Entry;
using sigscan::Kind;

// Finds every entry in the running image, without the toolkit's cache of known addresses.
inline auto Resolve(uint64_t exeBase, std::span<Entry* const> entries, char* report, size_t size) noexcept -> bool {
    sigscan::Resolve(entries.data(), entries.size(), exeBase, nullptr, 0);
    for (const Entry* entry : entries) {
        if (entry->state != sigscan::State::Ok) {
            std::snprintf(report, size, "failed: no signature match for %s (%s); nothing patched", entry->name,
                          sigscan::StateText(entry->state));
            return false;
        }
    }
    return true;
}

// `bytes` replace the `expected` ones at an address found by its entry.
struct Site {
    Entry* at;
    uint32_t size;
    uint8_t expected[64];
    uint8_t bytes[64];
};

// All or nothing, like byte_patch::Apply. The entries must be resolved.
template <class Context, size_t N>
auto Apply(const Context& context, const Site (&sites)[N], char* report, size_t size) noexcept -> bool {
    byte_patch::Patch patches[N] {};
    for (size_t i = 0; i < N; ++i) {
        patches[i].rva = sites[i].at->rva;
        patches[i].what = sites[i].at->name;
        patches[i].size = sites[i].size;
        std::memcpy(patches[i].expected, sites[i].expected, sizeof(patches[i].expected));
        std::memcpy(patches[i].bytes, sites[i].bytes, sizeof(patches[i].bytes));
    }
    return byte_patch::Apply(context, std::span<const byte_patch::Patch>(patches), report, size);
}

}  // namespace sig_patch
