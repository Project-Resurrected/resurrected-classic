// Shared by the monster AI parts (ai_<monster>.cpp): what D2R hands a think, the engine's AI moves, and the hook.
//
// A think runs as (game, unit, context) and ends in one action or one delay. 1.06b D2Game keeps its thinks in the table at
// 0x6fd6d6c8, D2R at RVA 0x2396e90. Each part's file names the 1.06b think it follows. Where D2R's own think already is the
// 1.06b one, no part exists.
// The moves are a table so that tests/ai_test.cpp can run a whole think against recorders and scripted rolls.
#pragma once

#include <D2RLPlugin/api.h>

#include "d2r.h"
#include "log.h"

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <type_traits>

namespace ai {

using d2r::Game;
using d2r::Unit;

// monmode.txt
enum Mode : int32_t { A1 = 4, A2 = 5, BL = 6, SC = 7, S1 = 8, S2 = 9, S3 = 10, S4 = 11 };

struct Context {
    uint8_t* control;  // the unit's AI control: three ints at 0x44, 0x48, 0x4c (1.06b 0x14, 0x18, 0x1c)
    uint8_t pad08[8];
    Unit* target;
    uint8_t pad18[8];
    int32_t dist;     // to the target
    int32_t contact;  // the target is in melee reach
    const uint8_t* record;  // the monstats row
    uint8_t pad30[8];
    uint8_t difficulty;

    // slot 0, 1, 2: the control's three ints
    int32_t& Memory(int slot) const noexcept { return reinterpret_cast<int32_t*>(control + 0x44)[slot]; }
    // 1.06b's AIParam n, which the monstats port writes to aip<n> for a part that replaces the whole think
    int32_t Aip(int n) const noexcept { return d2r::At<int16_t>(record, 0x90 + (n - 1) * 6 + difficulty * 2); }
    // Skill<n> and Sk<n>mode
    int32_t Skill(int n) const noexcept { return d2r::At<int16_t>(record, 0x1c4 + (n - 1) * 2); }
    // what running adds to walking in percent, 0 to 120, from the row's Velocity and Run
    int32_t RunBonus() const noexcept {
        const int32_t walk = d2r::At<int16_t>(record, 0x68), run = d2r::At<int16_t>(record, 0x6a);
        return walk == 0 ? 0 : std::clamp(run * 100 / walk - 100, 0, 120);
    }
    uint8_t SkillMode(int n) const noexcept { return d2r::At<uint8_t>(record, 0x1d4 + (n - 1)); }
};
static_assert(offsetof(Context, target) == 0x10);
static_assert(offsetof(Context, dist) == 0x20);
static_assert(offsetof(Context, record) == 0x28);
static_assert(offsetof(Context, difficulty) == 0x38);

using Think = void (*)(Game*, Unit*, Context*) noexcept;

// What the engine's unit search writes; a callback that picks units itself may use it freely.
struct Search {
    Unit* found = nullptr;
    Unit* second = nullptr;
    uint64_t pad10 = 0;
    int32_t dist = 0x7fffffff;
    int32_t secondDist = 0x7fffffff;
    int32_t radius = 0;
    int32_t pad24[4] {};
    int32_t count = 0;
    uint8_t pad38[0x28] {};
};
static_assert(offsetof(Search, dist) == 0x18);
static_assert(offsetof(Search, radius) == 0x20);
static_assert(offsetof(Search, count) == 0x34);
using SearchFn = Unit* (*)(Game*, Unit* self, Unit* candidate, Search*) noexcept;
constexpr int32_t SearchNear = 1;        // every unit in the rooms around, through the callback
constexpr int32_t SearchOwnCorpses = 8;  // dead members of the unit's own group: the last one within radius, and their count (1.06b's 9)

// The engine's area search 0x3b2570 (1.06b D2Common 10396): it takes the units of every room that the square of half-width radius
// around x, y touches. `keep` replaces the engine's own filter and with it the distance test, in both games.
struct AreaSearch {
    Unit** units = nullptr;  // what keep kept; the caller frees it, so a keep that collects for itself returns 0
    uint64_t count = 0, capacity = 0;
    void* room = nullptr;
    int32_t (*keep)(uint8_t dataFlag, Unit* candidate, void* data) noexcept = nullptr;
    void* data = nullptr;
    int32_t flags = 0, x = 0, y = 0, radius = 0;
};
static_assert(offsetof(AreaSearch, room) == 0x18 && offsetof(AreaSearch, keep) == 0x20 && offsetof(AreaSearch, data) == 0x28);
static_assert(offsetof(AreaSearch, x) == 0x34 && offsetof(AreaSearch, radius) == 0x3c && sizeof(AreaSearch) == 0x40);

// What a monster tells the others of its group; they read it on their next think.
struct GroupEvent {
    uint8_t pad00[0x10] {};
    int32_t type = 0;
    int32_t aboutType = 0;
    uint32_t aboutId = 0;
    uint8_t pad1c[0xc] {};
};
static_assert(sizeof(GroupEvent) == 0x28);
constexpr int32_t EventAlarm = 1, EventRaising = 10;  // 1.06b's 1 and 14
inline auto KeepNearest(Search* out, Unit* candidate, int32_t dist) noexcept -> void {
    if (dist < out->dist) {
        out->found = candidate;
        out->dist = dist;
    }
}
// Return true to stop.
using MemberFn = bool (*)(Game*, Unit* self, Unit* member, void* out) noexcept;

// Each D2R helper beside its 1.06b counterpart. Those that return an int return 0 when the move could not start.
struct Moves {
    int32_t (*roll)(Unit*, uint32_t below) noexcept;                                           // [0, below) from the unit's seed
    int32_t (*lifePercent)(Unit*) noexcept;                                                    // 0x34a220
    void (*idle)(Game*, Unit*, int32_t frames) noexcept;                                       // 0x4a6d10, 6fd26fd0
    void (*delay)(Game*, Unit*, int32_t frames) noexcept;                                      // 0x4a6e50, 6fd27030: next think only
    void (*attack)(Game*, Unit*, int32_t mode, Unit* target) noexcept;                         // 0x4a78e0, 6fd26e20
    void (*speed)(Unit*, int32_t type, int32_t percent, uint8_t steps) noexcept;               // 0x4a7270, 6fd270d0
    int32_t (*closeTo)(Game*, Unit*, Unit* target, uint8_t dist) noexcept;                     // 0x4a8700, 6fd27380
    int32_t (*approach)(Game*, Unit*, Unit* target, int32_t mode) noexcept;                    // 0x4a8740, 6fd27120
    int32_t (*runIn)(Game*, Unit*, Unit* target, int32_t mode) noexcept;                       // 0x4a8770, 6fd272e0
    int32_t (*flee)(Game*, Unit*, Unit* from, uint8_t dist, int32_t flag) noexcept;            // 0x4a7df0, 6fd273e0
    int32_t (*circle)(Game*, Unit*, Unit* around, uint8_t dist, int32_t flag) noexcept;        // 0x4a7f70, 6fd27770
    int32_t (*wander)(Game*, Unit*, uint8_t dist) noexcept;                                    // 0x4a8320, 6fd27560
    int32_t (*chase)(Game*, Unit*, Unit* target, uint8_t dist, int32_t flag) noexcept;         // 0x4a8090, 6fd27610
    uint8_t (*cast)(Game*, Unit*, uint8_t mode, int32_t skill, Unit* target, int32_t x, int32_t y, uint8_t) noexcept;  // 0x4a7bc0, 6fd26f00
    void (*castSequence)(Game*, Unit*, int32_t skill, Unit* target, int32_t x, int32_t y) noexcept;     // 0x4a7cf0, 6fd26ea0
    int32_t (*canUse)(Game*, Unit*, int32_t skill, Unit* target, int32_t x, int32_t y) noexcept;        // 0x5a7510, 6fcd98c0
    int32_t (*skillLevel)(Unit*, int32_t skill) noexcept;                                      // 0 without the skill
    int32_t (*hasState)(Unit*, int32_t state) noexcept;                                        // 0x3351b0
    void (*setState)(Unit*, int32_t state, int32_t on) noexcept;                               // 0x3354c0
    void (*overlay)(Unit*, int32_t overlay, int32_t) noexcept;                                 // 0x349020
    int32_t (*unitType)(Unit*) noexcept;                                                       // 0x34b9d0
    int32_t (*classId)(Unit*) noexcept;                                                        // 0x1a2d90
    Unit* (*owner)(Unit*) noexcept;                                                            // 0x4a53c0, 6fd265c0
    void (*kill)(Game*, Unit*, Unit* killer) noexcept;                                         // 0x44db20, 6fd1cfa0
    Unit* (*killerOf)(Game*, Unit* dead) noexcept;                                             // 0x48fe20, 6fd1aa60
    int32_t (*levelId)(Unit*) noexcept;                                                        // of the unit's room, 0 without one
    int32_t (*dead)(Unit*) noexcept;                                                           // 0x3af150, 6fd1b4e0: dead or dying
    int32_t (*inMelee)(Unit*) noexcept;                                                        // 0x597450, 6fd37ed0: another unit is
    int32_t (*targetable)(Unit*) noexcept;                                                     // 0x3500e0
    bool (*position)(Unit*, int32_t* x, int32_t* y) noexcept;
    int32_t (*mode)(Unit*) noexcept;                                                           // 0x34ab60
    int32_t (*stat)(Unit*, int32_t stat) noexcept;                                             // itemstatcost id
    int32_t (*friendly)(Unit*, Unit*) noexcept;                                                // 0x2f32d0, D2Common 10541
    int32_t (*clearLine)(Unit*, Unit*) noexcept;                                               // 0x597470, 6fd37ec0
    void (*summonerMet)(Game*, Unit*, Unit* target) noexcept;                                  // 0x5a0b80, 6fd0c140: his quest
    int32_t (*emerge)(Game*, Unit*) noexcept;                                                  // 0x5bafb0, 6fd28c30: 0 when blocked
    int32_t (*distance)(Unit*, Unit*) noexcept;                                                // 0x596720, 6fd36690
    int32_t (*baseClass)(Game*, Unit*) noexcept;                                               // monstats BaseId
    Unit* (*search)(Game*, Unit*, Search*, SearchFn, int32_t kind) noexcept;                   // 0x596340, 6fd37150
    // How many corpses a Corpulent can eat lie in the rooms its area search takes; sets *corpse to number nth of them.
    int32_t (*corpses)(Game*, Unit*, int32_t radius, int32_t nth, Unit** corpse) noexcept;     // 0x3b2570, D2Common 10396
    Unit* (*nearest)(Game*, Unit*, int32_t* dist, int32_t* contact) noexcept;                  // 0x595f80, 6fd37d80: target now
    Unit* (*unitById)(Game*, int32_t type, uint32_t id) noexcept;                              // 0x48fe80, 6fd19dc0
    GroupEvent* (*nextEvent)(Unit*) noexcept;                                                  // 0x4a4800, 6fd262c0
    void (*dropEvent)(Game*, Unit*) noexcept;                                                  // 0x4a4460, 6fd261f0
    void (*tellGroup)(Game*, Unit*, GroupEvent*) noexcept;                                     // 0x4a48a0, 6fd26320
    void (*group)(Game*, Unit*, void* out, MemberFn) noexcept;                                 // 6fd267d0: each member of the unit's group
};
inline Moves move {};

inline void Bind() noexcept {
    move.roll = [](Unit* unit, uint32_t below) noexcept {
        return static_cast<int32_t>(d2r::RandomBelow(d2r::api.unitSeed(unit), below));
    };
    const auto bind = [](auto& fn, uint64_t rva) noexcept { fn = d2r::Engine<std::remove_reference_t<decltype(fn)>>(rva); };
    bind(move.lifePercent, 0x34a220);
    bind(move.idle, 0x4a6d10);
    bind(move.delay, 0x4a6e50);
    bind(move.attack, 0x4a78e0);
    bind(move.speed, 0x4a7270);
    bind(move.closeTo, 0x4a8700);
    bind(move.approach, 0x4a8740);
    bind(move.runIn, 0x4a8770);
    bind(move.flee, 0x4a7df0);
    bind(move.circle, 0x4a7f70);
    bind(move.wander, 0x4a8320);
    bind(move.chase, 0x4a8090);
    bind(move.cast, 0x4a7bc0);
    bind(move.castSequence, 0x4a7cf0);
    bind(move.canUse, 0x5a7510);
    bind(move.hasState, 0x3351b0);
    bind(move.setState, 0x3354c0);
    bind(move.overlay, 0x349020);
    bind(move.unitType, 0x34b9d0);
    bind(move.classId, 0x1a2d90);
    bind(move.owner, 0x4a53c0);
    bind(move.killerOf, 0x48fe20);
    move.kill = [](Game* game, Unit* unit, Unit* killer) noexcept {
        d2r::Engine<void (*)(Game*, Unit*, Unit*, int32_t) noexcept>(0x44db20)(game, unit, killer, 1);
    };
    bind(move.nearest, 0x595f80);
    bind(move.unitById, 0x48fe80);
    bind(move.nextEvent, 0x4a4800);
    bind(move.dropEvent, 0x4a4460);
    bind(move.dead, 0x3af150);
    bind(move.inMelee, 0x597450);
    bind(move.targetable, 0x3500e0);
    bind(move.distance, 0x596720);
    bind(move.search, 0x596340);
    move.corpses = [](Game* game, Unit* unit, int32_t radius, int32_t nth, Unit** corpse) noexcept -> int32_t {
        struct Pick {
            Game* game;
            Unit* self;
            int32_t nth, count;
            Unit** corpse;
        } pick {game, unit, nth, 0, corpse};
        AreaSearch area;
        area.room = d2r::Engine<void* (*)(Unit*) noexcept>(d2r::rva::UnitRoom)(unit);
        area.keep = [](uint8_t, Unit* candidate, void* data) noexcept -> int32_t {
            auto& p = *static_cast<Pick*>(data);
            Search eatable;  // D2R's test of one corpse, 1.06b 0x6fd339d0; its distance limit stays open
            d2r::Engine<SearchFn>(0x5baad0)(p.game, p.self, candidate, &eatable);
            if (eatable.found != nullptr && p.count++ == p.nth) {
                *p.corpse = candidate;
            }
            return 0;
        };
        area.data = &pick;
        area.radius = radius;
        if (move.position(unit, &area.x, &area.y)) {
            d2r::Engine<void (*)(uint8_t, AreaSearch*) noexcept>(0x3b2570)(static_cast<uint8_t>(d2r::DataFlag(game)), &area);
        }
        return pick.count;
    };
    bind(move.mode, 0x34ab60);
    bind(move.friendly, 0x2f32d0);
    bind(move.clearLine, 0x597470);
    bind(move.emerge, 0x5bafb0);
    bind(move.summonerMet, 0x5a0b80);
    move.stat = [](Unit* unit, int32_t stat) noexcept { return d2r::api.unitStat(unit, stat, 0); };
    bind(move.tellGroup, 0x4a48a0);
    move.skillLevel = [](Unit* unit, int32_t skill) noexcept {
        void* known = d2r::Engine<void* (*)(Unit*, int32_t, int32_t) noexcept>(0x33dcd0)(unit, skill, -1);
        return known == nullptr ? 0 : d2r::Engine<int32_t (*)(Unit*, void*, int32_t) noexcept>(0x33d1e0)(unit, known, 1);
    };
    move.position = [](Unit* unit, int32_t* x, int32_t* y) noexcept { return d2r::UnitXY(unit, x, y); };
    move.levelId = [](Unit* unit) noexcept {
        void* room = d2r::Engine<void* (*)(Unit*) noexcept>(d2r::rva::UnitRoom)(unit);
        return room == nullptr ? 0 : d2r::Engine<int32_t (*)(void*) noexcept>(d2r::rva::RoomLevelId)(room);
    };
    move.baseClass = [](Game* game, Unit* unit) noexcept -> int32_t {
        return d2r::Engine<int16_t (*)(uint32_t, int32_t) noexcept>(0x105470)(d2r::DataFlag(game),
                                                                            d2r::At<int32_t>(unit, d2r::rva::UnitClassId));
    };
    move.group = [](Game* game, Unit* unit, void* out, MemberFn each) noexcept {
        // the list the engine walks in 0x4a48a0: the leader's control holds the members' ids
        Unit* leader = move.owner(unit);
        if (leader == nullptr || d2r::At<int32_t>(leader, d2r::rva::UnitType) != 1) {
            return;
        }
        const auto* control = d2r::At<const uint8_t*>(d2r::At<const uint8_t*>(leader, d2r::rva::UnitData), 0x30);
        const auto* node = control == nullptr ? nullptr : d2r::At<const uint8_t*>(control, 0x70);
        while (node != nullptr) {
            const auto id = d2r::At<uint32_t>(node, 0);
            node = d2r::At<const uint8_t*>(node, 8);
            Unit* member = d2r::Engine<Unit* (*)(Game*, int32_t, uint32_t) noexcept>(0x48fe80)(game, 1, id);
            if (member != nullptr && each(game, unit, member, out)) {
                return;
            }
        }
    };
}

inline auto Chance(Unit* unit, int32_t percent) noexcept -> bool { return move.roll(unit, 100) < percent; }

// False without a target, control or record: the part then leaves the think to D2R.
inline auto Ready(const Context* c) noexcept -> bool {
    return c != nullptr && c->control != nullptr && c->target != nullptr && c->record != nullptr;
}

// For a search: the nearest living monster of the same class (1.06b's callback 0x6fd2cc50).
inline auto NearestKin(Game*, Unit* self, Unit* candidate, Search* out) noexcept -> Unit* {
    if (candidate != self && move.unitType(candidate) == 1 && move.classId(candidate) == move.classId(self) && !move.dead(candidate)) {
        KeepNearest(out, candidate, move.distance(self, candidate));
    }
    return nullptr;
}

inline auto Frame(Game* game) noexcept -> int32_t { return d2r::At<int32_t>(game, 0x170); }  // 1.06b 0x6c

// Hooks one think (or think helper) after the loader compared its first bytes, and writes the part's report.
template <class Function, size_t N>
auto Hook(const D2RL::PluginContext* context, uint64_t rva, const uint8_t (&entry)[N], Function part, Function* original,
          const char* what, char* report, size_t size) noexcept -> bool {
    Bind();
    if (!context->InstallInlineHook(rva, entry, N, reinterpret_cast<void*>(part), reinterpret_cast<void**>(original))) {
        std::snprintf(report, size, "failed: 0x%llx is not the expected code; %s stays as D2R has it",
                      static_cast<unsigned long long>(rva), what);
        return false;
    }
    std::snprintf(report, size, "on: %s thinks as in 1.06b", what);
    return true;
}

// Logs the 1st, 100th, 10,000th ... time, so a game check can see that the part ran.
inline void Ran(std::atomic<uint32_t>& count, const char* what) noexcept {
    if (plog::Sample(count)) {
        plog::Info("ai: %s (%u so far)", what, count.load());
    }
}

}  // namespace ai
