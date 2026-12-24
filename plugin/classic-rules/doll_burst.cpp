// dollburst: a dying undead doll bursts for 75 to 100% of an eighth of its own life, as in 1.06b.
//
// 1.06b D2Game 0x6fcd6ae8 (base class 212 only): the doll's maximum life, times 75 to 100%, divided by 8, as physical damage.
// D2R 0x44529a, for the same class only, takes the highest life of the class in the difficulty and 60 to 100%; the eighth is in
// difficultylevels (ports/difficulty.py).
// Reach: 1.06b hands 4 to a filter that keeps dx*dx + dy*dy <= 3 * r * r (D2Common 0x6fdd498e), 6.9 subtiles; D2R hands 5 to one
// that keeps <= r * r (0x3b2b98). 7 there is 1.06b's 4.
#include "byte_patch.h"

namespace {

constexpr byte_patch::Patch Patches[] = {
    // the stat read from the doll, its level for the table's life: lea edx,[rax+0ch] -> lea edx,[rax+7], maximum life
    {0x4453a6, "own life", 3, {0x8d, 0x50, 0x0c}, {0x8d, 0x50, 0x07}},
    // mov r8d,478h / lea rdx,[...] -> sar eax,8 / mov [rbp-4ch],eax / jmp 0x4453fc, past the read of the table's life
    {0x4453b6, "life in points", 13, {0x41, 0xb8, 0x78, 0x04, 0x00, 0x00, 0x48, 0x8d, 0x15, 0xad, 0x4d, 0x8d, 0x01},
     {0xc1, 0xf8, 0x08, 0x89, 0x45, 0xb4, 0xeb, 0x3e, 0x90, 0x90, 0x90, 0x90, 0x90}},
    // the lowest percent, 3ch -> 4bh, in the three ways D2R multiplies by it
    {0x4454d6, "75%, large", 4, {0x4c, 0x6b, 0xc1, 0x3c}, {0x4c, 0x6b, 0xc1, 0x4b}},
    {0x445502, "75%, larger", 4, {0x44, 0x6b, 0xf2, 0x3c}, {0x44, 0x6b, 0xf2, 0x4b}},
    {0x445508, "75%", 3, {0x6b, 0xcb, 0x3c}, {0x6b, 0xcb, 0x4b}},
    // mov dword [rsp+20h],5 -> 7
    {0x4455e9, "reach", 8, {0xc7, 0x44, 0x24, 0x20, 0x05, 0x00, 0x00, 0x00}, {0xc7, 0x44, 0x24, 0x20, 0x07, 0x00, 0x00, 0x00}},
};

}  // namespace

void InstallDollBurst(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    if (byte_patch::Apply(*context, Patches, report, size)) {
        std::snprintf(report, size, "on: an undead doll bursts for 75 to 100%% of an eighth of its own life");
    }
}
