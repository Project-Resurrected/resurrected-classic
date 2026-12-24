// monbase: D2R's reductions, and the hover texts that repeat them, are left before they change a number.
#include "monster_base.cpp"

#include <cstring>

int main() {
    using namespace monster_base;
    int failed = 0;
    const auto check = [&failed](bool ok, const char* what) {
        if (!ok) {
            std::printf("FAILED: %s\n", what);
            ++failed;
        }
    };
    check(Patches[0].rva == 0x3ae630 && Patches[0].bytes[0] == 0xc3, "returns before the first push");

    const byte_patch::Patch& attack = Patches[1];
    int32_t stock = 0, ours = 0;
    std::memcpy(&stock, attack.expected + 5, 4);
    std::memcpy(&ours, attack.bytes + 5, 4);
    check(attack.expected[3] == 0x0f && attack.expected[4] == 0x84, "D2R skips the scaling in Normal");
    check(attack.bytes[3] == 0x90 && attack.bytes[4] == 0xe9, "here always");
    check(ours == stock && attack.rva + attack.size + ours == 0x589190, "to where Normal goes on");

    const auto always = [](const byte_patch::Patch& patch, uint64_t target) {  // je -> jmp, to the same place
        const uint32_t jump = patch.size - 2;
        return patch.expected[jump] == 0x74 && patch.bytes[jump] == 0xeb &&
               patch.bytes[jump + 1] == patch.expected[jump + 1] &&
               patch.rva + patch.size + patch.bytes[jump + 1] == target;
    };
    check(always(Patches[2], 0x151489a), "the shown chance to hit takes the whole defence");
    check(always(Patches[3], 0x1514c1f), "the shown chance to be hit takes the whole attack rating");
    return failed;
}
