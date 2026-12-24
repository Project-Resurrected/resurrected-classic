// dualwield: with a weapon in each hand a Barbarian swings at the swinging hand's own rate plus 10, as in 1.06b.
//
// 1.06b D2Common 0x6fdd6aa0: a Barbarian's rate counts only the weapon that swings (the other hand's stat list is off), and
// when both hands hold a weapon (item type 45, thrown ones too) it adds 10. Every attack does, whatever the skill.
// D2R 0x350b40 has the swinging hand's rate in r15d (0x34bf60 leaves only that weapon on). Only for skills whose `weapsel` is
// above 1 (Double Swing, Double Throw, Frenzy, Whirlwind, Kick) it goes on to measure both hands and takes the average; Attack,
// Bash, Stun, Concentrate and Berserk keep the hand's own rate. Both games do this in the code that host and client share.
//
// The first patch sends every skill through D2R's block, the second gives its end 1.06b's rule. Units that cannot hold two
// weapons turn off before it (0x3484e0), so no other Classic class gets there. A shield, an empty hand or a two-hander fails
// the test of both hands and keeps its rate, and so does a monster. The block turns the weapons' stat lists on and off to
// measure them; 0x351410 sets them back to the swinging hand in every case, as it does for Whirlwind with one weapon.
#include "byte_patch.h"

namespace dual_wield {

constexpr byte_patch::Patch Patches[] = {
    // cmp byte [skill+0x208],1 / ja -> jmp
    {0x35129c, "skills that count both hands", 9, {0x80, 0xbb, 0x08, 0x02, 0x00, 0x00, 0x01, 0x77, 0x1f},
     {0x80, 0xbb, 0x08, 0x02, 0x00, 0x00, 0x01, 0xeb, 0x1f}},
    // is it a monster with two weapons / ... -> cmp dword [rsi],0 (a player) / jne end / test r13b,r13b (first weapon) / je end /
    // cmp [rbp+0x18],r14b (the other one) / je end / add r15d,10 / jmp end. The average behind it is no longer reached.
    {0x3513cb, "average of both hands", 22,
     {0x83, 0x3e, 0x01, 0x75, 0x10, 0x48, 0x8b, 0xce, 0xe8, 0x38, 0x71, 0xff, 0xff, 0x85, 0xc0, 0x74,
      0x04, 0xb0, 0x01, 0xeb, 0x02, 0x32},
     {0x83, 0x3e, 0x00, 0x75, 0x3d, 0x45, 0x84, 0xed, 0x74, 0x38, 0x44, 0x38, 0x75, 0x18, 0x74, 0x32,
      0x41, 0x83, 0xc7, 0x0a, 0xeb, 0x2c}},
};

}  // namespace dual_wield

void InstallDualWield(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    if (byte_patch::Apply(*context, dual_wield::Patches, report, size)) {
        std::snprintf(report, size, "on: two weapons swing at the swinging weapon's rate + 10");
    }
}
