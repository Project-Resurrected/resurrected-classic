// monresist: no monster is immune, and no resist stops falling at -100.
//
// 1.06b D2Game 0x6fd1be60 has one cap for every target: 75 plus the "maximum" stat, 95 at most; physical has no maximum
// and stops at 95. The one exception, physical 99 for the Itchies class (0x6fd1c026), is not ported: docs/deviations.md.
// It has no lower limit, and neither has the stat sum (D2Common 0x6fdd0910). Nothing asks for 100: Lower Resist
// (0x6fd43250) takes its full amount off any monster.
// D2R's resist step 0x4523e0 caps players only, and three more places treat a monster at 100 as immune. With the cap on,
// physical takes the value part drcap writes at 0x4524d0 (95); with drcap off a monster's physical resist stops at 50.
//
// The lowest total the 1.06b tables reach is -150: Berserk's -50 physical under Amplify Damage's -100. Elements reach -120:
// a base of -50 (Andariel's fire, a player in Hell) under Lower Resist's 70. D2R multiplies up to 0x100000 damage by
// 100 - resist in 32 bits, safe down to -1947, and divides larger damage by 100 first.
#include "byte_patch.h"

namespace {

constexpr byte_patch::Patch Patches[] = {
    // cmp [rsi+24h],ebp / jne past the cap (the target is not a player) -> nop nop
    {0x45249c, "monster cap", 5, {0x39, 0x6e, 0x24, 0x75, 0x57}, {0x39, 0x6e, 0x24, 0x90, 0x90}},
    // a resist of 0 or less, player or monster: mov ecx,-100 / cmp ebx,ecx / cmovg ecx,ebx -> mov ecx,ebx / nops
    {0x4524c4, "floor", 10, {0xb9, 0x9c, 0xff, 0xff, 0xff, 0x3b, 0xd9, 0x0f, 0x4f, 0xcb},
     {0x8b, 0xcb, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90}},
    // resist pierce 0x44f8b0: a monster at 100 is skipped, jl -> jmp
    {0x44f8ee, "pierce", 5, {0x83, 0xfe, 0x64, 0x7c, 0x0a}, {0x83, 0xfe, 0x64, 0xeb, 0x0a}},
    // the same step: pierce from a state counts a fifth against a base of 100, je -> jmp
    {0x44f9e0, "pierce from states", 5, {0x45, 0x84, 0xe4, 0x74, 0x30}, {0x45, 0x84, 0xe4, 0xeb, 0x30}},
    // curses and auras 0x55bfb0: a fifth of the value against a base of 100, jl -> jmp
    {0x55c017, "curses", 5, {0x83, 0xf8, 0x64, 0x7c, 0x20}, {0x83, 0xf8, 0x64, 0xeb, 0x20}},
    // client, the "Immune to ..." line under a monster's name: cmp eax,100 / jl -> jmp to the next resist (0xcf7a6)
    {0xcefc0, "immunity text", 5, {0x83, 0xf8, 0x64, 0x7c, 0x39}, {0xe9, 0xe1, 0x07, 0x00, 0x00}},
};

}  // namespace

void InstallMonsterResist(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    if (byte_patch::Apply(*context, Patches, report, size)) {
        std::snprintf(report, size, "on: no immune monsters, no floor under negative resists");
    }
}
