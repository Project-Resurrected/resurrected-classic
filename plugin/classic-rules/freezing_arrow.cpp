// freezearrow: Freezing Arrow's blast carries the bow's damage to everyone in it, as in 1.06b.
//
// 1.06b D2Game 0x6fccf2d0, the arrow's hit: one roll of the missile's physical damage (stats 21 and 22) and one of its cold
// damage go to every enemy within Param1, and the return value 1 leaves out the arrow's own hit, so the struck enemy takes
// both once. Exploding Arrow (0x6fcceee0) differs: only fire in the blast and the bow's damage on the struck enemy, as in D2R.
//
// D2R 0x45ddb0 (pSrvHitFunc 4) makes missile 657 for the blast and returns 3: gone, and its own hit as well. 657 has the
// bow's damage in its stats through SrcDam of the skill, but 0x465d60 reads only the missile's element for a blast.
#include <D2RLPlugin/api.h>

#include "d2r.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>

namespace freezing_arrow {

// roll is 0 to high - low; percent is Enhanced Damage, which D2R keeps apart from the missile's damage
auto Physical(int32_t low, int32_t high, int32_t roll, int32_t percent) noexcept -> int32_t {
    const int32_t damage = std::min(low, high) + roll;
    return damage + static_cast<int32_t>(static_cast<int64_t>(damage) * std::max(percent, -90) / 100);
}

// bit 1 of a hit function's result: the missile's own damage follows
auto WithoutOwnHit(uint32_t result) noexcept -> uint32_t {
    return result & ~2u;
}

namespace {

constexpr uint64_t HitRva = 0x45ddb0, FillRva = 0x465d60;
constexpr uint8_t HitEntry[] = {0x40, 0x53, 0x56, 0x41, 0x56, 0x41, 0x57, 0x48, 0x81, 0xec, 0xe8, 0x00, 0x00, 0x00};
constexpr uint8_t FillEntry[] = {0x48, 0x89, 0x5c, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18, 0x48, 0x89, 0x7c, 0x24, 0x20};
constexpr uint64_t Random = 0x153b00;  // (seed, range) -> 0 to range - 1, 0 for no range
constexpr int UnitClass = 0x04, DamagePhysical = 0x18;
constexpr int32_t Arrow = 87, Blast = 657, MinDamage = 21, MaxDamage = 22, DamagePercent = 25;

using HitFn = uint32_t (*)(void* game, d2r::Unit* missile, d2r::Unit* target) noexcept;
using FillFn = uint64_t (*)(void* game, d2r::Unit* missile, d2r::Unit* target, uint8_t* damage) noexcept;
HitFn g_hit = nullptr;
FillFn g_fill = nullptr;

auto Hit(void* game, d2r::Unit* missile, d2r::Unit* target) noexcept -> uint32_t {
    const bool arrow = missile != nullptr && d2r::At<int32_t>(missile, UnitClass) == Arrow;
    const uint32_t result = g_hit(game, missile, target);
    return arrow ? WithoutOwnHit(result) : result;
}

auto Fill(void* game, d2r::Unit* missile, d2r::Unit* target, uint8_t* damage) noexcept -> uint64_t {
    const uint64_t result = g_fill(game, missile, target, damage);
    // g_hit: without the other hook the arrow keeps its own hit, and the struck enemy would take the bow's damage twice
    if (g_hit != nullptr && missile != nullptr && d2r::At<int32_t>(missile, UnitClass) == Blast) {
        const int32_t low = d2r::api.unitStat(missile, MinDamage, 0), high = d2r::api.unitStat(missile, MaxDamage, 0);
        const int32_t range = std::max(low, high) - std::min(low, high);
        const int32_t roll = d2r::Engine<int32_t (*)(void*, int32_t) noexcept>(Random)(
            d2r::api.unitSeed(missile), range);
        *reinterpret_cast<int32_t*>(damage + DamagePhysical) =
            Physical(low, high, roll, d2r::api.unitStat(missile, DamagePercent, 0));
    }
    return result;
}

}  // namespace
}  // namespace freezing_arrow

void InstallFreezingArrow(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    using namespace freezing_arrow;
    const bool blast = context->InstallInlineHook(FillRva, FillEntry, sizeof(FillEntry), Fill, &g_fill);
    const bool hit = blast && context->InstallInlineHook(HitRva, HitEntry, sizeof(HitEntry), Hit, &g_hit);
    std::snprintf(report, size, hit ? "on: Freezing Arrow's blast carries the bow's damage" : "failed: 0x%llx is not the expected code",
                  static_cast<unsigned long long>(blast ? HitRva : FillRva));
}
