// Runs the patched NoDrop code itself for 1 to 8 players and compares the chance with 1.06b's min(90, own chance + 20 per
// extra player).
#include "drop_chance.cpp"

#define NOMINMAX
#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstring>

int main() {
    constexpr uint64_t First = 0x440af2, Next = 0x440b4f;  // the replaced code and where it goes on
    constexpr uint8_t Enter[] = {0x56, 0x57, 0x8b, 0xf9, 0x8b, 0xf2};        // push rsi / push rdi / mov edi,ecx / mov esi,edx
    constexpr uint8_t Leave[] = {0x8b, 0xc6, 0x5f, 0x5e, 0xc3};              // mov eax,esi / pop rdi / pop rsi / ret
    auto* page = static_cast<uint8_t*>(VirtualAlloc(nullptr, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
    if (page == nullptr) {
        std::printf("FAILED: no memory\n");
        return 1;
    }
    std::memset(page, 0xcc, 4096);
    uint8_t* code = page + sizeof(Enter);
    std::memcpy(page, Enter, sizeof(Enter));
    std::memcpy(code + (Next - First), Leave, sizeof(Leave));
    for (const auto& p : drop_chance::Patches) {
        if (p.rva >= First) {
            std::memcpy(code + (p.rva - First), p.bytes, p.size);
        }
    }
    const auto noDrop = reinterpret_cast<int (*)(int picks, int noDrop, int players)>(page);

    int failed = 0;
    for (const int own : {20, 40, 65, 95}) {  // plain monster, Specter, nest, Council Member (SpawnPctBonus 0, 20, 45, 75)
        std::printf("own %d%%:", own);
        for (int players = 2; players <= 8; ++players) {
            const int picks = 1000, left = noDrop(picks, picks * (100 - own) / own, players);
            const double chance = 100.0 * picks / (picks + left);
            const int want = std::min(90, own + 20 * (players - 1));
            std::printf("  %d: %.1f", players, chance);
            if (std::fabs(chance - want) > 0.6) {
                std::printf(" (FAILED, 1.06b %d)", want);
                ++failed;
            }
        }
        std::printf("\n");
    }
    return failed;
}
