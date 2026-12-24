// enchanted: a fire, lightning or cold enchanted unique adds its own damage as that element, as in 1.06b.
//
// 1.06b D2Game 0x6fcdbdd0, run for each modifier when a monster starts an attack (0x6fcd7810): the attack's lowest and highest
// damage are added to the element's, once (fire 0x6fcdc0a0, lightning 0x6fcdc360, cold 0x6fcdc4f0 with 40 frames more) or four
// times (mana burn 0x6fcdc9c0), and the attack rating doubles each time. Minions get nothing. `strong` earlier in the list has
// already doubled the damage.
// D2R 0x588d50 is 1.06b's attack setup 0x6fcd49b0; its own share of a level table is 0 through monumod's constants
// (ports/monsters.py), and the length it gives cold (0x496820) is patched to 0 here.
#include <D2RLPlugin/api.h>

#include "byte_patch.h"
#include "d2r.h"

#include <cstdint>
#include <cstdio>

namespace enchanted {

constexpr uint8_t Strong = 5;
constexpr int32_t AttackRating = 19, LowestDamage = 21, HighestDamage = 22, ColdFrames = 40;

struct Element {
    uint8_t modifier;  // monumod row
    int32_t lowest, highest, length;  // stats, length 0: none
    int32_t times;
};
constexpr Element Elements[] = {{9, 48, 49, 0, 1}, {17, 50, 51, 0, 1}, {18, 54, 55, 56, 1}, {25, 62, 63, 0, 4}};

// get(stat) and set(stat, value) reach the attacker's stats.
template <class Get, class Set>
void Enchant(const uint8_t* modifiers, Get get, Set set) noexcept {
    const int32_t lowest = get(LowestDamage), highest = get(HighestDamage);
    if (highest <= 0) {
        return;
    }
    int32_t strong = 1;  // D2R keeps this doubling in a percent stat that the two damage stats do not show
    for (int slot = 0; slot < 9; ++slot) {
        if (modifiers[slot] == Strong) {
            strong = 2;
        }
        for (const Element& e : Elements) {
            if (e.modifier != modifiers[slot]) {
                continue;
            }
            set(e.lowest, get(e.lowest) + lowest * strong * e.times);
            set(e.highest, get(e.highest) + highest * strong * e.times);
            set(AttackRating, get(AttackRating) * 2);
            if (e.length != 0) {
                set(e.length, get(e.length) + ColdFrames);
            }
        }
    }
}

namespace {

constexpr uint8_t Entry[] = {0x40, 0x55, 0x56, 0x57, 0x48, 0x8d, 0x6c, 0x24, 0xb9, 0x48, 0x81, 0xec, 0x00, 0x01, 0x00, 0x00};
constexpr byte_patch::Patch Patches[] = {
    // cold length: lea r8d,[rax+rax*4] -> xor r8d,r8d / nop
    {0x496a2e, "cold length", 4, {0x44, 0x8d, 0x04, 0x80}, {0x45, 0x33, 0xc0, 0x90}},
};
constexpr uint64_t AttackSetup = 0x588d50;  // (monster, mode)
constexpr uint64_t Modifiers = 0x38e310;    // (monster) -> nine monumod rows
constexpr uint64_t HasType = 0x38e870;      // (monster, mask) -> bool in AL
constexpr uint64_t StatList = 0x2f5810;     // (unit, flag) -> its list; 1 is the attack's, emptied by the setup
constexpr uint16_t SuperUniqueOrUnique = 0x2 | 0x8;

using AttackSetupFn = void (*)(d2r::Unit* monster, int32_t mode) noexcept;
AttackSetupFn g_attackSetup = nullptr;

void Setup(d2r::Unit* monster, int32_t mode) noexcept {
    g_attackSetup(monster, mode);
    if (monster == nullptr || d2r::At<int32_t>(monster, d2r::rva::UnitType) != 1 ||
        !d2r::Engine<bool (*)(d2r::Unit*, uint16_t) noexcept>(HasType)(monster, SuperUniqueOrUnique)) {
        return;
    }
    const auto* modifiers = d2r::Engine<const uint8_t* (*)(d2r::Unit*) noexcept>(Modifiers)(monster);
    void* list = d2r::Engine<void* (*)(d2r::Unit*, int32_t) noexcept>(StatList)(monster, 1);
    if (modifiers == nullptr || list == nullptr) {
        return;
    }
    using SetListStatFn = void (*)(uint32_t dataFlag, void* list, int32_t stat, int32_t value, uint16_t layer) noexcept;
    Enchant(
        modifiers, [monster](int32_t stat) noexcept { return d2r::api.unitStat(monster, stat, 0); },
        [monster, list](int32_t stat, int32_t value) noexcept {
            d2r::Engine<SetListStatFn>(d2r::rva::SetListStat)(d2r::api.unitDataFlag(monster), list, stat, value, 0);
        });
}

}  // namespace
}  // namespace enchanted

void InstallEnchanted(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    using namespace enchanted;
    if (!context->InstallInlineHook(AttackSetup, Entry, sizeof(Entry), Setup, &g_attackSetup)) {
        std::snprintf(report, size, "failed: 0x%llx is not the expected code", static_cast<unsigned long long>(AttackSetup));
        return;
    }
    if (byte_patch::Apply(*context, Patches, report, size)) {
        std::snprintf(report, size, "on: enchanted uniques add their own damage as the element");
    }
}
