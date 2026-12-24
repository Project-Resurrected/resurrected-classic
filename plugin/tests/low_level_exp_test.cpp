// lowexp: 1.06b's percents in D2R's 256ths, and the one value that changes.
#include "low_level_exp.cpp"

int main() {
    using namespace low_level_exp;
    int failed = 0;
    const auto check = [&failed](bool ok, const char* what) {
        if (!ok) {
            std::printf("FAILED: %s\n", what);
            ++failed;
        }
    };
    // D2R's own values for the steps it shares with 1.06b
    check(In256ths(88) == 225 && In256ths(68) == 174 && In256ths(36) == 92 && In256ths(15) == 38, "monster above");
    check(In256ths(81) == 207 && In256ths(62) == 159 && In256ths(43) == 110 && In256ths(24) == 61, "monster below");
    check(In256ths(5) == 13 && Patches[0].bytes[4] == 13, "5 percent is 13");
    check(1000 * Patches[0].bytes[4] / 256 == 50 && 1000 * Patches[0].expected[4] / 256 == 19, "50 of 1000, not 19");
    check(Patches[0].rva == 0x1d1ac68 + 4 * 9, "slots 9 and 10");
    return failed;
}
