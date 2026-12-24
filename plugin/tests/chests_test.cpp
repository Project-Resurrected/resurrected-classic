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
    return failed;
}
