// flatreduction: runs the patched step 0x452521..0x452614 on its own, and checks the smaller patches.
#include "flat_reduction.cpp"

#include <windows.h>

namespace {
struct Step {
    int32_t damage, resistUsed;
};

// `kind`: 0 no reduction (poison, lengths), 1 physical, 2 elements and drains
auto Run(int32_t damage, int32_t resist, int32_t kind, int32_t physical, int32_t magic, bool ignores = false) -> Step {
    static uint8_t* code = [] {
        auto* at = static_cast<uint8_t*>(VirtualAlloc(nullptr, 0x1000, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
        const uint8_t head[] = {0x55, 0x56, 0x57, 0x41, 0x55, 0x41, 0x56,        // push rbp, rsi, rdi, r13, r14
                                0x48, 0x8b, 0xf1, 0x4c, 0x8b, 0xf2,              // rsi reductions, r14 row
                                0x41, 0x8b, 0xf8, 0x41, 0x8b, 0xc9,              // edi damage, ecx resistance
                                0x44, 0x8b, 0x6c, 0x24, 0x50, 0x33, 0xed,        // mov r13d,[rsp+0x50] / xor ebp,ebp
                                0x45, 0x85, 0xed, 0x74, 0x07, 0x85, 0xc9, 0x0f, 0x4e, 0xe9};  // the game's 0x452521..0x45252b
        const uint8_t tail[] = {0x8b, 0xc5, 0x48, 0xc1, 0xe0, 0x20, 0x48, 0x0b, 0xc7,  // rax = ebp:rdi
                                0x41, 0x5e, 0x41, 0x5d, 0x5f, 0x5e, 0x5d, 0xc3};
        std::memcpy(at, head, sizeof(head));
        std::memset(at + sizeof(head), 0xcc, 0x452614 - 0x45252b);
        std::memcpy(at + sizeof(head), flat_reduction::Sites[0].bytes, flat_reduction::Sites[0].size);
        std::memcpy(at + sizeof(head) + (0x452614 - 0x45252b), tail, sizeof(tail));
        return at;
    }();
    int32_t context[16] = {}, row[16] = {};
    context[0x30 / 4 + 1] = physical;
    context[0x30 / 4 + 2] = magic;
    row[0x20 / 4] = kind;
    using Fn = uint64_t (*)(const int32_t*, const int32_t*, int32_t, int32_t, int32_t);
    const uint64_t result = reinterpret_cast<Fn>(code)(context, row, damage, resist, ignores);
    return {static_cast<int32_t>(result), static_cast<int32_t>(result >> 32)};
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
    constexpr int32_t Point = 256;
    check(Run(40 * Point, 75, 2, 0, 5 * Point).damage == 5 * Point, "40 fire, 75%, reduced by 5: 5 (D2R 8.75)");
    check(Run(40 * Point, 75, 2, 0, 5 * Point).resistUsed == 75, "the resistance used is kept for the absorption");
    check(Run(40 * Point, 75, 2, 0, 12 * Point).damage == 0, "never below 0");
    check(Run(40 * Point, 0, 1, 7 * Point, 5 * Point).damage == 33 * Point, "physical takes its own reduction");
    check(Run(40 * Point, 0, 0, 7 * Point, 5 * Point).damage == 40 * Point, "poison and lengths: no reduction");
    check(Run(40 * Point, 50, 0, 7 * Point, 5 * Point).damage == 20 * Point, "but their resistance");
    check(Run(40 * Point, -150, 1, 10 * Point, 0).damage == 90 * Point, "a negative resistance: 100 - 10");
    check(Run(40 * Point, 100, 1, 0, 0).damage == 0 && Run(40 * Point, 130, 1, 0, 0).resistUsed == 100, "100% and more");
    check(Run(40 * Point, 75, 1, 5 * Point, 0, true).damage == 40 * Point, "ignored: neither resistance nor reduction");
    check(Run(40 * Point, -50, 1, 5 * Point, 0, true).damage == 60 * Point, "ignored: a negative resistance still counts");
    check(Run(8000000, 0, 2, 0, 256).damage == 7999744 && Run(8000000, -150, 2, 0, 0).damage == 20000000, "large damage");

    using flat_reduction::Sites;
    for (int i = 1; i <= 2; ++i) {
        check(std::memcmp(Sites[i].expected + 2, Sites[i].bytes + 2, 4) == 0, "the jump keeps its target");
    }
    for (int i = 3; i <= 5; ++i) {
        check(std::memcmp(Sites[i].expected + 3, Sites[i].bytes + 2, 4) == 0, "the drain keeps its place in the row");
    }
    return failed;
}
