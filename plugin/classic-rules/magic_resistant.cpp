// magicres: a unique's resist modifiers set 75, and Magic Resistant starts in Act II.
//
// 1.06b D2Game 0x6fcdb9f0: Magic Resistant (8) sets fire, lightning and cold to 75; Fire Enchanted (9), Cold Enchanted
// (18), Lightning Enchanted (17) and the poison modifier (23) set their own resist to 75, whatever the monster had.
// Mana Burn (25) adds 20 magic, Spectral Hit (27) 20 to three elements, Stone Skin (28) 50 physical and doubles defense.
// Only the leader gets any of it. 0x6fcdbc70 refuses modifier 8 to a random unique in Act I, in every difficulty.
// D2R 0x38e430 (the client calls it too) adds 40, 40 and 40, or 75, to what the monster has and stops at two immunities.
// It skips minions by their flag as well. Its pick 0x49e470 asks 0x4a1e50 whether a modifier may be used; Act I is refused
// there. The upick cells of monumod have to allow the modifier in Normal.
#include "sig_patch.h"

namespace magic_resistant {

using sig_patch::Kind;
sig_patch::Entry Resists {"resist modifiers", "monsters", Kind::Code, 0, 0, "40 53 57 48 83 ec 38 8b da"};
sig_patch::Entry Allowed {"modifier allowed", "monsters", Kind::Code, -15, 0, "41 55 41 56 41 57 48 83 ec 40 80 7a 06 00"};
sig_patch::Entry ModifierRecord {"modifier record", "monsters", Kind::Code, -15, 0, "48 63 da e8 ?? ?? ?? ?? 48 8b f0 48 8b fb 85 db"};
constexpr uint8_t ResistsStart[] = {0x40, 0x53, 0x57, 0x48, 0x83, 0xec, 0x38, 0x8b, 0xda, 0x48, 0x8b, 0xf9};
constexpr uint8_t AllowedStart[] = {0x48, 0x89, 0x5c, 0x24, 0x08, 0x48, 0x89, 0x54, 0x24, 0x10, 0x55, 0x56, 0x57, 0x41, 0x54};

constexpr int32_t MagicResistant = 8;
constexpr int32_t Defense = 31, Physical = 36, Magic = 37, Fire = 39, Lightning = 41, Cold = 43, Poison = 45;
constexpr int MonsterData = 0x10, MonsterFlags = 0x1a;  // uint16
constexpr uint16_t NoResists = 0x410;                   // D2R's own test: a minion (0x10), and 0x400

// get(stat) and set(stat, value) reach the monster
template <class Get, class Set>
void Apply(int32_t modifier, Get get, Set set) noexcept {
    switch (modifier) {
        case MagicResistant:
            set(Fire, 75);
            set(Lightning, 75);
            set(Cold, 75);
            break;
        case 9: set(Fire, 75); break;
        case 17: set(Lightning, 75); break;
        case 18: set(Cold, 75); break;
        case 23: set(Poison, 75); break;
        case 25: set(Magic, get(Magic) + 20); break;
        case 27:
            for (const int32_t stat : {Fire, Lightning, Cold}) {
                set(stat, get(stat) + 20);
            }
            break;
        case 28:
            set(Physical, get(Physical) + 50);
            set(Defense, get(Defense) * 2);
            break;
        default: break;
    }
}

// Act I ends with the cow level, 39.
constexpr bool InActOne(int32_t area) noexcept {
    return area < 40;
}

using ResistsFn = void (*)(d2r::Unit* monster, int32_t modifier) noexcept;
using AllowedFn = int32_t (*)(d2r::Unit* monster, const uint8_t* record, int32_t expansion) noexcept;
ResistsFn g_resists = nullptr;
AllowedFn g_allowed = nullptr;

void HookedResists(d2r::Unit* monster, int32_t modifier) noexcept {
    if (monster == nullptr || d2r::At<int32_t>(monster, d2r::rva::UnitType) != d2r::rva::UnitMonster) {
        return;
    }
    const auto* const data = d2r::At<const uint8_t*>(monster, MonsterData);
    if (data != nullptr && (d2r::At<uint16_t>(data, MonsterFlags) & NoResists) != 0) {
        return;
    }
    const auto set = d2r::Engine<void (*)(d2r::Unit*, int32_t, int32_t, int32_t) noexcept>(d2r::sig::SetUnitStat);
    Apply(modifier, [&](int32_t stat) { return d2r::api.unitStat(monster, stat, 0); },
          [&](int32_t stat, int32_t value) { set(monster, stat, value, 0); });
}

int32_t HookedAllowed(d2r::Unit* monster, const uint8_t* record, int32_t expansion) noexcept {
    const int32_t allowed = g_allowed(monster, record, expansion);
    if (allowed == 0 || record != d2r::Engine<const uint8_t* (*)(uint32_t, int32_t) noexcept>(ModifierRecord)(
                                      d2r::api.unitDataFlag(monster), MagicResistant)) {
        return allowed;
    }
    void* const room = d2r::Engine<void* (*)(d2r::Unit*) noexcept>(d2r::sig::UnitRoom)(monster);
    return room == nullptr || !InActOne(d2r::Engine<int32_t (*)(void*) noexcept>(d2r::sig::RoomLevelId)(room)) ? allowed : 0;
}

}  // namespace magic_resistant

void InstallMagicResistant(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    using namespace magic_resistant;
    sig_patch::Entry* const entries[] = {&Resists, &Allowed, &ModifierRecord};
    if (!sig_patch::Resolve(context->exeBase, entries, report, size)) {
        return;
    }
    // Both starts are part of their signatures; only a hook by someone else can fail one of these.
    const bool act = context->InstallInlineHook(Allowed.rva, AllowedStart, sizeof(AllowedStart), HookedAllowed, &g_allowed);
    const bool resists = context->InstallInlineHook(Resists.rva, ResistsStart, sizeof(ResistsStart), HookedResists, &g_resists);
    if (act && resists) {
        std::snprintf(report, size, "on: resist modifiers set 75, no Magic Resistant uniques in Act I");
    } else {
        std::snprintf(report, size, "failed: act gate %s, resists %s", act ? "on" : "off", resists ? "on" : "off");
    }
}
