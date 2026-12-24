// Which of an act's three chest lists an area gets: 100,000 rolls for each level against 1.06b's shares.
#include "chests.cpp"

#include <cmath>

int main() {
    using namespace chests;
    constexpr int Rolls = 100000;
    int failed = 0;
    uint32_t seed[2] = {12345, 666};
    const auto check = [&](int area, int first, int last, double a, double b, double c) {
        int count[3] = {};
        for (int i = 0; i < Rolls; ++i) {
            ++count[List(area, first, last, seed)];
        }
        const double want[] = {a, b, c};
        std::printf("level %2d of %d to %d:", area, first, last);
        for (int i = 0; i < 3; ++i) {
            std::printf("  %5.1f / %.0f", 100.0 * count[i] / Rolls, want[i]);
            if (std::fabs(100.0 * count[i] / Rolls - want[i]) > 0.8) {
                std::printf(" (FAILED)");
                ++failed;
            }
        }
        std::printf("\n");
    };
    // Act 1 in Normal, levels 1 to 28: thirds of 9 levels, and level 28 is left over for the last list alone
    check(1, 1, 28, 100, 0, 0);
    check(9, 1, 28, 100, 0, 0);
    check(10, 1, 28, 50, 50, 0);
    check(18, 1, 28, 50, 50, 0);
    check(19, 1, 28, 0, 50, 50);
    check(28, 1, 28, 0, 0, 100);
    // Act 3 in Hell, 71 to 75: thirds of 1 level; outside the act's range
    check(72, 71, 75, 50, 50, 0);
    check(74, 71, 75, 0, 0, 100);
    check(70, 71, 75, 100, 0, 0);
    check(76, 71, 75, 0, 50, 50);

    static_assert(ActOf(2) == 0 && ActOf(39) == 0 && ActOf(41) == 1 && ActOf(74) == 1 && ActOf(76) == 2 && ActOf(102) == 2 &&
                  ActOf(104) == 3 && ActOf(108) == 3);
    static_assert(IsLarge(5) && IsLarge(181) && !IsLarge(1) && !IsLarge(397));
    // Stands and racks: no exceptional base, no bone or spiked armor, no later version. An item without a normal code is not theirs.
    using item_quality::Code;
    static_assert(!LeftOut(Code("rng"), Code("rng"), 0) && LeftOut(Code("xrn"), Code("rng"), 0) && LeftOut(Code("9ss"), Code("ssd"), 0) &&
                  LeftOut(Code("bhm"), Code("bhm"), 0) && LeftOut(Code("ces"), Code("ces"), 100) && !LeftOut(Code("rin"), 0, 0) &&
                  !LeftOut(Code("rin"), 0x20202020, 0));
    // The loader's picker as in D2RCore 1.3.1, with its slot behind it.
    uint8_t picker[0x208] = {};
    const int filter = 0, other = 0;
    const void* slot = &filter;
    const uint8_t load[] = {0x4c, 0x8b, 0x15, 0x99, 0x00, 0x00, 0x00}, call[] = {0x41, 0xff, 0xd2};  // slot at 0x167 + 0x99
    std::memcpy(picker + 0x160, load, sizeof(load));
    std::memcpy(picker + 0x17a, call, sizeof(call));
    std::memcpy(picker + 0x200, &slot, sizeof(slot));
    if (!Asks(picker, &filter) || Asks(picker, &other) || Asks(nullptr, &filter) || (picker[0x17a] = 0x90, Asks(picker, &filter))) {
        std::printf("FAILED: the check of the loader's picker\n");
        failed = 1;
    }
    return failed;
}
