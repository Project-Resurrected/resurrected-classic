// conviction: Conviction takes a percent of a monster's fire, lightning and cold resistance, as in 1.06b.
//
// 1.06b D2Game 0x6fd49aa0, run on each pulse for each target: it drops the aura's older state, reads the resistance that is
// left and sets -(percent x resistance / 100). So a positive resistance never falls below 0, one that Lower Resist made
// negative comes a little closer to 0, and no monster is spared at 100. A player loses the percent of the "maximum
// resistance" stats instead, which only gear gives.
// D2R 0x5616f0 puts the aura's stats on one target as flat values. This lets it do the armor and sets the three resistances
// afterwards. The skill row must give the 1.06b percent (-dm34 over 20 and 65); until then the percent is D2R's.
#include <D2RLPlugin/api.h>

#include "d2r.h"

#include <cstdint>
#include <cstdio>

namespace conviction {

// The stat's value on the aura's list. `resist` is the target's total without the aura.
auto Change(int32_t resist, int32_t percent) noexcept -> int32_t {
    return -(percent * resist) / 100;
}

namespace {

constexpr uint64_t Rva = 0x5616f0;
constexpr uint8_t Entry[] = {0x40, 0x55, 0x56, 0x41, 0x54, 0x41, 0x55, 0x41, 0x56, 0x41, 0x57, 0x48,
                             0x8d, 0x6c, 0x24, 0xd1, 0x48, 0x81, 0xec, 0x88, 0x00, 0x00, 0x00};
constexpr int32_t SkillConviction = 123;
constexpr int ContextGame = 0x00, ContextAura = 0x18;
constexpr int AuraSkill = 0x04, AuraStats = 0x14, AuraValues = 0x4c, AuraList = 0x88;  // the callers pass a copy per target
constexpr int AuraStatCount = 6;
constexpr int32_t Resists[] = {39, 41, 43};  // fire, lightning, cold; the maximum of each is the next stat

using Fn = int64_t (*)(void* context, d2r::Unit* target) noexcept;
using ListStatFn = int32_t (*)(uint32_t dataFlag, void* list, int32_t stat, int32_t layer) noexcept;
using SetListStatFn = void (*)(uint32_t dataFlag, void* list, int32_t stat, int32_t value, int32_t layer) noexcept;
Fn g_original = nullptr;

auto Hooked(void* context, d2r::Unit* target) noexcept -> int64_t {
    uint8_t* const aura = d2r::At<uint8_t*>(context, ContextAura);
    if (d2r::At<int32_t>(aura, AuraSkill) != SkillConviction) {
        return g_original(context, target);
    }
    auto* const values = reinterpret_cast<int32_t*>(aura + AuraValues);
    int32_t percent[3] = {};
    for (int i = 0; i < AuraStatCount; ++i) {
        for (int k = 0; k < 3; ++k) {
            if (d2r::At<int32_t>(aura, AuraStats + 4 * i) == Resists[k]) {
                percent[k] = -values[i];
                values[i] = 0;  // D2R skips the stat
            }
        }
    }
    const int64_t applied = g_original(context, target);
    const int32_t type = d2r::At<int32_t>(target, d2r::rva::UnitType);
    if (applied == 0 || type < 0 || type > 1) {
        return applied;
    }
    void* const list = d2r::At<void*>(aura, AuraList);
    const uint32_t dataFlag = d2r::DataFlag(d2r::At<d2r::Game*>(context, ContextGame));
    for (int k = 0; k < 3; ++k) {
        if (percent[k] == 0) {
            continue;
        }
        const int32_t stat = Resists[k] + (type == 0 ? 1 : 0);
        const int32_t old = d2r::Engine<ListStatFn>(d2r::rva::ListStatValue)(dataFlag, list, stat, 0);
        const int32_t change = Change(d2r::api.unitStat(target, stat, 0) - old, percent[k]);
        if (change != old) {
            d2r::Engine<SetListStatFn>(d2r::rva::SetListStat)(dataFlag, list, stat, change, 0);
        }
    }
    return applied;
}

}  // namespace
}  // namespace conviction

void InstallConviction(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    using namespace conviction;
    const bool ok = context->InstallInlineHook(Rva, Entry, sizeof(Entry), Hooked, &g_original);
    std::snprintf(report, size, ok ? "on: Conviction takes a percent of the resistance" : "failed: 0x%llx is not the expected code",
                  static_cast<unsigned long long>(Rva));
}
