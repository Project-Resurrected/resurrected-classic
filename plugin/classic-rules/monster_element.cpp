// monelem: a monster with absolute stats (monstats noRatio) keeps its elemental damage, and its poison is 1.06b's.
//
// 1.06b's monster init, D2Game 0x6fcd3280, reads every number straight from monstats, so the table port sets noRatio.
// D2R's stat builder 0x3a26c0 then writes El1 to El3 min and max to +24h/+28h, the physical slots, while its ratio path
// and the reader 0x588d50 use +2ch/+30h: the elemental damage would be 0. Found by Resurrected 09.
// The level needs no patch: in a Classic game D2R 0x543d2d already takes it from monstats in every difficulty.
//
// Poison: 1.06b 0x6fcd4c01 takes the damage cells as they are and 5 times the length; D2R's 0x5894bc takes 10 times the
// damage and twice the length. Both count damage per frame in 1/256 of a life point. That code is the only one for the
// poison of a monster's attack, with noRatio or percents, and for the random element (0x58936a) when it falls on poison.
// 0x588d50 around it leaves at once for a unit that is not a monster.
#include "byte_patch.h"

namespace monster_element {

constexpr int PoisonLength(int cell) noexcept { return 5 * cell; }
constexpr int StockPoisonLength(int cell) noexcept { return 2 * cell; }

constexpr byte_patch::Patch Patches[] = {
    // mov [r9+24h],r8d -> +2ch (min) and mov [r9+28h],eax -> +30h (max)
    {0x3a3018, "El1 min", 4, {0x45, 0x89, 0x41, 0x24}, {0x45, 0x89, 0x41, 0x2c}},
    {0x3a3025, "El1 max", 4, {0x41, 0x89, 0x41, 0x28}, {0x41, 0x89, 0x41, 0x30}},
    {0x3a313c, "El2 min", 4, {0x45, 0x89, 0x41, 0x24}, {0x45, 0x89, 0x41, 0x2c}},
    {0x3a3149, "El2 max", 4, {0x41, 0x89, 0x41, 0x28}, {0x41, 0x89, 0x41, 0x30}},
    {0x3a3261, "El3 min", 4, {0x45, 0x89, 0x41, 0x24}, {0x45, 0x89, 0x41, 0x2c}},
    {0x3a326e, "El3 max", 4, {0x41, 0x89, 0x41, 0x28}, {0x41, 0x89, 0x41, 0x30}},
    // lea r9d,[r12+r12*4] / xor r12d,r12d / add r9d,r9d -> mov r9d,r12d / xor r12d,r12d
    {0x5894c0, "poison min", 10, {0x47, 0x8d, 0x0c, 0xa4, 0x45, 0x33, 0xe4, 0x45, 0x03, 0xc9},
     {0x45, 0x8b, 0xcc, 0x90, 0x45, 0x33, 0xe4, 0x90, 0x90, 0x90}},
    // lea r9d,[r13*4], later add r9d,r13d and add r9d,r9d -> mov r9d,r13d
    {0x5894e1, "poison max", 8, {0x46, 0x8d, 0x0c, 0xad, 0x00, 0x00, 0x00, 0x00},
     {0x45, 0x8b, 0xcd, 0x90, 0x90, 0x90, 0x90, 0x90}},
    {0x5894ef, "poison max, 5 times", 3, {0x45, 0x03, 0xcd}, {0x90, 0x90, 0x90}},
    {0x5894f7, "poison max, twice", 3, {0x45, 0x03, 0xc9}, {0x90, 0x90, 0x90}},
    // lea r9d,[r14+r14] -> lea r9d,[r14+r14*4]
    {0x589506, "poison length", 4, {0x47, 0x8d, 0x0c, 0x36}, {0x47, 0x8d, 0x0c, 0xb6}},
};

}  // namespace monster_element

void InstallMonsterElement(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    if (byte_patch::Apply(*context, monster_element::Patches, report, size)) {
        std::snprintf(report, size, "on: elemental damage kept with noRatio, poison as in 1.06b");
    }
}
