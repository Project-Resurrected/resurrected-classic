// monelem: 1.06b's poison from the table cells, and the factors in the patched code.
#include "monster_element.cpp"

int main() {
    using namespace monster_element;
    int failed = 0;
    const auto check = [&failed](bool ok, const char* what) {
        if (!ok) {
            std::printf("FAILED: %s\n", what);
            ++failed;
        }
    };
    // Radament: 20 to 30, length 1000, of which 1.06b keeps the low byte
    constexpr int Frames = PoisonLength(1000 & 0xff);
    check(Frames == 1160 && 20 * Frames / 256 == 90 && 30 * Frames / 256 == 135, "Radament: 90 to 135 in 46 seconds");
    check(10 * 20 * StockPoisonLength(232) == 4 * 20 * PoisonLength(232), "D2R's factors make four times the damage");

    // lea r9d,[r14+r14*n]: the top two bits of the last byte are the power of 2, the other six r14 twice
    const byte_patch::Patch& length = Patches[10];
    const auto factor = [](uint8_t sib) { return 1 + (1 << (sib >> 6)); };
    check(length.rva == 0x589506 && factor(length.expected[3]) == StockPoisonLength(1), "D2R's length factor");
    check(factor(length.bytes[3]) == PoisonLength(1) && (length.bytes[3] & 0x3f) == 0x36, "1.06b's length factor");

    const auto moves = [](const byte_patch::Patch& patch, uint8_t modrm) {
        return patch.bytes[0] == 0x45 && patch.bytes[1] == 0x8b && patch.bytes[2] == modrm;
    };
    check(moves(Patches[6], 0xcc) && moves(Patches[7], 0xcd), "r9d is the cell itself: r12d (min), r13d (max)");
    check(Patches[6].bytes[4] == 0x45 && Patches[6].bytes[5] == 0x33 && Patches[6].bytes[6] == 0xe4, "r12d is still 0");
    return failed;
}
