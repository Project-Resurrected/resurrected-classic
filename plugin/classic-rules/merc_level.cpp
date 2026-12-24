// merclevel: a mercenary is hired at its own level, whatever yours is, and gains one only when you gain one.
//
// Hire: 1.06b D2Common 0x6fdc2f60 (ordinal 10962) adds the level up from the act, random traits and the difficulty; the
// player's level is not asked for. D2R 0x3c17b0 draws rand(HiringMaxLevelDifference) and counts from the player's level:
// here it counts from the hireling row's Level, so the table holds the range. Hook site from Resurrected 09.
// Growth: 1.06b D2Game 0x6fcd3f40, called when a player gains a level (0x6fceb220): a mercenary below the player gains one
// level and 10 life, is healed and says string 3452 over its head. Kills give it nothing. D2R 0x44f480 gives it experience
// of its own: off.
// The save holds a mercenary's experience, not its level, so a gained level lasts for the game, as in 1.06b, whose save holds
// a name and a seed (0x6fd220a0).
#include "byte_patch.h"
#include "d2r.h"

namespace merc_level {

constexpr byte_patch::Patch Patches[] = {
    // lea r9d,[rdx+r10] / mov eax,2 / cmp r9d,eax -> add edx,[rbx+1ch] / mov r9d,edx / nop / cmp eax,eax: the floor of 2 is off
    {0x3c195e, "hire level", 12, {0x46, 0x8d, 0x0c, 0x12, 0xb8, 0x02, 0x00, 0x00, 0x00, 0x44, 0x3b, 0xc8},
     {0x03, 0x53, 0x1c, 0x44, 0x8b, 0xca, 0x0f, 0x1f, 0x40, 0x00, 0x3b, 0xc0}},
    // push rbx -> ret
    {0x44f480, "experience", 9, {0x40, 0x53, 0x57, 0x41, 0x54, 0x41, 0x55, 0x41, 0x57},
     {0xc3, 0x53, 0x57, 0x41, 0x54, 0x41, 0x55, 0x41, 0x57}},
};

constexpr uint64_t LevelUpRva = 0x52da30;  // (game, player): sets the level the experience is worth and what comes with it
constexpr uint8_t LevelUpEntry[] = {0x48, 0x89, 0x5c, 0x24, 0x10, 0x48, 0x89, 0x6c, 0x24, 0x18, 0x56, 0x57, 0x41, 0x54, 0x41, 0x56};
constexpr uint64_t PetRva = 0x4ff1a0;      // (game, player, pet type, index)
constexpr uint64_t SendMercRva = 0x545530;  // (game, player): the mercenary's stats to its player
// (game, speaker, player, string, 1): text over the speaker's head, packet 0x27 as in 1.06b 0x6fd27900. D2R's own mercenary
// level-up calls it the same way at 0x545049.
constexpr uint64_t SayRva = 0x4a6b90;
constexpr uint8_t SayEntry[] = {0x40, 0x55, 0x56, 0x57, 0x48, 0x81, 0xec, 0xa0, 0x00, 0x00, 0x00};
constexpr int32_t Hireling = 7;            // pet type
constexpr int32_t StatLevel = 12;
constexpr int32_t LifePerLevel = 10 * 256;
constexpr uint16_t FeelStronger = 0xd7c;     // string 3452, merclevelup

using LevelUpFn = void (*)(d2r::Game*, d2r::Unit*) noexcept;
using PetFn = d2r::Unit* (*)(d2r::Game*, d2r::Unit*, int32_t type, int32_t index) noexcept;
using StatFn = int32_t (*)(d2r::Unit*, int32_t stat, int32_t layer) noexcept;
using SetStatFn = void (*)(d2r::Unit*, int32_t stat, int32_t value, int32_t layer) noexcept;
using MaxLifeFn = int32_t (*)(d2r::Unit*) noexcept;
using SayFn = void (*)(d2r::Game*, d2r::Unit* speaker, d2r::Unit* player, uint16_t string, int32_t toPlayer) noexcept;
LevelUpFn g_levelUp = nullptr;

void LevelUp(d2r::Game* game, d2r::Unit* player) noexcept {
    const auto stat = d2r::Engine<StatFn>(d2r::rva::UnitBaseStat);
    const int32_t before = stat(player, StatLevel, 0);
    g_levelUp(game, player);
    const int32_t level = stat(player, StatLevel, 0);
    if (level <= before) {
        return;
    }
    d2r::Unit* merc = d2r::Engine<PetFn>(PetRva)(game, player, Hireling, 0);
    if (merc == nullptr || stat(merc, d2r::rva::StatLife, 0) <= 0 || stat(merc, StatLevel, 0) >= level) {
        return;
    }
    d2r::Engine<SayFn>(SayRva)(game, merc, player, FeelStronger, 1);
    const auto set = d2r::Engine<SetStatFn>(d2r::rva::SetUnitStat);
    set(merc, StatLevel, stat(merc, StatLevel, 0) + 1, 0);
    set(merc, d2r::rva::StatMaxLife, stat(merc, d2r::rva::StatMaxLife, 0) + LifePerLevel, 0);
    set(merc, d2r::rva::StatLife, d2r::Engine<MaxLifeFn>(d2r::rva::UnitMaxLife)(merc), 0);
    d2r::Engine<LevelUpFn>(SendMercRva)(game, player);
}

}  // namespace merc_level

void InstallMercLevel(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    using namespace merc_level;
    if (!context->CheckExpectedBytes(LevelUpRva, LevelUpEntry, sizeof(LevelUpEntry))) {
        std::snprintf(report, size, "failed: 0x%llx (level up) is not the expected code; nothing patched",
                      static_cast<unsigned long long>(LevelUpRva));
        return;
    }
    if (!context->CheckExpectedBytes(SayRva, SayEntry, sizeof(SayEntry))) {
        std::snprintf(report, size, "failed: 0x%llx (overhead text) is not the expected code; nothing patched",
                      static_cast<unsigned long long>(SayRva));
        return;
    }
    if (!byte_patch::Apply(*context, Patches, report, size)) {
        return;
    }
    if (!context->InstallInlineHook(LevelUpRva, LevelUpEntry, sizeof(LevelUpEntry), LevelUp, &g_levelUp)) {
        std::snprintf(report, size, "failed: 0x%llx (level up) could not be hooked; mercenaries do not gain levels",
                      static_cast<unsigned long long>(LevelUpRva));
        return;
    }
    std::snprintf(report, size, "on: mercenaries are hired at their own level and gain one with you");
}
