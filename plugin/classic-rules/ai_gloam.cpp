// ai-gloam: Gloams (AI WillOWisp, D2R think 0x5b8e20) strike as they appear, as in 1.06b D2Game 0x6fd2dc30.
//
// One that fades in from afar always shoots lightning next. One that fades in beside its target always strikes, or shoots on aip1
// if the target has walked off. In D2R a target that moved turns the blow into another roll and often into flight. Everything else
// is the same code, so the hook only sets what D2R's think takes for the state and the reach.
// Their rare circle in formation needs exactly four Gloams in the rooms within 32. Both searches (0x6fd2e1c3, 0x5b9202) have their
// own filter without a distance test (0x6fd2e8c0, 0x5badd0), so 32 means the same in both.
// aip1-3 must be 1.06b's AIParam 1-3. 1.09d is the same.
#include "ai.h"

namespace {

using namespace ai;

Think g_gloam = nullptr;

void GloamThink(Game* game, Unit* unit, Context* c) noexcept {
    enum { AppearedAfar = 2, AppearedBeside = 3 };
    if (!Ready(c) || (c->Memory(0) != AppearedAfar && c->Memory(0) != AppearedBeside)) {
        g_gloam(game, unit, c);
        return;
    }
    static std::atomic<uint32_t> count;
    Ran(count, "Gloam appeared");
    const int32_t contact = c->contact;
    if (c->Memory(0) == AppearedBeside && contact == 0 && Chance(unit, c->Aip(1))) {
        c->Memory(0) = AppearedAfar;
    }
    c->contact = c->Memory(0) == AppearedBeside;
    g_gloam(game, unit, c);
    c->contact = contact;
}

}  // namespace

void InstallAiGloam(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    static constexpr uint8_t entry[] = {0x48, 0x89, 0x5c, 0x24, 0x20, 0x55, 0x56, 0x57, 0x41, 0x54, 0x41, 0x55, 0x41, 0x56};
    Hook(context, 0x5b8e20, entry, GloamThink, &g_gloam, "Gloams", report, size);
}
