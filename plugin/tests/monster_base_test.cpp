// monbase: both of D2R's reductions are left before they change a number.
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
    return failed;
}
