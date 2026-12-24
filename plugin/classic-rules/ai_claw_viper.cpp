// ai-claw-viper: Claw Vipers (D2R think 0x5acdb0) think as in 1.06b D2Game 0x6fd2d2c0.
//
// Out of reach a 1.06b viper first rolls aip3 to walk in, then, nearer than 8, aip4 to charge. D2R charges first and then walks
// in half the time. aip1-5 must be 1.06b's AIParam 1-5. 1.09d is the same; the hook site is Resurrected 09's.
#include "ai.h"

namespace {

using namespace ai;

Think g_clawViper = nullptr;

void ClawViperThink(Game* game, Unit* unit, Context* c) noexcept {
    if (!Ready(c)) {
        g_clawViper(game, unit, c);
        return;
    }
    static std::atomic<uint32_t> count;
    Ran(count, "Claw Viper");
    constexpr int32_t stateCharging = 0x5a;
    if (c->Memory(0) != 0) {
        move.setState(unit, stateCharging, 0);
    }
    if (c->contact != 0) {
        if (Chance(unit, c->Aip(1))) {
            move.attack(game, unit, Chance(unit, c->Aip(2)) ? A1 : A2, c->target);
            return;
        }
    } else {
        if (Chance(unit, c->Aip(3))) {
            move.approach(game, unit, c->target, 7);
            return;
        }
        if (c->dist < 8 && Chance(unit, c->Aip(4))) {
            int32_t x = 0, y = 0;
            move.position(c->target, &x, &y);
            if (move.canUse(game, unit, c->Skill(1), c->target, x, y) != 0) {
                move.cast(game, unit, c->SkillMode(1), c->Skill(1), c->target, 0, 0, 0);
                move.setState(unit, stateCharging, 1);
                c->Memory(0) = 1;
                return;
            }
        }
    }
    move.idle(game, unit, c->Aip(5));
}

}  // namespace

void InstallAiClawViper(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    static constexpr uint8_t entry[] = {0x48, 0x89, 0x5c, 0x24, 0x08, 0x55, 0x56, 0x57, 0x41, 0x54,
                                        0x41, 0x55, 0x41, 0x56, 0x41, 0x57, 0x48, 0x83, 0xec, 0x50};
    Hook(context, 0x5acdb0, entry, ClawViperThink, &g_clawViper, "Claw Viper", report, size);
}
