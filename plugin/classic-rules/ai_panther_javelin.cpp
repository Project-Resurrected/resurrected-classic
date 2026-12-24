// ai-panther-javelin: the cat women with javelins (AI PantherJavelin, D2R think 0x5c2800) think as in 1.06b D2Game 0x6fd2cca0.
//
// They step back from a target in reach or nearer than 8, come closer beyond 12 and throw within 30; D2R derives these distances
// from its row. aip1-5 must be 1.06b's AIParam 1-5. 1.09d is the same; the hook site is Resurrected 09's.
#include "ai.h"

namespace {

using namespace ai;

Think g_pantherJavelin = nullptr;

void PantherJavelinThink(Game* game, Unit* unit, Context* c) noexcept {
    if (!Ready(c)) {
        g_pantherJavelin(game, unit, c);
        return;
    }
    static std::atomic<uint32_t> count;
    Ran(count, "javelin thrower");
    int32_t dist = c->dist, contact = 0;
    Unit* nearest = move.nearest(game, unit, &dist, &contact);
    if ((c->contact != 0 || dist < 8) && Chance(unit, c->Aip(4))) {
        move.flee(game, unit, c->target, 16, 1);
        move.delay(game, unit, c->Aip(5));
        return;
    }
    if (dist > 12 && Chance(unit, c->Aip(1))) {
        move.chase(game, unit, c->target, 4, 0);
        return;
    }
    if (nearest != nullptr && dist < 30) {
        if (Chance(unit, c->Aip(2))) {
            move.attack(game, unit, A1, nearest);
            return;
        }
    } else {
        Search kin;
        move.search(game, unit, &kin, NearestKin, SearchNear);
        if (kin.found != nullptr && kin.dist > c->Aip(3)) {
            move.approach(game, unit, kin.found, 7);
            return;
        }
    }
    move.idle(game, unit, c->Aip(5));
}

}  // namespace

void InstallAiPantherJavelin(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    static constexpr uint8_t entry[] = {0x48, 0x89, 0x5c, 0x24, 0x20, 0x55, 0x56, 0x57, 0x41, 0x56,
                                        0x41, 0x57, 0x48, 0x81, 0xec, 0xc0, 0x00, 0x00, 0x00};
    Hook(context, 0x5c2800, entry, PantherJavelinThink, &g_pantherJavelin, "javelin throwers", report, size);
}
