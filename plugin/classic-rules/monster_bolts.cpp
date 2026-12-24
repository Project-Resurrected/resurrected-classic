// monsterbolts: the bolts of cantors, vampires, Mephisto and Doom Knights have the monster's own level, as in 1.06b.
//
// 1.06b D2Game 0x6fd3e9f0 (MissileSkill1 183 and HireableMissile 202) makes their missile at the caster's stat 12, so the bolt
// grows with the monster's level. D2R gave each its own skill (332 to 336), whose missile has the level in monstats instead.
// D2R makes every server missile in 0x5371a0, from a block that names the owner, the skill and the level.
#include <D2RLPlugin/api.h>

#include "d2r.h"

#include <cstdint>
#include <cstdio>

namespace monster_bolts {

constexpr int32_t First = 332, Last = 336;  // ZakarumLightning, Vampire-, Mephisto-, DoomKnight- and RogueMissile

auto Level(int32_t skill, int32_t skillLevel, int32_t monsterLevel) noexcept -> int32_t {
    return skill >= First && skill <= Last ? monsterLevel : skillLevel;
}

namespace {

constexpr uint64_t Rva = 0x5371a0;
constexpr uint8_t Entry[] = {0x40, 0x55, 0x57, 0x41, 0x56, 0x48, 0x8d, 0x6c, 0x24, 0xc0, 0x48, 0x81, 0xec, 0x40, 0x01, 0x00, 0x00};
constexpr int UnitType = 0x00;
constexpr int32_t Monster = 1, LevelStat = 12;

using Fn = d2r::Unit* (*)(void* game, d2r::MissileParams* params) noexcept;
Fn g_original = nullptr;

auto Hooked(void* game, d2r::MissileParams* params) noexcept -> d2r::Unit* {
    if (params->owner != nullptr && d2r::At<int32_t>(params->owner, UnitType) == Monster) {
        params->skillLevel = Level(params->skill, params->skillLevel, d2r::api.unitStat(params->owner, LevelStat, 0));
    }
    return g_original(game, params);
}

}  // namespace
}  // namespace monster_bolts

void InstallMonsterBolts(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    using namespace monster_bolts;
    const bool ok = context->InstallInlineHook(Rva, Entry, sizeof(Entry), Hooked, &g_original);
    std::snprintf(report, size, ok ? "on: cast bolts have the monster's level" : "failed: 0x%llx is not the expected code",
                  static_cast<unsigned long long>(Rva));
}
