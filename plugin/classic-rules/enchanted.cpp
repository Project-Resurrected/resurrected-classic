// enchanted: a fire, lightning, cold or spectral enchanted unique adds its own damage as that element, as in 1.06b.
//
// 1.06b D2Game 0x6fcdbdd0, run for each modifier when a monster starts an attack (0x6fcd79fc, after the attack setup): the
// attack's lowest and highest damage are added to the element's, once (fire 0x6fcdc0a0, lightning 0x6fcdc360, cold 0x6fcdc4f0),
// four times (mana burn 0x6fcdc9c0) or as one of five elements at random (spectral hit 0x6fcdca00), and the attack rating doubles
// each time. Cold and poison last 40 frames more; poison takes a sixteenth, per frame. Minions get nothing. `strong` earlier in
// the list has already doubled the damage.
// D2R runs the modifiers in 0x499020, which only the mode start calls, so skills that set up their attack a second time get no
// element, as in 1.06b. D2R's own share of a level table is 0 through monumod's constants (ports/monsters.py), and the length it
// gives cold (0x496820) is patched to 0 here. Its spectral hit (0x4a11e0) writes over the element instead of adding: it is off.
#include <D2RLPlugin/api.h>

#include "byte_patch.h"
#include "d2r.h"

#include <cstdint>
#include <cstdio>

namespace enchanted {

constexpr uint8_t Strong = 5, FireEnchanted = 9, LightningEnchanted = 17, ColdEnchanted = 18, ManaBurn = 25, SpectralHit = 27;
constexpr int32_t AttackRating = 19, LowestDamage = 21, HighestDamage = 22, MoreFrames = 40;

struct Element {
    int32_t lowest, highest, length;  // stats, length 0: none
    int32_t times, divisor;
};
constexpr Element Fire {48, 49, 0, 1, 1}, Lightning {50, 51, 0, 1, 1}, Magic {52, 53, 0, 1, 1}, Cold {54, 55, 56, 1, 1},
    Poison {57, 58, 59, 1, 16}, Mana {62, 63, 0, 4, 1};
constexpr Element Spectral[] = {Fire, Lightning, Magic, Cold, Poison};  // 0x6fd59368

// get(stat) and set(stat, value) reach the attacker's stats, roll(n) is 0 to n - 1.
template <class Get, class Set, class Roll>
void Enchant(const uint8_t* modifiers, Get get, Set set, Roll roll) noexcept {
    const int32_t lowest = get(LowestDamage), highest = get(HighestDamage);
    if (highest <= 0) {
        return;
    }
    int32_t strong = 1;  // D2R keeps this doubling in a percent stat that the two damage stats do not show
    const auto add = [&](const Element& e) noexcept {
        set(e.lowest, get(e.lowest) + lowest * strong * e.times / e.divisor);
        set(e.highest, get(e.highest) + highest * strong * e.times / e.divisor);
        set(AttackRating, get(AttackRating) * 2);
        if (e.length != 0) {
            set(e.length, get(e.length) + MoreFrames);
        }
    };
    for (int slot = 0; slot < 9; ++slot) {
        switch (modifiers[slot]) {
        case Strong: strong = 2; break;
        case FireEnchanted: add(Fire); break;
        case LightningEnchanted: add(Lightning); break;
        case ColdEnchanted: add(Cold); break;
        case ManaBurn: add(Mana); break;
        case SpectralHit: add(Spectral[roll(5)]); break;
        default: break;
        }
    }
}

namespace {

constexpr uint8_t Entry[] = {0x48, 0x89, 0x6c, 0x24, 0x20, 0x56, 0x57, 0x41, 0x56, 0x48, 0x83, 0xec, 0x20, 0x48, 0x8b, 0xf2};
constexpr byte_patch::Patch Patches[] = {
    // cold length: lea r8d,[rax+rax*4] -> xor r8d,r8d / nop
    {0x496a2e, "cold length", 4, {0x44, 0x8d, 0x04, 0x80}, {0x45, 0x33, 0xc0, 0x90}},
    // the whole function: mov [rsp+8],rbx -> ret
    {0x4a11e0, "spectral hit", 5, {0x48, 0x89, 0x5c, 0x24, 0x08}, {0xc3, 0x90, 0x90, 0x90, 0x90}},
};
constexpr uint64_t RunModifiers = 0x499020;  // (game, monster)
constexpr uint64_t Modifiers = 0x38e310;     // (monster) -> nine monumod rows
constexpr uint64_t HasType = 0x38e870;       // (monster, mask) -> bool in AL
constexpr uint64_t StatList = 0x2f5810;      // (unit, flag) -> its list; 1 is the attack's, emptied by the attack setup
constexpr uint16_t SuperUniqueOrUnique = 0x2 | 0x8;

using RunModifiersFn = void (*)(void* game, d2r::Unit* monster) noexcept;
RunModifiersFn g_runModifiers = nullptr;

void Run(void* game, d2r::Unit* monster) noexcept {
    g_runModifiers(game, monster);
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
        },
        [monster](uint32_t below) noexcept { return d2r::RandomBelow(d2r::api.unitSeed(monster), below); });
}

}  // namespace
}  // namespace enchanted

void InstallEnchanted(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    using namespace enchanted;
    // every byte first, so that unknown code changes nothing
    if (!context->CheckExpectedBytes(RunModifiers, Entry, sizeof(Entry))) {
        std::snprintf(report, size, "failed: 0x%llx is not the expected code", static_cast<unsigned long long>(RunModifiers));
        return;
    }
    if (!byte_patch::Apply(*context, Patches, report, size)) {
        return;
    }
    if (!context->InstallInlineHook(RunModifiers, Entry, sizeof(Entry), Run, &g_runModifiers)) {
        std::snprintf(report, size, "failed: 0x%llx could not be hooked; the two patches stay", static_cast<unsigned long long>(RunModifiers));
        return;
    }
    std::snprintf(report, size, "on: enchanted uniques add their own damage as the element");
}
