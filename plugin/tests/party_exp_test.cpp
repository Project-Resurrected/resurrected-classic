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
    return failed;
}
