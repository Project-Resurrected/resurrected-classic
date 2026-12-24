// ltngmastery: Lightning Mastery makes the skills of its tab cheaper, as in 1.06b.
//
// 1.06b D2Game 0x6fd44180, the mana a cast takes: for skills with SkillPage 2, base - base x percent / 100 before the mana
// shift, and at least 1 point. The percent is dm12 of the skill's own row, 5 to 75. The client's description
// (D2Client 0x6fbb4ac0) shows the lower cost; the check whether the mana is enough (D2Common 0x6fdcce05) still asks for
// the full one, so D2R's checks stay.
// D2R 0x33aa00 gives the cost without a unit. The three places below hold one: the server's charge 0x436830, the client's
// 0x2188b0 and the "Mana Cost" line 0x290bf0.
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

// Each site: load the arguments, call the plugin, put back what the code after it reads.
constexpr size_t Address = 2;  // of the call's target in "mov rax,imm64"
constexpr byte_patch::Patch Sites[] = {
    // movzx ecx,[rsi+106] / mov r8d,r14d / mov edx,ebp / call cost / mov ebx,eax / test eax,eax / jg +4 / xor eax,eax / jmp out
    {0x4369ef, "server charge", 27,
     {0x0f, 0xb6, 0x8e, 0x06, 0x01, 0x00, 0x00, 0x45, 0x8b, 0xc6, 0x8b, 0xd5, 0xe8, 0x00, 0x40, 0xf0, 0xff, 0x8b, 0xd8, 0x85, 0xc0,
      0x7f, 0x04, 0x33, 0xc0, 0xeb, 0x61},
     {0x48, 0xb8, 0, 0, 0, 0, 0, 0, 0, 0,  // mov rax,ChargeCost
      0x45, 0x8b, 0xc6,                    // mov r8d,r14d
      0x8b, 0xd5,                          // mov edx,ebp
      0x48, 0x8b, 0xcf,                    // mov rcx,rdi (the unit)
      0xff, 0xd0,                          // call rax
      0x8b, 0xd8,                          // mov ebx,eax
      0x85, 0xc0,                          // test eax,eax
      0x74, 0x62,                          // je out: a cost of 0 returns 0, as before
      0x90}},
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
    // the cost of record r10 at level r11d into eax; r8d the shift, r9d lvlmana, ecx the shift
    {0x290cdf, "mana cost line", 47,
     {0x45, 0x0f, 0xbf, 0x82, 0x28, 0x02, 0x00, 0x00, 0x41, 0x8d, 0x53, 0xff, 0x45, 0x0f, 0xbf, 0x8a, 0x2c, 0x02, 0x00, 0x00, 0x41,
      0x8b, 0xc8, 0x41, 0x0f, 0xaf, 0xd1, 0x03, 0xd0, 0x41, 0x0f, 0xbf, 0x82, 0x26, 0x02, 0x00, 0x00, 0xc1, 0xe0, 0x08, 0xd3, 0xe2,
      0x3b, 0xc2, 0x0f, 0x4e, 0xc2},
     {0x48, 0xb8, 0, 0, 0, 0, 0, 0, 0, 0,              // mov rax,ShownCost
      0x4c, 0x89, 0x54, 0x24, 0x40,                    // mov [rsp+40],r10: the line's text buffer, not filled yet
      0x49, 0x8b, 0xca,                                // mov rcx,r10
      0x41, 0x8b, 0xd3,                                // mov edx,r11d
      0xff, 0xd0,                                      // call rax
      0x4c, 0x8b, 0x54, 0x24, 0x40,                    // mov r10,[rsp+40]
      0x45, 0x0f, 0xbf, 0x82, 0x28, 0x02, 0x00, 0x00,  // movsx r8d,word [r10+228]
      0x45, 0x0f, 0xbf, 0x8a, 0x2c, 0x02, 0x00, 0x00,  // movsx r9d,word [r10+22c]
      0x41, 0x8b, 0xc8}},                              // mov ecx,r8d
};

namespace {

constexpr int UnitType = 0x00, SkillId = 0x00, MinMana = 0x226, ManaShift = 0x228, Mana = 0x22a, LvlMana = 0x22c;
constexpr int32_t Player = 0, Mastery = 63;
constexpr uint64_t SkillLevelById = 0x33d960;  // (unit, skill) -> level with bonuses, 0 without the skill
constexpr uint64_t DataFlag = 0x34a0e0;        // (unit) -> which tables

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

auto ChargeCost(d2r::Unit* unit, int32_t skill, int32_t level) noexcept -> int32_t {
    const uint8_t* record = d2r::api.getSkillRecord(d2r::Engine<uint8_t (*)(d2r::Unit*) noexcept>(DataFlag)(unit), skill);
    return record == nullptr ? 0 : std::max(CostFor(unit, record, level), 0);
}

auto ShownCost(const uint8_t* record, int32_t level) noexcept -> int32_t {
    const uint32_t slot = d2r::Engine<uint32_t (*)() noexcept>(d2r::rva::LocalPlayerSlot)();
    return CostFor(d2r::Engine<d2r::Unit* (*)(uint32_t) noexcept>(d2r::rva::ClientPlayer)(slot), record, level);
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
    const void* const targets[] = {reinterpret_cast<const void*>(&ChargeCost), reinterpret_cast<const void*>(&ChargeCost),
                                   reinterpret_cast<const void*>(&ShownCost)};
    byte_patch::Patch patches[std::size(Sites)];
    for (size_t i = 0; i < std::size(Sites); ++i) {
        patches[i] = Sites[i];
        std::memcpy(patches[i].bytes + Address, &targets[i], sizeof(targets[i]));
    }
    if (byte_patch::Apply(*context, patches, report, size)) {
        std::snprintf(report, size, "on: Lightning Mastery lowers the mana cost of its tab");
    }
}
