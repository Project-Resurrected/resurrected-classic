// attackrating: a player's attack rating is (gear + 4 x dexterity - 28) x the class factor, as in 1.06b.
//
// 1.06b D2Common 0x6fdd8190 (stat 19 + 4 x stat 2 - 28); the hit roll, D2Game 0x6fd1dbf0, multiplies the result by the
// class's ToHitFactor in percent. D2R 0x3483c0 gives gear + 5 x dexterity - 35 + a flat class bonus.
// The hit roll (0x44bb13) and every number the client shows read this one function, so the screen agrees with the roll.
// shortcut: the factor comes before percent bonuses (up to 2 points of rounding) and before flat bonuses against demons and
// undead, which miss it; hook the roll at 0x44bd0e as well if that ever matters.
#include <D2RLPlugin/api.h>

#include "d2r.h"

#include <cstdint>
#include <cstdio>
#include <iterator>

namespace attack_rating {

constexpr int32_t ClassPercent[] = {100, 80, 90, 110, 120};  // 1.06b charstats ToHitFactor, Amazon to Barbarian

auto Rating(int32_t gear, int32_t dexterity, int32_t classId) noexcept -> int32_t {
    return (gear + 4 * dexterity - 28) * ClassPercent[classId] / 100;
}

namespace {

constexpr uint64_t Rva = 0x3483c0;
constexpr uint8_t Entry[] = {0x48, 0x89, 0x5c, 0x24, 0x10, 0x57, 0x48, 0x83, 0xec, 0x20, 0x48, 0x8b, 0xf9, 0x48, 0x85, 0xc9};
constexpr int StatDexterity = 2, StatToHit = 19;

using Fn = int32_t (*)(d2r::Unit*) noexcept;
Fn g_original = nullptr;

auto Hooked(d2r::Unit* unit) noexcept -> int32_t {
    if (unit == nullptr || d2r::At<int32_t>(unit, d2r::rva::UnitType) != 0) {
        return g_original(unit);
    }
    const uint32_t classId = d2r::At<uint32_t>(unit, d2r::rva::UnitClassId);
    if (classId >= std::size(ClassPercent)) {
        return g_original(unit);
    }
    return Rating(d2r::api.unitStat(unit, StatToHit, 0), d2r::api.unitStat(unit, StatDexterity, 0),
                  static_cast<int32_t>(classId));
}

}  // namespace
}  // namespace attack_rating

void InstallAttackRating(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    using namespace attack_rating;
    const bool ok = context->InstallInlineHook(Rva, Entry, sizeof(Entry), Hooked, &g_original);
    std::snprintf(report, size, ok ? "on: 1.06b attack rating with the class factor" : "failed: 0x%llx is not the expected code",
                  static_cast<unsigned long long>(Rva));
}
