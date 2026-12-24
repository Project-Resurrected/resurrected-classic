// ai-vampire: Ghoul Lords and their kin (AI Vampire, D2R think 0x5b7590) think as in 1.06b D2Game 0x6fd2a8c0.
//
// aip5 says which spells one knows: 1 fire bolts at the nearest target, 2 a fire wall, 4 a meteor. Below 33% life it runs, and
// until it is above 75% it keeps away and casts; D2R mixes both states, shoots less and has a pause between spells.
// aip1-5 must be 1.06b's AIParam 1-5. In 1.09d only a blocked first retreat ends differently. The hook site is Resurrected 09's.
#include "ai.h"

namespace {

using namespace ai;

Think g_vampire = nullptr;

void VampireThink(Game* game, Unit* unit, Context* c) noexcept {
    if (c == nullptr || c->control == nullptr || c->record == nullptr) {
        g_vampire(game, unit, c);
        return;
    }
    static std::atomic<uint32_t> count;
    Ran(count, "vampire");
    int32_t& running = c->Memory(0);
    int32_t& farthest = c->Memory(1);  // the greatest distance under 20 while something was in melee
    int32_t& roused = c->Memory(2);
    Unit* target = c->target;
    if (target == nullptr) {
        roused = 0;
        move.idle(game, unit, 10);
        return;
    }
    const bool bolts = (c->Aip(5) & 1) != 0, wall = (c->Aip(5) & 2) != 0, meteor = (c->Aip(5) & 4) != 0;
    const auto cast = [&](int slot, Unit* at) noexcept { move.cast(game, unit, c->SkillMode(slot), c->Skill(slot), at, 0, 0, 0); };
    const auto shoot = [&](Unit* at) noexcept { cast(Chance(unit, 50) ? 1 : 4, at); };  // 169, or 183 with missile 277
    const auto walkIn = [&]() noexcept { move.approach(game, unit, target, 7); };
    const auto circle = [&]() noexcept { move.circle(game, unit, target, 4, 0); };
    int32_t nearDist = 0, nearContact = 0;
    Unit* nearest = move.nearest(game, unit, &nearDist, &nearContact);

    if (move.inMelee(unit)) {
        roused = 1;
        if (c->dist < 20 && farthest < c->dist) {
            farthest = c->dist;
        }
        if (c->contact != 0) {
            if (move.roll(unit, 100) > 30 || !bolts) {
                move.attack(game, unit, A1, target);
            } else {
                shoot(target);
            }
            return;
        }
    }
    const int32_t life = move.lifePercent(unit);
    if (running == 1) {
        if (life > 75) {
            running = 0;
            walkIn();
            return;
        }
        if (c->dist < 14 || c->dist <= farthest) {
            const int32_t walk = d2r::At<int16_t>(c->record, 0x68), run = d2r::At<int16_t>(c->record, 0x6a);
            move.speed(unit, 0, walk == 0 ? 0 : std::clamp(run * 100 / walk - 100, 0, 120), 0);
            if (move.flee(game, unit, target, 8, 1) != 0) {
                return;
            }
        }
        if (c->dist >= c->Aip(3) || !Chance(unit, c->Aip(2))) {
            move.idle(game, unit, 15);
        } else if (Chance(unit, 21) && wall) {
            cast(2, target);
        } else if (nearDist > 20 || !bolts) {
            if (wall) {
                cast(2, target);
            } else {
                move.idle(game, unit, 15);
            }
        } else if (nearest == nullptr) {
            circle();
        } else {
            shoot(nearest);
        }
        return;
    }
    running = 0;
    if (life < 33) {
        running = 1;
        move.flee(game, unit, target, 8, 0);
        return;
    }
    if (c->contact != 0) {
        roused = 1;
        if (Chance(unit, c->Aip(1))) {
            if (move.roll(unit, 100) > 30 || !bolts) {
                move.attack(game, unit, A1, target);
                return;
            }
            if (nearest != nullptr) {
                shoot(nearest);
                return;
            }
        }
        if (Chance(unit, 33)) {
            circle();
        } else {
            move.idle(game, unit, 15);
        }
        return;
    }
    if (c->dist >= c->Aip(3)) {
        if (roused != 0) {
            walkIn();
        } else {
            move.idle(game, unit, 15);
        }
        return;
    }
    roused = 1;
    if (!Chance(unit, c->Aip(2))) {
        if (c->dist > 10) {
            walkIn();
        } else if (Chance(unit, 33)) {
            circle();
        } else if (c->dist < 5 && Chance(unit, 50)) {
            move.flee(game, unit, target, 8, 0);
        } else {
            move.idle(game, unit, 10);
        }
        return;
    }
    const int32_t weight = (bolts ? 50 : 0) + (wall ? 25 : 0) + (meteor ? 25 : 0);
    int32_t roll = weight == 0 ? 0 : move.roll(unit, weight);
    const int32_t level = move.levelId(unit);
    if (level >= 1 && level < 40) {
        roll = 0;  // in Act I (the Catacombs) they only shoot when they can
    }
    if (roll < 50 && nearDist <= 20 && bolts) {
        if (nearest == nullptr) {
            circle();
        } else {
            shoot(nearest);
        }
    } else if (roll < 75 && wall) {
        cast(2, target);
    } else if (meteor) {
        cast(3, target);
    } else {
        walkIn();
    }
}

}  // namespace

void InstallAiVampire(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    static constexpr uint8_t entry[] = {0x48, 0x89, 0x5c, 0x24, 0x08, 0x55, 0x56, 0x57, 0x41, 0x54,
                                        0x41, 0x55, 0x41, 0x56, 0x41, 0x57, 0x48, 0x83, 0xec, 0x60};
    Hook(context, 0x5b7590, entry, VampireThink, &g_vampire, "vampires", report, size);
}
