// ltngmastery: Lightning Mastery makes the skills of its tab cheaper, as in 1.06b.
//
// 1.06b D2Game 0x6fd44180, the mana a cast takes: for skills with SkillPage 2, base - base x percent / 100 before the mana
// shift, and at least 1 point. The percent is dm12 of the skill's own row, 5 to 75. The client's description
// (D2Client 0x6fbb4ac0) shows the lower cost; the check whether the mana is enough (D2Common 0x6fdcce05) still asks for
// the full one, so D2R's checks stay.
// D2R 0x33aa00 gives the cost without a unit. Three places have one: the server's charge 0x436830, the client's 0x2188b0 and
// `usmc` in the description formulas (0x33b3b0), which every "Mana Cost" line of the tab uses.
// The loader has replaced 0x436830 with its own function, so both calls of it (0x43b135 for a cast and an aura's pulse, 0x43b5b4
// for an attack) go to Charge, which lets it do its work and then gives the discount back.
#include "byte_patch.h"
#include "d2r.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

#include <algorithm>
#include <cstring>

namespace lightning_mastery {

// 1.06b's dm12 with Param1 5 and Param2 75
auto Percent(int32_t level) noexcept -> int32_t {
    return level < 1 ? 0 : std::min(5 + 110 * level / (level + 6) * (75 - 5) / 100, 75);
}

auto Cost(int32_t base, int32_t shift, int32_t least, int32_t percent) noexcept -> int32_t {
    return std::max((base - percent * base / 100) << shift, least << 8);
}

// SkillPage 2 of the Sorceress in 1.06b
auto InTab(int32_t skill) noexcept -> bool {
    constexpr int32_t Tab[] = {38, 42, 43, 48, 49, 53, 54, 57, 58, 63};
    return std::find(std::begin(Tab), std::end(Tab), skill) != std::end(Tab);
}

// What to give back of the mana a charge took. In shares, because the charge may be a part of the full cost.
auto Refund(int32_t spent, int32_t full, int32_t low) noexcept -> int32_t {
    return spent <= 0 || low >= full ? 0 : spent - static_cast<int32_t>(static_cast<int64_t>(spent) * low / full);
}

// Each site but the two calls: load the arguments, call the plugin, put back what the code after it reads.
constexpr size_t Address = 2;  // of the call's target in "mov rax,imm64" or r10
constexpr byte_patch::Patch Sites[] = {
    // padding before 0x43acb0: a call reaches only 2 GB, the plugin is further away
    {0x43aca1, "way to the plugin", 12,
     {0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc},
     {0x48, 0xb8, 0, 0, 0, 0, 0, 0, 0, 0,  // mov rax,Charge
      0xff, 0xe0}},                        // jmp rax
    {0x43b135, "server charge of a cast", 5, {0xe8, 0xf6, 0xb6, 0xff, 0xff}, {0xe8, 0x67, 0xfb, 0xff, 0xff}},
    {0x43b5b4, "server charge of an attack", 5, {0xe8, 0x77, 0xb2, 0xff, 0xff}, {0xe8, 0xe8, 0xf6, 0xff, 0xff}},
    // mov rcx,rbx / call 0x34a0e0 / movzx ecx,al / mov r8d,ebp / mov edx,esi / call cost / mov edi,eax
    {0x218927, "client charge", 23,
     {0x48, 0x8b, 0xcb, 0xe8, 0xb1, 0x17, 0x13, 0x00, 0x0f, 0xb6, 0xc8, 0x44, 0x8b, 0xc5, 0x8b, 0xd6, 0xe8, 0xc4, 0x20, 0x12, 0x00,
      0x8b, 0xf8},
     {0x48, 0xb8, 0, 0, 0, 0, 0, 0, 0, 0,  // mov rax,ChargeCost
      0x44, 0x8b, 0xc5,                    // mov r8d,ebp
      0x8b, 0xd6,                          // mov edx,esi
      0x48, 0x8b, 0xcb,                    // mov rcx,rbx (the unit)
      0xff, 0xd0,                          // call rax
      0x8b, 0xf8,                          // mov edi,eax
      0x90}},
    // usmc in a description's formula: (lvlmana x (level - 1) + mana) << shift into ebx; r11 the record, rbp the unit, eax the level
    {0x33bba0, "mana cost line", 33,
     {0x41, 0x0f, 0xbf, 0x9b, 0x2c, 0x02, 0x00, 0x00, 0xff, 0xc8, 0x41, 0x0f, 0xb6, 0x8b, 0x28, 0x02, 0x00, 0x00, 0x0f, 0xaf, 0xd8,
      0x41, 0x0f, 0xbf, 0x83, 0x2a, 0x02, 0x00, 0x00, 0x03, 0xd8, 0xd3, 0xe3},
     {0x49, 0xba, 0, 0, 0, 0, 0, 0, 0, 0,  // mov r10,CostFor
      0x44, 0x8b, 0xc0,                    // mov r8d,eax
      0x49, 0x8b, 0xd3,                    // mov rdx,r11
      0x48, 0x8b, 0xcd,                    // mov rcx,rbp
      0x41, 0xff, 0xd2,                    // call r10
      0x8b, 0xd8,                          // mov ebx,eax
      0x0f, 0x1f, 0x44, 0x00, 0x00, 0x0f, 0x1f, 0x40, 0x00}},
};

namespace {

constexpr int UnitType = 0x00, SkillId = 0x00, MinMana = 0x226, ManaShift = 0x228, Mana = 0x22a, LvlMana = 0x22c;
constexpr int32_t Player = 0, Mastery = 63, StatMana = 8;
constexpr uint64_t SkillLevelById = 0x33d960;  // (unit, skill) -> level with bonuses, 0 without the skill
constexpr uint64_t DataFlag = 0x34a0e0;        // (unit) -> which tables
constexpr uint64_t ServerCharge = 0x436830;    // (game, unit, skill, level) -> whether the mana was enough
constexpr uint64_t AddUnitStat = 0x2f34f0;     // (unit, stat, amount, layer)

auto CostFor(d2r::Unit* unit, const uint8_t* record, int32_t level) noexcept -> int32_t {
    const int32_t mana = d2r::At<int16_t>(record, Mana), perLevel = d2r::At<int16_t>(record, LvlMana);
    if (mana == 0 && perLevel == 0) {
        return 0;
    }
    int32_t percent = 0;
    if (unit != nullptr && d2r::At<int32_t>(unit, UnitType) == Player && InTab(d2r::At<int16_t>(record, SkillId))) {
        percent = Percent(d2r::Engine<int32_t (*)(d2r::Unit*, int32_t) noexcept>(SkillLevelById)(unit, Mastery));
    }
    return Cost(mana + perLevel * std::max(level - 1, 0), d2r::At<uint8_t>(record, ManaShift), d2r::At<int16_t>(record, MinMana), percent);
}

auto RecordOf(d2r::Unit* unit, int32_t skill) noexcept -> const uint8_t* {
    return d2r::api.getSkillRecord(d2r::Engine<uint8_t (*)(d2r::Unit*) noexcept>(DataFlag)(unit), skill);
}

auto Charge(void* game, d2r::Unit* unit, int32_t skill, int32_t level) noexcept -> int32_t {
    const auto charge = d2r::Engine<int32_t (*)(void*, d2r::Unit*, int32_t, int32_t) noexcept>(ServerCharge);
    const uint8_t* record = InTab(skill) ? RecordOf(unit, skill) : nullptr;
    if (record == nullptr) {
        return charge(game, unit, skill, level);
    }
    const int32_t full = CostFor(nullptr, record, level), low = CostFor(unit, record, level);
    const int32_t before = d2r::api.unitStat(unit, StatMana, 0);
    const int32_t result = charge(game, unit, skill, level);
    if (const int32_t back = Refund(before - d2r::api.unitStat(unit, StatMana, 0), full, low); back > 0) {
        d2r::Engine<void (*)(d2r::Unit*, int32_t, int32_t, int32_t) noexcept>(AddUnitStat)(unit, StatMana, back, 0);
    }
    return result;
}

auto ChargeCost(d2r::Unit* unit, int32_t skill, int32_t level) noexcept -> int32_t {
    const uint8_t* record = RecordOf(unit, skill);
    return record == nullptr ? 0 : std::max(CostFor(unit, record, level), 0);
}

}  // namespace
}  // namespace lightning_mastery

void InstallLightningMastery(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    using namespace lightning_mastery;
    HMODULE self = nullptr;  // the game holds pointers into this plugin from now on
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
                            reinterpret_cast<LPCWSTR>(&ChargeCost), &self)) {
        std::snprintf(report, size, "failed: the plugin could not be kept loaded; nothing patched");
        return;
    }
    const void* const targets[] = {reinterpret_cast<const void*>(&Charge), nullptr, nullptr,  // the two calls go to the first
                                   reinterpret_cast<const void*>(&ChargeCost), reinterpret_cast<const void*>(&CostFor)};
    static_assert(std::size(targets) == std::size(Sites));
    byte_patch::Patch patches[std::size(Sites)];
    for (size_t i = 0; i < std::size(Sites); ++i) {
        patches[i] = Sites[i];
        if (targets[i] != nullptr) {
            std::memcpy(patches[i].bytes + Address, &targets[i], sizeof(targets[i]));
        }
    }
    if (byte_patch::Apply(*context, patches, report, size)) {
        std::snprintf(report, size, "on: Lightning Mastery lowers the mana cost of its tab");
    }
}
