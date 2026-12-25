// meleedamage: critical hits, undead damage and mastery each multiply a melee hit, as in 1.06b.
//
// 1.06b D2Game 0x6fd1e0b0: the percentages of strength, dexterity, the skill and the auras add up, strength and dexterity only
// with a weapon in hand. Then, one after the other: Critical Strike x2 (0x6fd1e27c), deadly strike x2 (0x6fd1e2a6), a blunt
// weapon on undead x1.5 (0x6fd1e79a), the item's undead damage (0x6fd1e831), the mastery's damage (0x6fd1e887) and the mastery's
// critical hit x2 (0x6fd1e8ab).
// D2R 0x44c030 adds undead damage and mastery to the first sum and doubles once at most. This takes the place of its physical
// part, 0x44c287 to 0x44c3d9; the elements, drains and events around it stay D2R's. Damage against demons stays in the sum:
// no 1.06b item has it. Monsters, mercenaries and pets keep D2R's formula, which has nothing to multiply there.
//
// Missiles do not come here: their damage is made at the shot (0x3bf9b0). The character screen does not change either:
// 1.06b's own (D2Client 0x6fbb5109) adds the mastery to the sum, too.
#include "sig_patch.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <algorithm>
#include <iterator>

namespace melee_damage {

// All in percent. The criticals are chances.
struct Bonuses {
    int32_t critical, deadly;
    bool bluntOnUndead;
    int32_t undead, mastery, masteryCritical;
};

auto Raise(int32_t damage, int32_t percent) noexcept -> int32_t {
    return static_cast<int32_t>(damage + static_cast<int64_t>(damage) * percent / 100);
}

// `rolls(chance)` is true when the chance comes up; `doubled` is set for the critical hit's sound.
template <class Rolls>
auto Multiply(int32_t damage, const Bonuses& bonuses, Rolls&& rolls, bool& doubled) noexcept -> int32_t {
    const auto critical = [&](int32_t chance) {
        if (rolls(chance)) {
            damage *= 2;
            doubled = true;
        }
    };
    critical(bonuses.critical);
    critical(bonuses.deadly);
    damage = Raise(damage, bonuses.bluntOnUndead ? 50 : 0);
    damage = Raise(damage, bonuses.undead);
    damage = Raise(damage, bonuses.mastery);
    critical(bonuses.masteryCritical);
    return damage;
}

namespace {

constexpr int DamageResult = 0x04, DamagePhysical = 0x18, DamagePercent = 0x1c;
constexpr uint16_t ResultCritical = 0x2000;
constexpr int32_t StatStrength = 0, StatUndead = 122, StatDeadly = 141, StatCriticalStrike = 337;
constexpr int32_t TypeBlunt = 57;
constexpr int32_t MasteryDamage = 1, MasteryCritical = 2;

sig_patch::Entry g_site {"physical part", "damage", sig_patch::Kind::Code, 0, 0, "8b 47 18 45 33 c9 44 88 6c 24 38"};
sig_patch::Entry g_end {"after the critical hits", "damage", sig_patch::Kind::Code, 0, 0, "8b 6f 20 45 33 c0"};
sig_patch::Entry g_weaponRoll {"weapon roll", "damage", sig_patch::Kind::Code, -15, 0,
                               "57 41 54 41 55 41 56 41 57 48 83 ec 30 bb 01 00 00 00"};
sig_patch::Entry g_isUndead {"undead", "units", sig_patch::Kind::Code, -14, 0, "83 f8 01 75 57 41 b8 35 01 00 00"};
sig_patch::Entry* const Entries[] = {&g_site, &g_end, &g_weaponRoll, &g_isUndead};

// (attacker, from its weapon, weapon or null for its own, minimum, maximum, percent, flat damage, share of 128)
using WeaponRollFn = int32_t (*)(d2r::Unit*, int32_t, d2r::Unit*, int32_t, int32_t, int32_t, int32_t, uint8_t) noexcept;
using WeaponFn = d2r::Unit* (*)(d2r::Unit*) noexcept;
using IsUndeadFn = int32_t (*)(d2r::Unit*) noexcept;
using ItemIsTypeFn = int32_t (*)(d2r::Unit*, int32_t) noexcept;
using MasteryFn = int32_t (*)(d2r::Unit*, d2r::Unit* weapon, void*, int32_t kind) noexcept;

// In place of D2R's physical part. `kick` is 0x44c030's fifth argument: a hit without the weapon gets no mastery critical.
void Physical(d2r::Unit* attacker, d2r::Unit* target, uint8_t* damage, int32_t kick, uint8_t share) noexcept {
    int32_t& physical = *reinterpret_cast<int32_t*>(damage + DamagePhysical);
    int32_t percent = d2r::At<int32_t>(damage, DamagePercent);  // the skill's, with what D2R added for this target
    d2r::Unit* const weapon = d2r::Engine<WeaponFn>(d2r::sig::ClientUnitWeapon)(attacker);
    const auto mastery = [&](int32_t kind) {
        return weapon == nullptr ? 0 : d2r::Engine<MasteryFn>(d2r::sig::MasteryBonus)(attacker, weapon, nullptr, kind);
    };
    Bonuses bonuses = {d2r::api.unitStat(attacker, StatCriticalStrike, 0), d2r::api.unitStatNoParam(attacker, StatDeadly), false, 0, 0,
                       kick == 0 ? mastery(MasteryCritical) : 0};
    const bool player = d2r::At<int32_t>(attacker, d2r::rva::UnitType) == 0;
    if (player) {
        // Take back out of the sum what multiplies on its own.
        if (d2r::Engine<IsUndeadFn>(g_isUndead)(target) != 0) {
            bonuses.bluntOnUndead = weapon != nullptr && d2r::Engine<ItemIsTypeFn>(d2r::sig::ItemIsType)(weapon, TypeBlunt) != 0;
            bonuses.undead = d2r::api.unitStatNoParam(attacker, StatUndead);
            percent -= std::max(bonuses.undead + (bonuses.bluntOnUndead ? 50 : 0), 0);
        }
        bonuses.mastery = mastery(MasteryDamage);
        percent -= weapon != nullptr ? bonuses.mastery : d2r::api.unitStat(attacker, StatStrength, 0);
    }
    physical = d2r::Engine<WeaponRollFn>(g_weaponRoll)(attacker, 1, nullptr, 0, 0, percent, physical, share);

    bool doubled = false;
    physical = Multiply(physical, bonuses, [&](int32_t chance) {
        return (player || !doubled) && chance > 0 &&
               d2r::RandomBelow(d2r::api.unitSeed(attacker), 100) < static_cast<uint32_t>(chance);
    }, doubled);
    if (doubled) {
        *reinterpret_cast<uint16_t*>(damage + DamageResult) |= ResultCritical;
    }
}

constexpr size_t Address = 19, Jump = 30, SiteSize = 34;
const sig_patch::Site Site = {&g_site, SiteSize,
    {0x8b, 0x47, 0x18, 0x45, 0x33, 0xc9, 0x44, 0x88, 0x6c, 0x24, 0x38, 0x45, 0x33, 0xc0, 0x89, 0x44, 0x24, 0x30, 0x48, 0x8b, 0xce,
     0x8b, 0x47, 0x1c, 0x89, 0x44, 0x24, 0x28, 0x41, 0x8d, 0x51, 0x01, 0x44, 0x89},
    {0x48, 0x8b, 0xce,                    // mov rcx,rsi (the attacker)
     0x49, 0x8b, 0xd4,                    // mov rdx,r12 (the target)
     0x4c, 0x8b, 0xc7,                    // mov r8,rdi (the damage)
     0x45, 0x8b, 0xce,                    // mov r9d,r14d
     0x44, 0x88, 0x6c, 0x24, 0x20,        // mov [rsp+0x20],r13b
     0x48, 0xb8, 0, 0, 0, 0, 0, 0, 0, 0,  // mov rax,Physical
     0xff, 0xd0,                          // call rax
     0xe9, 0, 0, 0, 0}};                  // jmp to the end
}  // namespace
}  // namespace melee_damage

void InstallMeleeDamage(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    using namespace melee_damage;
    if (!sig_patch::Resolve(context->exeBase, Entries, report, size)) {
        return;
    }
    if (d2r::Engine<WeaponFn>(d2r::sig::ClientUnitWeapon) == nullptr || d2r::Engine<MasteryFn>(d2r::sig::MasteryBonus) == nullptr ||
        d2r::Engine<ItemIsTypeFn>(d2r::sig::ItemIsType) == nullptr || d2r::api.unitStat == nullptr ||
        d2r::api.unitStatNoParam == nullptr || d2r::api.unitSeed == nullptr) {
        std::snprintf(report, size, "failed: a shared engine function has no signature match; nothing patched");
        return;
    }
    HMODULE self = nullptr;  // the game holds a pointer into this plugin from now on
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
                            reinterpret_cast<LPCWSTR>(&Physical), &self)) {
        std::snprintf(report, size, "failed: the plugin could not be kept loaded; nothing patched");
        return;
    }
    sig_patch::Site sites[] = {Site};
    const auto function = &Physical;
    const auto jump = static_cast<int32_t>(g_end.rva - (g_site.rva + Jump + 4));
    std::memcpy(sites[0].bytes + Address, &function, sizeof(function));
    std::memcpy(sites[0].bytes + Jump, &jump, sizeof(jump));
    if (sig_patch::Apply(*context, sites, report, size)) {
        std::snprintf(report, size, "on: critical hits, undead damage and mastery multiply melee damage");
    }
}
