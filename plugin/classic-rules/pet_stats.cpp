// petstats: the level, defence and attack rating of summoned pets.
//
// 1.06b gives golems and raised skeletons and mages their owner's level and nothing else (D2Game 0x6fd41aa0, 0x6fd42340); the
// Valkyrie and the Decoy keep the level of their monstats row, 28 (0x6fd399e0, 0x6fd398f0). Defence and attack rating are the
// row's own for all of them.
// D2R 0x55fb50 sets three quarters of the owner's level plus the skill's, at most the owner's, and adds the defence and attack
// rating monlvl.txt has for that level. The Decoy gets its owner's level first (0x5567ff), which goes too: 0x55fb50 follows and
// sets the level again in every other kind of game.
// D2R calls 0x55fb50 for the pets of druids and assassins as well (0x56e989, 0x575b89, 0x577147). They keep it.
#include "sig_patch.h"

namespace pet_stats {

enum class Level { Engine, Owner, Own };

constexpr auto LevelOf(int32_t monster) noexcept -> Level {
    switch (monster) {  // monstats rows
    case 289: case 290: case 291: case 292:  // golems
    case 363: case 364:                      // raised skeleton and mage
        return Level::Owner;
    case 356: case 357:                      // Decoy, Valkyrie
        return Level::Own;
    default:
        return Level::Engine;
    }
}

}  // namespace pet_stats

namespace {

using d2r::Engine;
using d2r::Game;
using d2r::Unit;
using sig_patch::Entry;

constexpr int32_t LevelStat = 12;
constexpr uint32_t Classic = 1;

// The pattern starts past the entry, so another plugin's hook there does not hide it
Entry g_setPetLevel = d2r::sig::SetPetLevel, g_unitStat = d2r::sig::UnitStat, g_setUnitStat = d2r::sig::SetUnitStat;
Entry g_decoyLevel {"the Decoy's level", "petstats", sig_patch::Kind::Code, 0, 0, "e8 ?? ?? ?? ?? 45 33 c9 44 89 7c 24 20 4d 8b c4"};
d2r::SetPetLevelFn g_original = nullptr;

int64_t SetPetLevelHook(Game* game, Unit* owner, Unit* pet, int32_t level, int32_t skillLevel) noexcept {
    const auto kind = d2r::DataFlag(game) == Classic && owner != nullptr && pet != nullptr
        ? pet_stats::LevelOf(d2r::At<int32_t>(pet, 4)) : pet_stats::Level::Engine;
    if (kind == pet_stats::Level::Engine) {
        return g_original(game, owner, pet, level, skillLevel);
    }
    if (kind == pet_stats::Level::Owner) {
        Engine<void (*)(Unit*, int32_t, int32_t, int32_t) noexcept>(g_setUnitStat)(
            pet, LevelStat, Engine<d2r::UnitStatFn>(g_unitStat)(owner, LevelStat, 0), 0);
    }
    return 1;
}

}  // namespace

void InstallPetStats(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    Entry* const entries[] = {&g_setPetLevel, &g_unitStat, &g_setUnitStat, &g_decoyLevel};
    constexpr uint8_t entry[] = {0x48, 0x89, 0x5c, 0x24, 0x10, 0x55, 0x56, 0x57, 0x48, 0x83, 0xec, 0x40, 0x49, 0x8b, 0xe8};
    const sig_patch::Site sites[] = {{&g_decoyLevel, 5, {0xe8, 0x0c, 0x15, 0xda, 0xff}, {0x0f, 0x1f, 0x44, 0x00, 0x00}}};
    // The call goes first: without the hook the engine still sets the Decoy's level.
    if (!sig_patch::Resolve(context->exeBase, entries, report, size) || !sig_patch::Apply(*context, sites, report, size)) {
        return;
    }
    if (!context->InstallInlineHook(g_setPetLevel.rva, entry, sizeof(entry), SetPetLevelHook, &g_original)) {
        std::snprintf(report, size, "failed: the pets' level could not be hooked; they keep D2R's");
        return;
    }
    std::snprintf(report, size, "on: golems and skeletons have their owner's level, no pet more defence or attack rating");
}
