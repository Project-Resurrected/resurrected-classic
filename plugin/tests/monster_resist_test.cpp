// monresist with drcap: what a resist counts for, that each short branch keeps its target, and where the text jump lands.
#include "monster_resist.cpp"

namespace dr_cap {
#include "dr_cap.cpp"
}

#include <algorithm>
#include <cstring>

namespace {
// D2R 0x4523e0 with the patched bytes: the percent of a hit a monster takes. maximum is the "maximum" stat, -1 for none.
int Taken(int resist, int maximum) {
    const bool capped = Patches[0].bytes[3] == 0x90 && Patches[0].bytes[4] == 0x90;
    const int physicalCap = dr_cap::Patches[0].bytes[6];
    const int cap = std::min(maximum == -1 ? physicalCap : 75 + maximum, 95);
    return 100 - std::min({resist, capped ? cap : resist, 100});
}
}  // namespace

int main() {
    int failed = 0;
    const auto check = [&failed](bool ok, const char* what) {
        if (!ok) {
            std::printf("FAILED: %s\n", what);
            ++failed;
        }
    };
    check(Taken(100, -1) == 5 && Taken(80, -1) == 20, "physical: 100 takes 5%, 80 takes 20%");
    check(Taken(100, 0) == 25 && Taken(130, 0) == 25 && Taken(60, 0) == 40, "an element: 100 or more takes 25%");
    check(Taken(100, 10) == 15 && Taken(100, 40) == 5, "an element with a raised maximum: 95 at most");
    check(Taken(-120, 0) == 220 && Taken(-150, -1) == 250, "the lowest totals of the 1.06b tables");

    const byte_patch::Patch& floor = Patches[1];
    check(floor.rva == 0x4524c4 && floor.bytes[0] == 0x8b && floor.bytes[1] == 0xcb, "a negative resist is taken as it is");
    check(int64_t {0x100000} * (100 + 150) < INT32_MAX, "the 32-bit product holds at the lowest total");

    for (int i = 2; i <= 4; ++i) {
        const byte_patch::Patch& p = Patches[i];
        check(std::memcmp(p.expected, p.bytes, 3) == 0 && p.bytes[3] == 0xeb && p.bytes[4] == p.expected[4], p.what);
    }
    int32_t jump = 0;
    std::memcpy(&jump, Patches[5].bytes + 1, 4);
    check(Patches[5].rva + 5 + jump == 0xcf7a6, "the text jump goes to the next resist");
    return failed;
}
