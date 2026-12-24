// partyexp: 1.06b's split, and where the patched jump lands.
#include "party_exp.cpp"

int main() {
    using namespace party_exp;
    int failed = 0;
    const auto check = [&failed](bool ok, const char* what) {
        if (!ok) {
            std::printf("FAILED: %s\n", what);
            ++failed;
        }
    };
    check(Share(3000, 100, 60, false) == 1800 && Share(3000, 100, 40, false) == 1200, "split by level, nothing added");
    check(Share(3000, 100, 40, true) == 1320, "the killer gets a tenth more");
    check(Share(199, 100, 60, false) == 60, "whole experience for each level");
    check(Share(19, 100, 60, false) == 60 && Share(19, 100, 15, true) == 16, "at least 1 for each level");

    int32_t jump = 0;
    std::memcpy(&jump, SplitCode + sizeof(SplitCode) - 4, 4);
    check(SplitRva + sizeof(SplitCode) + jump == SplitEnd, "the jump goes to the end of the split");
    check(SplitCode[SplitAddress - 2] == 0x48 && SplitCode[SplitAddress - 1] == 0xb8, "the address follows mov rax");

    const byte_patch::Patch& type = Patches[1];
    const byte_patch::Patch& dead = Patches[2];
    int32_t call = 0, out = 0, stockOut = 0;
    std::memcpy(&call, type.bytes + 8, 4);
    std::memcpy(&out, dead.bytes + 5, 4);
    std::memcpy(&stockOut, dead.expected + 5, 4);
    check(type.rva + type.size == dead.rva, "the two halves of the killer check meet");
    check(type.rva + 12 + call == 0x34c2c0, "the second call asks whether the killer is dead");
    check(type.rva + 4 + type.bytes[3] == dead.rva + 4 && dead.bytes[4] == 0xe9, "another unit type leaves");
    check(dead.rva + 4 + dead.bytes[3] == 0x44a404, "a living killer goes on");
    check(out == stockOut && dead.rva + 9 + out == 0x44a709, "a dead killer leaves");
    return failed;
}
