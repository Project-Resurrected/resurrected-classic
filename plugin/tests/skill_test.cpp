// The 1.06b skill formulas.
#include "lightning_mastery.cpp"

namespace {
int g_failed = 0;
void Check(bool ok, const char* what) {
    if (!ok) {
        std::printf("FAILED: %s\n", what);
        ++g_failed;
    }
}
}  // namespace

int main() {
    using namespace lightning_mastery;
    Check(Percent(0) == 0 && Percent(1) == 15 && Percent(20) == 63, "Lightning Mastery 0, 15, 63%");
    // base, shift, least, percent: 1.06b takes the percent before the shift
    Check(Cost(24, 8, 1, 0) == 24 * 256, "without the mastery the full cost");
    Check(Cost(24, 8, 1, 15) == 21 * 256 && Cost(24, 8, 1, 63) == 9 * 256, "24 mana: 21 at 15%, 9 at 63%");
    Check(Cost(1, 7, 1, 63) == 256, "never below 1 point");
    Check(InTab(54) && !InTab(47), "Teleport, not Fire Ball");
    for (const auto& site : Sites) {
        Check((site.bytes[0] == 0x48 && site.bytes[1] == 0xb8) || (site.bytes[0] == 0x49 && site.bytes[1] == 0xba), "the call's target sits where the address goes");
    }
    return g_failed == 0 ? 0 : 1;
}
