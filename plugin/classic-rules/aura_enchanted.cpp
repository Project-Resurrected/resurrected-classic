// auraenchanted: an aura enchanted unique has one of 1.06b's seven auras, at 1.06b's level.
//
// 1.06b D2Game 0x6fcdbb80, the setup of modifier 30: the monster's level, shifted right by 0 to 2, is the aura's level. The seven
// auras (table 0x6fd5f360, each from level 0 on; the eighth row, Thorns, starts at level 999) are drawn with a seed made of the
// monster's name, so a super unique always has the same one: its name is its row less 43 (0x6fcdda40). Lord De Seis has Conviction.
// Minions get nothing.
// D2RLoader sends D2R's setup (0x4a0970) to its own, with other auras, divisors and settings. Two places lead there, the table of
// setups and the maker of super uniques (0x499ba0); both lead here instead, so the loader's settings no longer matter. The monster
// skill bonus of a difficulty is added when a monster is made (0x5444e8), only to its own skills, and so not to the aura.
#include "d2r.h"
#include "sig_patch.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

namespace aura_enchanted {

struct Aura {
    int32_t skill, shift;
};
constexpr Aura Auras[] = {
    {98, 2},   // Might
    {102, 1},  // Holy Fire
    {108, 0},  // Blessed Aim
    {114, 1},  // Holy Freeze
    {118, 1},  // Holy Shock
    {123, 2},  // Conviction
    {122, 2},  // Fanaticism
};
constexpr int32_t LordDeSeis = 37;  // superuniques row, in both games

constexpr auto Pick(uint16_t name) noexcept -> const Aura& {
    if (name == static_cast<uint16_t>(LordDeSeis - 43)) {
        return Auras[5];
    }
    return Auras[(name * 0x6ac690c5u + 666) % 7];  // D2Common 10814, 10819
}

constexpr auto Level(const Aura& aura, int32_t monsterLevel) noexcept -> int32_t {
    return (monsterLevel == 0 ? 1 : monsterLevel) >> aura.shift;
}

namespace {

constexpr int NameSeed = 0x18, TypeFlags = 0x1a, SuperUniqueRow = 0x2a;  // uint16 each, in a monster's data
constexpr uint16_t SuperUnique = 0x2;
constexpr int32_t LevelStat = 12;
constexpr uint32_t Modifier = 30;

using sig_patch::Kind;
// 0x433910 (unit, skill, level, 1) and 0x438a70 (unit, 0 for the right one, skill, -1), as the loader calls them
sig_patch::Entry g_learn {"learn a skill", "classic-rules", Kind::Code, -17, 0, "45 8b e1 4c 63 f2"};
sig_patch::Entry g_select {"select a skill", "classic-rules", Kind::Code, 0, 0, "41 83 f8 05 0f 84 ?? ?? ?? ??"};
// 0x2395fe0: a function (monster, modifier, 1 for a leader) for each modifier
sig_patch::Entry g_setups {"modifier setups", "classic-rules", Kind::Rip, 3, 7, "4c 8d 2d ?? ?? ?? ?? 48 63 13"};
// 0x49a0ac: rdi is the super unique
sig_patch::Entry g_site {"super unique's aura", "classic-rules", Kind::Code, 0, 0, "ba 1e 00 00 00 48 8b cf 44 8d 42 e3"};
constexpr size_t Address = 5;  // of the call's target in "mov rax,imm64"
constexpr sig_patch::Site Site {
    &g_site, 17,
    // mov edx,30 / mov rcx,rdi / lea r8d,[rdx-29] / call 0x3e2b67c
    {0xba, 0x1e, 0x00, 0x00, 0x00, 0x48, 0x8b, 0xcf, 0x44, 0x8d, 0x42, 0xe3, 0xe8, 0xbf, 0x15, 0x99, 0x03},
    {0x48, 0x8b, 0xcf,                    // mov rcx,rdi
     0x48, 0xb8, 0, 0, 0, 0, 0, 0, 0, 0,  // mov rax,GiveAura
     0xff, 0xd0,                          // call rax
     0x66, 0x90}};

void GiveAura(d2r::Unit* monster) noexcept {
    if (monster == nullptr || d2r::At<int32_t>(monster, d2r::rva::UnitType) != d2r::rva::UnitMonster) {
        return;
    }
    const auto* data = d2r::At<const uint8_t*>(monster, d2r::rva::UnitData);
    if (data == nullptr) {
        return;
    }
    const bool super = (d2r::At<uint16_t>(data, TypeFlags) & SuperUnique) != 0;
    const int32_t name = super ? d2r::At<uint16_t>(data, SuperUniqueRow) - 43 : d2r::At<uint16_t>(data, NameSeed);
    const Aura& aura = Pick(static_cast<uint16_t>(name));
    const int32_t level = Level(aura, d2r::api.unitStat(monster, LevelStat, 0));
    using Fn = void (*)(d2r::Unit*, int32_t, int32_t, int32_t) noexcept;
    d2r::Engine<Fn>(g_learn)(monster, aura.skill, level, 1);
    d2r::Engine<Fn>(g_select)(monster, 0, aura.skill, -1);
}

void SetUp(d2r::Unit* monster, int32_t, int32_t leader) noexcept {
    if (leader != 0) {
        GiveAura(monster);
    }
}

}  // namespace
}  // namespace aura_enchanted

void InstallAuraEnchanted(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    using namespace aura_enchanted;
    sig_patch::Entry* const entries[] = {&g_learn, &g_select, &g_setups, &g_site};
    if (!sig_patch::Resolve(context->exeBase, entries, report, size)) {
        return;
    }
    // both places must lead to the same function, or one of them is not what it is taken for
    const uint64_t slot = g_setups.rva + Modifier * sizeof(uint64_t);
    const auto setUp = d2r::At<uint64_t>(reinterpret_cast<const void*>(context->exeBase + slot), 0);
    const auto call = d2r::At<int32_t>(reinterpret_cast<const void*>(g_site.address), 13);
    if (setUp != g_site.address + Site.size + static_cast<int64_t>(call)) {
        std::snprintf(report, size, "failed: the setup of modifier 30 is not the one super uniques get; nothing patched");
        return;
    }
    HMODULE self = nullptr;  // the game holds pointers into this plugin from now on
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN, reinterpret_cast<LPCWSTR>(&SetUp),
                            &self)) {
        std::snprintf(report, size, "failed: the plugin could not be kept loaded; nothing patched");
        return;
    }
    sig_patch::Site sites[] = {Site};
    const void* const target = reinterpret_cast<const void*>(&GiveAura);
    std::memcpy(sites[0].bytes + Address, &target, sizeof(target));
    if (!sig_patch::Apply(*context, sites, report, size)) {
        return;
    }
    if (!context->PatchWriteU64(slot, &setUp, sizeof(setUp), reinterpret_cast<uint64_t>(&SetUp))) {
        std::snprintf(report, size, "failed: the table of modifier setups could not be written; only super uniques have 1.06b's auras");
        return;
    }
    std::snprintf(report, size, "on: an aura enchanted unique has 1.06b's auras and levels");
}
