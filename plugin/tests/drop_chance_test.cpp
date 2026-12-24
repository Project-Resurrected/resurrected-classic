// Runs the patched NoDrop code itself for 1 to 8 players and compares the chance with 1.06b's min(90, own chance + 20 per
// extra player).
#include "drop_chance.cpp"

#define NOMINMAX
#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstring>

int main() {
    constexpr uint64_t First = 0x440aec, Code = 0x440af2, Next = 0x440b4f;  // cmp r8d,1 / jle Next, the new code, and where it goes on
    constexpr uint8_t Enter[] = {0x56, 0x57, 0x55, 0x48, 0x83, 0xec, 0x60,                       // push rsi, rdi, rbp / sub rsp,0x60
                                 0x8b, 0xf9, 0x8b, 0xf2,                                        // mov edi,ecx / mov esi,edx
                                 0x49, 0x8d, 0xa9, 0x74, 0xff, 0xff, 0xff,                      // lea rbp,[r9-0x8c]
                                 0x48, 0xc7, 0x44, 0x24, 0x50, 0x00, 0x00, 0x00, 0x00,          // mov qword [rsp+0x50],0
                                 0x41, 0x83, 0xf8, 0x01, 0x7e, 0x5d};                           // the game's cmp r8d,1 / jle Next
    constexpr uint8_t Leave[] = {0x8b, 0xc6, 0x48, 0x83, 0xc4, 0x60, 0x5d, 0x5f, 0x5e, 0xc3};  // eax = esi, and back
    auto* page = static_cast<uint8_t*>(VirtualAlloc(nullptr, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
    if (page == nullptr) {
        std::printf("FAILED: no memory\n");
        return 1;
    }
    std::memset(page, 0xcc, 4096);
    std::memcpy(page, Enter, sizeof(Enter));
    uint8_t* code = page + sizeof(Enter) - (Code - First);
    std::memcpy(code + (Next - First), Leave, sizeof(Leave));
    for (const auto& p : drop_chance::Patches) {
        if (p.rva >= Code) {
            std::memcpy(code + (p.rva - First), p.bytes, p.size);
        }
    }
    // columns: Magic, Rare, Set, Unique of the class
    const auto noDrop = reinterpret_cast<int (*)(int picks, int noDrop, int players, uint16_t* columns)>(page);

    int failed = 0;
    for (const int own : {20, 40, 65, 90}) {  // plain monster, Specter, nest, Council Member (95, held to 90 by its class)
        std::printf("own %d%%:", own);
        for (int players = 1; players <= 8; ++players) {
            uint16_t columns[4] = {};
            const int picks = 1000, left = noDrop(picks, picks * (100 - own) / own, players, columns);
            const double chance = 100.0 * picks / (picks + left);
            const int want = std::min(90, own + 20 * (players - 1));
            std::printf("  %d: %.1f", players, chance);
            if (std::fabs(chance - want) > 0.6) {
                std::printf(" (FAILED, 1.06b %d)", want);
                ++failed;
            }
            if (players > 1 && noDrop(97, 3, players, columns) != 3) {
                std::printf(" (FAILED: a class inside a scaled one is scaled again)");
                ++failed;
            }
        }
        std::printf("\n");
    }
    uint16_t elite[4] = {1024};
    if (noDrop(15, 285, 8, elite) != 285) {
        std::printf("FAILED: an elite's class is scaled\n");
        ++failed;
    }
    return failed;
}
