// monresist: each short branch keeps its target, and the text jump lands on the next resist.
#include "monster_resist.cpp"

#include <cstring>

int main() {
    int failed = 0;
    const auto check = [&failed](bool ok, const char* what) {
        if (!ok) {
            std::printf("FAILED: %s\n", what);
            ++failed;
        }
    };
    for (int i = 1; i <= 3; ++i) {
        const byte_patch::Patch& p = Patches[i];
        check(std::memcmp(p.expected, p.bytes, 3) == 0 && p.bytes[3] == 0xeb && p.bytes[4] == p.expected[4], p.what);
    }
    int32_t jump = 0;
    std::memcpy(&jump, Patches[4].bytes + 1, 4);
    check(Patches[4].rva + 5 + jump == 0xcf7a6, "the text jump goes to the next resist");
    return failed;
}
