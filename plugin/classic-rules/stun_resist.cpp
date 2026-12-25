// stunresist: champions, uniques, super uniques and the bosses shrug off half of the stuns, and only the four act bosses all.
//
// 1.06b D2Game 0x6fd1c5ef, in the function that deals a hit: a monster with the "unique" flag in its spawn record (+0x10, read by
// 0x6fcdb870) is not stunned when bit 0 of the attacker's roll is 0. Andariel, Duriel, Mephisto and Diablo never are (the
// switch at 0x6fd1c623). Every way to become a champion sets that flag too (0x6fcdd440, 0x6fcde320, 0x6fcde3a0), and so does the
// monster setup for the classes in elite.h.
// D2R's stun 0x451c30 rolls 90% for uniques only, and lets every boss of monstats (0x3aeff0) off. Both tests are replaced; the
// limit of 250 frames is the same in both games.
#include "d2r.h"
#include "elite.h"
#include "sig_patch.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

namespace stun_resist {

constexpr auto Immune(int32_t classId) noexcept -> bool {
    return classId == 156 || classId == 211 || classId == 242 || classId == 243;
}

// roll(n) is 0 to n - 1
template <class Roll>
auto Resists(int32_t classId, uint16_t typeFlags, Roll roll) noexcept -> bool {
    const bool elite = (typeFlags & elite::TypeFlags) != 0 || elite::BossClass(classId);
    return (elite && roll(2) == 0) || Immune(classId);
}

namespace {

constexpr int TypeFlags = 0x1a;  // uint16 in a monster's data, read by D2R 0x38e870

// 0x451c67, after "is it a monster": rbp is the attacker, rdi the target
sig_patch::Entry g_site {"stun resistance", "classic-rules", sig_patch::Kind::Code, 0, 0, "8d 50 07 48 8b cf e8 ?? ?? ?? ?? 84 c0 74 3f"};
constexpr size_t Address = 8;  // of the call's target in "mov rax,imm64"
constexpr sig_patch::Site Site {
    &g_site,
    28,
    {0x8d, 0x50, 0x07, 0x48, 0x8b, 0xcf, 0xe8, 0xfe, 0xcb, 0xf3, 0xff, 0x84, 0xc0, 0x74, 0x3f,
     0x48, 0x8b, 0xcd, 0xe8, 0x62, 0x85, 0xef, 0xff, 0x8b, 0x08, 0x4c, 0x69, 0xc1},
    {0x48, 0x8b, 0xcd,                          // mov rcx,rbp
     0x48, 0x8b, 0xd7,                          // mov rdx,rdi
     0x48, 0xb8, 0, 0, 0, 0, 0, 0, 0, 0,        // mov rax,TargetResists
     0xff, 0xd0,                                // call rax
     0x84, 0xc0,                                // test al,al
     0x0f, 0x85, 0xb0, 0x01, 0x00, 0x00,        // jne 0x451e31, the end
     0xeb, 0x44}};                              // jmp 0x451cc7, what follows the boss test

auto TargetResists(d2r::Unit* attacker, d2r::Unit* target) noexcept -> bool {
    const auto* data = d2r::At<const uint8_t*>(target, d2r::rva::UnitData);
    return Resists(d2r::At<int32_t>(target, d2r::rva::UnitClassId), data != nullptr ? d2r::At<uint16_t>(data, TypeFlags) : uint16_t {0},
                   [attacker](uint32_t below) noexcept { return d2r::RandomBelow(d2r::api.unitSeed(attacker), below); });
}

}  // namespace
}  // namespace stun_resist

void InstallStunResist(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    using namespace stun_resist;
    sig_patch::Entry* const entries[] = {&g_site};
    if (!sig_patch::Resolve(context->exeBase, entries, report, size)) {
        return;
    }
    HMODULE self = nullptr;  // the game holds a pointer into this plugin from now on
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
                            reinterpret_cast<LPCWSTR>(&TargetResists), &self)) {
        std::snprintf(report, size, "failed: the plugin could not be kept loaded; nothing patched");
        return;
    }
    sig_patch::Site sites[] = {Site};
    const void* const target = reinterpret_cast<const void*>(&TargetResists);
    std::memcpy(sites[0].bytes + Address, &target, sizeof(target));
    if (sig_patch::Apply(*context, sites, report, size)) {
        std::snprintf(report, size, "on: champions, uniques and bosses resist half of the stuns, the act bosses all");
    }
}
