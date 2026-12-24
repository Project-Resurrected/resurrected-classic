// ai-oblivion-knight: an Oblivion Knight's random curse can be Iron Maiden, as in 1.06b.
//
// D2R's think 0x5b7120 with its own row already is 1.06b D2Game 0x6fd27ff0. From afar it casts MonCurseCast, whose curse 1.06b
// rolls out of six (table 0x6fd6f1c0): Amplify Damage, Weaken, Iron Maiden, Life Tap, Decrepify, Lower Resist. D2R's function
// for it (srvdofunc 112, 0x5794b0) rolls out of the other five. Here one cast in six runs the common curse function
// (srvdofunc 30, 0x55c840) with Iron Maiden and the rest stay D2R's. Only Oblivion Knights have the skill.
#include "ai.h"

namespace {

using namespace ai;

using KnightCurseFn = void (*)(Game*, Unit*, int32_t skill, int32_t level) noexcept;
KnightCurseFn g_knightCurse = nullptr;
KnightCurseFn g_commonCurse = nullptr;

void KnightCurse(Game* game, Unit* unit, int32_t skill, int32_t level) noexcept {
    constexpr int32_t ironMaiden = 76;
    static std::atomic<uint32_t> count;
    if (move.roll(unit, 6) != 0) {
        g_knightCurse(game, unit, skill, level);
        return;
    }
    Ran(count, "Oblivion Knight casts Iron Maiden");
    g_commonCurse(game, unit, ironMaiden, level);
}

}  // namespace

void InstallAiOblivionKnight(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    static constexpr uint8_t entry[] = {0x48, 0x89, 0x5c, 0x24, 0x18, 0x55, 0x56, 0x57,
                                        0x41, 0x54, 0x41, 0x55, 0x41, 0x56, 0x41, 0x57};
    static constexpr uint8_t common[] = {0x40, 0x55, 0x53, 0x56, 0x57, 0x41, 0x55, 0x41, 0x56, 0x41, 0x57, 0x48, 0x8d, 0x6c, 0x24, 0xd9};
    if (!context->CheckExpectedBytes(0x55c840, common, sizeof(common))) {
        std::snprintf(report, size, "failed: 0x55c840 is not the expected code; Oblivion Knights stay as D2R has them");
        return;
    }
    g_commonCurse = d2r::Engine<KnightCurseFn>(0x55c840);
    Hook(context, 0x5794b0, entry, KnightCurse, &g_knightCurse, "Oblivion Knight", report, size);
}
