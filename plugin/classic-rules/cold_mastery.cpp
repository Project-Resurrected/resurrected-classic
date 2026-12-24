// coldmastery: Cold Mastery takes a percent off the target's cold resistance, as in 1.06b.
//
// 1.06b D2Game 0x6fd1be60: a cold resistance above 0 becomes resist - percent x resist / 100, before the difficulty penalty
// and the caps, for every target, also at 100 and more. The percent is D2Common 0x6fdcefc0: 23 at level 1, 85 at level 20.
// D2R 0x44f8b0 subtracts the stat instead, skips monsters at 100 or more and takes a fifth when their base is that high.
// The skill row must give stat 335 the 1.06b percent (dm12 over 10 and 100). Hook site from Resurrected 09.
#include <D2RLPlugin/api.h>

#include "d2r.h"

#include <cstdint>
#include <cstdio>

namespace cold_mastery {

constexpr int32_t ColdPierce = 335;  // passive_cold_pierce

auto Apply(int32_t resist, int32_t percent) noexcept -> int32_t {
    return resist < 1 ? resist : resist - percent * resist / 100;
}

namespace {

constexpr uint64_t Rva = 0x44f8b0;
constexpr uint8_t Entry[] = {0x40, 0x53, 0x55, 0x56, 0x41, 0x57, 0x48, 0x81, 0xec, 0xc8, 0x00, 0x00, 0x00};
constexpr int ContextAttacker = 0x10, RowStat = 0x10;

using Fn = int32_t (*)(void* context, const void* row, int32_t resist) noexcept;
Fn g_original = nullptr;

auto Hooked(void* context, const void* row, int32_t resist) noexcept -> int32_t {
    if (d2r::At<int32_t>(row, RowStat) != ColdPierce) {
        return g_original(context, row, resist);
    }
    return Apply(resist, d2r::api.unitStat(d2r::At<d2r::Unit*>(context, ContextAttacker), ColdPierce, 0));
}

}  // namespace
}  // namespace cold_mastery

void InstallColdMastery(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    using namespace cold_mastery;
    const bool ok = context->InstallInlineHook(Rva, Entry, sizeof(Entry), Hooked, &g_original);
    std::snprintf(report, size, ok ? "on: Cold Mastery takes a percent of the resistance" : "failed: 0x%llx is not the expected code",
                  static_cast<unsigned long long>(Rva));
}
