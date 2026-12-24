// ai-water-watcher: the tentacles in the water (AI Tentacle and TentacleHead, D2R thinks 0x5b51c0 and 0x5b55b0) think as in 1.06b
// D2Game 0x6fd2bfb0 and 0x6fd2c220.
//
// They dive, stay down, come up near a target, and dive again when it is far or on a roll. In 1.06b the two times are frames,
// not seconds, and its tables keep one byte of an AIParam (Fog 0x6ff69a1d): 600 is 88 frames and 500 is 244. A head comes up for a
// target it cannot reach on 75 rolls in 100. aip1-5 must be 1.06b's AIParam 1-5 as it reads them (the low byte).
// In 1.09d the times are seconds. The hook sites are Resurrected 09's.
#include "ai.h"

namespace {

using namespace ai;

Think g_watcherLimb = nullptr;
Think g_watcherHead = nullptr;

enum WatcherState : int32_t { WatcherNew = 0, WatcherDown = 1, WatcherUp = 2 };
constexpr int32_t ModeRises = 14;  // a skill sequence: the head dives or comes up

struct Watcher {
    Game* game;
    Unit* unit;
    const Context& c;
    int32_t& until = c.Memory(1);
    int32_t& state = c.Memory(2);

    bool Due() const noexcept { return until < Frame(game); }
    void Dive(int32_t delay) const noexcept {
        move.cast(game, unit, c.SkillMode(1), c.Skill(1), c.target, 0, 0, 0);
        move.delay(game, unit, delay);
        until = (c.Aip(3) & 0xff) + Frame(game);
        state = WatcherDown;
    }
    void Rise() const noexcept {
        move.cast(game, unit, S1, c.Skill(2), unit, 0, 0, 0);
        until = (c.Aip(4) & 0xff) + Frame(game);
        state = WatcherUp;
    }
};

void WatcherLimbThink(Game* game, Unit* unit, Context* c) noexcept {
    if (c == nullptr || c->control == nullptr || c->record == nullptr) {
        g_watcherLimb(game, unit, c);
        return;
    }
    static std::atomic<uint32_t> count;
    Ran(count, "Water Watcher limb");
    Unit* head = move.owner(unit);
    if (head == nullptr) {
        move.kill(game, unit, nullptr);
        return;
    }
    const auto headMode = d2r::At<int32_t>(head, d2r::rva::UnitMode);
    if (headMode == 12 && Chance(unit, 40)) {
        move.kill(game, unit, move.killerOf(game, head));
        return;
    }
    const Watcher w {game, unit, *c};
    if (w.state == WatcherNew) {
        w.Dive(8);
        return;
    }
    if (w.state != WatcherDown) {
        if ((c->dist > 12 || (c->contact == 0 && Chance(unit, c->Aip(2))) || (headMode == ModeRises && Chance(unit, 50))) && w.Due()) {
            w.Dive(8);
            return;
        }
    } else if ((c->contact != 0 || c->dist < 12) && w.Due() && (headMode != ModeRises || Chance(unit, 5))) {
        w.Rise();
        return;
    } else {
        move.delay(game, unit, c->Aip(5));
        return;
    }
    if (c->contact != 0 && Chance(unit, c->Aip(1))) {
        move.attack(game, unit, A1, c->target);
    } else {
        move.idle(game, unit, c->Aip(5));
    }
}

void WatcherHeadThink(Game* game, Unit* unit, Context* c) noexcept {
    if (c == nullptr || c->control == nullptr || c->record == nullptr) {
        g_watcherHead(game, unit, c);
        return;
    }
    static std::atomic<uint32_t> count;
    Ran(count, "Water Watcher head");
    int32_t dist = c->dist, contact = c->contact;
    Unit* nearest = move.nearest(game, unit, &dist, &contact);
    const Watcher w {game, unit, *c};
    if (w.state == WatcherNew) {
        w.Dive(8);
        return;
    }
    if (w.state != WatcherDown) {
        if ((dist > 12 || (contact == 0 && Chance(unit, c->Aip(2)))) && w.Due()) {
            w.Dive(20);
            return;
        }
    } else if ((contact != 0 || (c->target != nullptr && Chance(unit, 75))) && w.Due()) {
        w.Rise();
        return;
    } else {
        move.delay(game, unit, c->Aip(5));
        return;
    }
    if (Chance(unit, c->Aip(1))) {
        move.attack(game, unit, A1, nearest);
    } else {
        move.idle(game, unit, c->Aip(5));
    }
}

}  // namespace

void InstallAiWaterWatcher(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    static constexpr uint8_t limb[] = {0x48, 0x89, 0x5c, 0x24, 0x08, 0x55, 0x56, 0x57, 0x41, 0x54, 0x41, 0x55, 0x41, 0x56};
    static constexpr uint8_t head[] = {0x48, 0x89, 0x5c, 0x24, 0x08, 0x55, 0x56, 0x57, 0x41, 0x54, 0x41, 0x55, 0x41, 0x56};
    if (Hook(context, 0x5b51c0, limb, WatcherLimbThink, &g_watcherLimb, "Water Watcher limbs", report, size)) {
        Hook(context, 0x5b55b0, head, WatcherHeadThink, &g_watcherHead, "Water Watchers", report, size);
    }
}
