// fireburst: the explosion of a dead fire enchanted monster follows its life in Normal, in every difficulty, and has 1.06b's reach.
//
// 1.06b D2Game 0x6fcdc0e0 reads the first of the three life cells (record +0x180) whatever the difficulty: half of it as
// physical and half as fire damage, times 60 to 100%. D2R 0x49f650 does the same sum with the difficulty's life; the share
// is in difficultylevels (ports/difficulty.py).
// Reach: both hand 4, 5, 6 by difficulty to the filter of their area damage. 1.06b's keeps dx*dx + dy*dy <= 3 * r * r (D2Common
// 0x6fdd498e): 6.9, 8.7 and 10.4 subtiles. D2R's keeps <= r * r (0x3b2b98): 7, 9 and 10 cover nearly the same.
#include "byte_patch.h"

namespace {

constexpr byte_patch::Patch Patches[] = {
    // the difficulty handed to the stat reader 0x3a26c0: mov r9d,ecx -> xor r9d,r9d
    {0x49f7db, "life of Normal", 3, {0x44, 0x8b, 0xc9}, {0x45, 0x33, 0xc9}},
    // One stretch of 22 bytes in two halves, edx is the difficulty and rsi 0:
    //   add edx,4 / mov [rsp+40h],rsi / mov rcx,8000000000000010h / mov [rbp+10h],rcx
    //   -> cmp edx,1 / sbb edx,-8 (7, 9, 10) / mov [rsp+40h],rsi / lea ecx,[rsi+21h] / ror rcx,1 (the same number) / mov [rbp+10h],rcx
    {0x49fa5f, "reach", 11, {0x83, 0xc2, 0x04, 0x48, 0x89, 0x74, 0x24, 0x40, 0x48, 0xb9, 0x10},
     {0x83, 0xfa, 0x01, 0x83, 0xda, 0xf8, 0x48, 0x89, 0x74, 0x24, 0x40}},
    {0x49fa6a, "reach, second half", 11, {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x48, 0x89, 0x4d, 0x10},
     {0x8d, 0x4e, 0x21, 0x48, 0xd1, 0xc9, 0x48, 0x89, 0x4d, 0x10, 0x90}},
};

}  // namespace

void InstallFireBurst(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    if (byte_patch::Apply(*context, Patches, report, size)) {
        std::snprintf(report, size, "on: a fire enchanted corpse explodes with its Normal life");
    }
}
