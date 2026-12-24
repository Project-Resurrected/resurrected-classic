// ai-fallen: Fallen (AI Fallen, D2R think 0x5ae650) run from a comrade's death as far off as in 1.06b D2Game 0x6fd2f2f0.
//
// 1.06b runs when its distance to the dead one is below 20. It halves the sum of both offsets when x is the longer one but quarters
// it otherwise (0x6fd2f3d5, 0x6fd2f3dc), so the reach is 20 along the map's x axis and 40 along y. 1.09d always halves, and D2R
// halves and stops at 15. D2R's distance 0x5968a0 has other callers; the hook acts only for the one call in the Fallen's think.
// The rest is cells: aip1 AIParam 1, aip2 AIParam 3, aip3 AIParam 4, aip4 AIParam 2.
#include "ai.h"

#include <cstdlib>
#include <intrin.h>

namespace {

using namespace ai;

using PointDistanceFn = uint32_t (*)(Unit*, int32_t x, int32_t y) noexcept;
PointDistanceFn g_pointDistance = nullptr;

auto FallenDistance(int32_t dx, int32_t dy) noexcept -> int32_t {
    dx = std::abs(dx);
    dy = std::abs(dy);
    return dx > dy ? (dy + 2 * dx) >> 1 : (dx + 2 * dy) >> 2;
}

auto PointDistanceHook(Unit* unit, int32_t x, int32_t y) noexcept -> uint32_t {
    const uint64_t from = reinterpret_cast<uint64_t>(_ReturnAddress()) - d2r::imageBase;
    int32_t ux = 0, uy = 0;
    if (from != 0x5ae7c2 || !d2r::UnitXY(unit, &ux, &uy)) {
        return g_pointDistance(unit, x, y);
    }
    const bool runs = FallenDistance(ux - x, uy - y) < 20;
    if (runs) {
        static std::atomic<uint32_t> count;
        Ran(count, "Fallen runs from a death");
    }
    return runs ? 0 : 15;  // the think compares with 15
}

}  // namespace

void InstallAiFallen(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    static constexpr uint8_t entry[] = {0x48, 0x89, 0x5c, 0x24, 0x08, 0x48, 0x89, 0x6c, 0x24, 0x18, 0x48, 0x89, 0x74, 0x24, 0x20};
    // call 0x5968a0 / cmp eax, 15 / jb
    static constexpr uint8_t call[] = {0xe8, 0xde, 0x80, 0xfe, 0xff, 0x83, 0xf8, 0x0f, 0x72};
    if (!context->CheckExpectedBytes(0x5ae7bd, call, sizeof(call))) {
        std::snprintf(report, size, "failed: the Fallen's think is not the expected code; they stay as D2R has them");
        return;
    }
    Hook(context, 0x5968a0, entry, PointDistanceHook, &g_pointDistance, "Fallen", report, size);
}
