// monresist: no monster is immune. A resist above 75 counts as 75, as a player's does.
//
// 1.06b D2Game 0x6fd1be60 has one cap for every target: 75 plus the "maximum" stat, 95 at most; physical, which has no
// maximum, stops at 95 (part drcap). Nothing in it asks for 100, and its curses and Conviction (0x6fd444b0) land in full.
// D2R's resist step 0x4523e0 caps players only, and three more places treat a monster at 100 as immune.
#include "byte_patch.h"

namespace {

constexpr byte_patch::Patch Patches[] = {
    // cmp [rsi+24h],ebp / jne past the cap (the target is not a player) -> nop nop
    {0x45249c, "monster cap", 5, {0x39, 0x6e, 0x24, 0x75, 0x57}, {0x39, 0x6e, 0x24, 0x90, 0x90}},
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
        std::snprintf(report, size, "on: monster resists cap at 75%%, no immunity");
    }
}
