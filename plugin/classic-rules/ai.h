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

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstdio>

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
};
static_assert(offsetof(Context, target) == 0x10);
static_assert(offsetof(Context, dist) == 0x20);
static_assert(offsetof(Context, record) == 0x28);
static_assert(offsetof(Context, difficulty) == 0x38);

using Think = void (*)(Game*, Unit*, Context*) noexcept;

// Each D2R helper beside its 1.06b counterpart. Those that return an int return 0 when the move could not start.
struct Moves {
    int32_t (*roll)(Unit*, uint32_t below) noexcept;                                           // [0, below) from the unit's seed
    int32_t (*lifePercent)(Unit*) noexcept;                                                    // 0x34a220
    void (*idle)(Game*, Unit*, int32_t frames) noexcept;                                       // 0x4a6d10, 6fd26fd0
    void (*attack)(Game*, Unit*, int32_t mode, Unit* target) noexcept;                         // 0x4a78e0, 6fd26e20
    void (*speed)(Unit*, int32_t type, int32_t percent, uint8_t steps) noexcept;               // 0x4a7270, 6fd270d0
    int32_t (*approach)(Game*, Unit*, Unit* target, int32_t mode) noexcept;                    // 0x4a8740, 6fd27120
    int32_t (*flee)(Game*, Unit*, Unit* from, uint8_t dist, int32_t flag) noexcept;            // 0x4a7df0, 6fd273e0
    int32_t (*circle)(Game*, Unit*, Unit* around, uint8_t dist, int32_t flag) noexcept;        // 0x4a7f70, 6fd27770
    int32_t (*chase)(Game*, Unit*, Unit* target, uint8_t dist, int32_t flag) noexcept;         // 0x4a8090, 6fd27610
    uint8_t (*cast)(Game*, Unit*, uint8_t mode, int32_t skill, Unit* target, int32_t x, int32_t y, uint8_t) noexcept;  // 0x4a7bc0, 6fd26f00
};
inline Moves move {};

inline void Bind() noexcept {
    move.roll = [](Unit* unit, uint32_t below) noexcept {
        return static_cast<int32_t>(d2r::RandomBelow(d2r::api.unitSeed(unit), below));
    };
    const auto bind = [](auto& fn, uint64_t rva) noexcept { fn = d2r::Engine<std::remove_reference_t<decltype(fn)>>(rva); };
    bind(move.lifePercent, 0x34a220);
    bind(move.idle, 0x4a6d10);
    bind(move.attack, 0x4a78e0);
    bind(move.speed, 0x4a7270);
    bind(move.approach, 0x4a8740);
    bind(move.flee, 0x4a7df0);
    bind(move.circle, 0x4a7f70);
    bind(move.chase, 0x4a8090);
    bind(move.cast, 0x4a7bc0);
}

inline auto Chance(Unit* unit, int32_t percent) noexcept -> bool { return move.roll(unit, 100) < percent; }

// False without a target, control or record: the part then leaves the think to D2R.
inline auto Ready(const Context* c) noexcept -> bool {
    return c != nullptr && c->control != nullptr && c->target != nullptr && c->record != nullptr;
}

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
