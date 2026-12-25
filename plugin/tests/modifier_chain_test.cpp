// modifierchain: which timers go to the loop over all modifiers, and where the jumps land.
#include "modifier_chain.cpp"

int main() {
    using namespace modifier_chain;
    int failed = 0;
    const auto check = [&failed](bool ok, const char* what) {
        if (!ok) {
            std::printf("FAILED: %s\n", what);
            ++failed;
        }
    };
    constexpr uint64_t Start = 0x49d2ac;
    const uint8_t* const code = Sites[0].bytes;
    int32_t loop = 0;
    std::memcpy(&loop, code + 11, sizeof(loop));
    check(code[2] == 31 - 1 && code[3] == 0x77, "ids 1 to 31 go on, 0 and 32 up jump away");
    check(Start + 5 + code[4] == 0x49d2d4 && code[4] == Sites[0].expected[4], "the others: D2R's own way");
    check(code[5] == 0xbf && code[6] == 2, "the loop's event is 2, the timer");
    check(Start + 15 + loop == 0x49d3a4, "the loop over all nine modifiers");
    return failed;
}
