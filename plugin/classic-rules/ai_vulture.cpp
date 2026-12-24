// ai-vulture: vultures (AI Vulture, D2R think 0x5b8620) wait 12 frames after a blow, as in 1.06b D2Game 0x6fd28650.
//
// The rest of D2R's think with its own row is 1.06b's. After a blow D2R goes on at once; 1.09d waits 13 to 23 frames.
// The hook site is Resurrected 09's.
#include "ai.h"

namespace {

using namespace ai;

Think g_vulture = nullptr;

void VultureThink(Game* game, Unit* unit, Context* c) noexcept {
    const auto mode = [&]() noexcept { return d2r::At<int32_t>(unit, d2r::rva::UnitMode); };
    const bool inReach = c != nullptr && c->contact != 0 && mode() != A1;
    g_vulture(game, unit, c);
    if (inReach && mode() == A1) {
        static std::atomic<uint32_t> count;
        Ran(count, "vulture strikes and waits");
        move.delay(game, unit, 12);
    }
}

}  // namespace

void InstallAiVulture(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    static constexpr uint8_t entry[] = {0x48, 0x89, 0x5c, 0x24, 0x20, 0x55, 0x56, 0x57, 0x41, 0x54, 0x41, 0x55, 0x41, 0x56};
    Hook(context, 0x5b8620, entry, VultureThink, &g_vulture, "vultures", report, size);
}
