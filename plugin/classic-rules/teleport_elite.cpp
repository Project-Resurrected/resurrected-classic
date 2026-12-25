// elitetele: when a Teleporting unique jumps, and what it heals.
//
// Both games: 40 in 100 thinks, then a jump to a free spot near the monster itself, if a monster that does not fight hand to
// hand (IsMelee 0 in monstats, the Afflicted and the council aside) is close to its target, or any monster is below 30% life.
// 1.06b D2Game 0x6fd363e0 (from 0x6fd364ae): "close" is under 5, there is no further roll, and below 30% life 30 in 100
// heal a sixth of full life before the spot is looked for.
// D2R 0x4a3350: under 10, a further roll of 15 in 100, and 25 in 100 heal the monster's level in life after a spot is found.
#include "sig_patch.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

namespace teleport_elite {

using sig_patch::Kind;
sig_patch::Entry Distance {"teleport distance", "monsters", Kind::Code, 0, 0, "83 7e 20 0a 0f 83 ?? ?? ?? ??"};
sig_patch::Entry SecondRoll {"teleport second roll", "monsters", Kind::Code, 0, 0,
                             "48 8b cf e8 ?? ?? ?? ?? 8b 08 4c 69 c1 c5 90 c6 6a 8b 48 04 4c 03 c1 44 89 00 49 8b c8 48 c1 e9 20 89 48 04 "
                             "b8 1f 85 eb 51 41 f7 e0 c1 ea 05 6b c2 64 44 2b c0 41 83 f8 0f"};
sig_patch::Entry LateHeal {"teleport heal", "monsters", Kind::Code, 0, 0, "41 83 fe 1e 0f 8d ?? ?? ?? ??"};
sig_patch::Entry AddStat {"add to a stat", "stats", Kind::Rip, 1, 5, "e8 ?? ?? ?? ?? c6 46 08 00 44 89 36"};

constexpr size_t HealAddress = 8;  // of the call's target in "mov rax,imm64"
constexpr uint32_t RollSize = 63;  // of the second roll: the spot search starts behind it (0x4a3495)
constexpr sig_patch::Site Sites[] = {
    // cmp dword [rsi+0x20],10 -> 5
    {&Distance, 4, {0x83, 0x7e, 0x20, 0x0a}, {0x83, 0x7e, 0x20, 0x05}},
    {&SecondRoll, 20,
     {0x48, 0x8b, 0xcf, 0xe8, 0x82, 0x6d, 0xea, 0xff, 0x8b, 0x08, 0x4c, 0x69, 0xc1, 0xc5, 0x90, 0xc6, 0x6a, 0x8b, 0x48, 0x04},
     {0x48, 0x8b, 0xcf,                    // mov rcx,rdi (the monster)
      0x41, 0x8b, 0xd6,                    // mov edx,r14d (its life in percent)
      0x48, 0xb8, 0, 0, 0, 0, 0, 0, 0, 0,  // mov rax,Heal
      0xff, 0xd0,                          // call rax
      0xeb, RollSize - 20}},               // jmp to the spot search
    // cmp r14d,30 / jge past the heal -> cmp r14d,r14d / nop: always past it
    {&LateHeal, 4, {0x41, 0x83, 0xfe, 0x1e}, {0x45, 0x3b, 0xf6, 0x90}},
};

constexpr int32_t Life = 6, LowLife = 30, HealChance = 30;

// What a monster gains: under 30% of its life plus a sixth never passes the maximum.
inline int32_t HealAmount(int32_t lifePercent, int32_t maxLife, uint32_t* seed) noexcept {
    return lifePercent < LowLife && d2r::RandomBelow(seed, 100) < HealChance ? maxLife / 6 : 0;
}

void Heal(d2r::Unit* monster, int32_t lifePercent) noexcept {
    const int32_t maxLife = d2r::Engine<int32_t (*)(d2r::Unit*) noexcept>(d2r::sig::UnitMaxLife)(monster);
    if (const int32_t amount = HealAmount(lifePercent, maxLife, d2r::api.unitSeed(monster)); amount != 0) {
        d2r::Engine<void (*)(d2r::Unit*, int32_t, int32_t, int32_t) noexcept>(AddStat)(monster, Life, amount, 0);
    }
}

}  // namespace teleport_elite

void InstallTeleportElite(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    using namespace teleport_elite;
    sig_patch::Entry* const entries[] = {&Distance, &SecondRoll, &LateHeal, &AddStat};
    if (!sig_patch::Resolve(context->exeBase, entries, report, size)) {
        return;
    }
    HMODULE self = nullptr;  // the game holds a pointer into this plugin from now on
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
                            reinterpret_cast<LPCWSTR>(&Heal), &self)) {
        std::snprintf(report, size, "failed: the plugin could not be kept loaded; nothing patched");
        return;
    }
    sig_patch::Site sites[] = {Sites[0], Sites[1], Sites[2]};
    const void* const heal = reinterpret_cast<const void*>(&Heal);
    std::memcpy(sites[1].bytes + HealAddress, &heal, sizeof(heal));
    if (sig_patch::Apply(*context, sites, report, size)) {
        std::snprintf(report, size, "on: Teleporting uniques jump and heal as in 1.06b");
    }
}
