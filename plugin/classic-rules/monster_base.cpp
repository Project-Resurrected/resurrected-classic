// monbase: Nightmare and Hell monsters have the numbers of the monster table, not D2R's weaker ones for Classic games.
//
// 1.06b's monster init, D2Game 0x6fcd3280, sets level, defence, experience and life from the monstats cells of the
// difficulty, and 0x6fcd49b0 does the same for damage and attack rating. Neither scales them.
// D2R weakens every monster with an Align other than 1 (allies, mercenaries, summons) in a Classic game, after the table and
// before champions, uniques and their minions are made:
// - 0x3ae630, called by the server's init (0x544420) and the client's (0x1a3ad5): maximum life x1/2, defence x10/12,
//   experience x10/17 in Nightmare and x10/26 in Hell (table 0x1d094d8), and the level from Normal's cell plus 25 or 50.
// - 0x588d50, the monster's attack: physical damage x10/12, attack rating x10/15. Elemental damage is left alone.
// The character screen's hover texts repeat the attack's step on the table's numbers, to show a chance to hit:
// - 0x1514700, yours on a monster: its defence x10/12.
// - 0x15149f0, a monster's on you: its attack rating x10/15.
// Other game versions never come here: 0x3ae630 returns at once for them, and the other three ask for Classic first.
#include "byte_patch.h"

namespace monster_base {

constexpr byte_patch::Patch Patches[] = {
    // test edx,edx (not Classic) / jne to the ret at the end -> ret
    {0x3ae630, "life, defence, experience", 8, {0x85, 0xd2, 0x0f, 0x85, 0xbd, 0x01, 0x00, 0x00},
     {0xc3, 0xd2, 0x0f, 0x85, 0xbd, 0x01, 0x00, 0x00}},
    // test r12b,r12b (difficulty) / je past the scaling -> the same jump, always
    {0x5890f3, "damage, attack rating", 9, {0x45, 0x84, 0xe4, 0x0f, 0x84, 0x94, 0x00, 0x00, 0x00},
     {0x45, 0x84, 0xe4, 0x90, 0xe9, 0x94, 0x00, 0x00, 0x00}},
    // the same in the hover texts: test r15b,r15b / je and cmp [rbp-69h],dil / je -> jmp
    {0x151487e, "shown defence", 5, {0x45, 0x84, 0xff, 0x74, 0x17}, {0x45, 0x84, 0xff, 0xeb, 0x17}},
    {0x1514c01, "shown attack rating", 6, {0x40, 0x38, 0x7d, 0x97, 0x74, 0x18}, {0x40, 0x38, 0x7d, 0x97, 0xeb, 0x18}},
};

}  // namespace monster_base

void InstallMonsterBase(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    if (byte_patch::Apply(*context, monster_base::Patches, report, size)) {
        std::snprintf(report, size, "on: Nightmare and Hell monsters keep the table's life, defence, attack and experience");
    }
}
