// ai-skeleton-mage: skeleton mages (AI SkeletonMage, D2R think 0x5b46b0) think as in 1.06b D2Game 0x6fd31490.
//
// Beyond 9 they come closer on 30 rolls in 100, nearer than 6 they step back on 0, 30 or 50 by difficulty, within 25 they shoot
// on aip1 (1.06b's AIParam 1: cold ones 20). D2R reads all of these from its row. 1.09d is the same; the hook site is
// Resurrected 09's.
#include "ai.h"

namespace {

using namespace ai;

Think g_skeletonMage = nullptr;

void SkeletonMageThink(Game* game, Unit* unit, Context* c) noexcept {
    if (!Ready(c)) {
        g_skeletonMage(game, unit, c);
        return;
    }
    static std::atomic<uint32_t> count;
    Ran(count, "skeleton mage");
    int32_t dist = c->dist, contact = 0;
    if (Unit* nearest = move.nearest(game, unit, &dist, &contact); nearest != nullptr) {
        dist = move.distance(unit, nearest);
        if (dist > 9 && Chance(unit, 30)) {
            move.speed(unit, 0, 10, 0);
            move.closeTo(game, unit, nearest, 10);
            return;
        }
        static constexpr int32_t stepsBack[] = {0, 30, 50};
        if (dist < 6 && Chance(unit, stepsBack[(std::min)(int32_t {c->difficulty}, 2)])) {
            move.speed(unit, 0, 25, 0);
            if (move.flee(game, unit, nearest, 5, 1) == 0) {
                move.attack(game, unit, A1, c->target);
            }
            return;
        }
        if (dist < 25 && Chance(unit, c->Aip(1))) {
            move.attack(game, unit, A1, nearest);
            return;
        }
    }
    if (Chance(unit, 20)) {
        move.circle(game, unit, c->target, 4, 0);
    } else {
        move.idle(game, unit, 5);
    }
}

}  // namespace

void InstallAiSkeletonMage(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    static constexpr uint8_t entry[] = {0x48, 0x89, 0x5c, 0x24, 0x08, 0x48, 0x89, 0x6c, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x20};
    Hook(context, 0x5b46b0, entry, SkeletonMageThink, &g_skeletonMage, "skeleton mages", report, size);
}
