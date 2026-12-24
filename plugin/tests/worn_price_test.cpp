// Runs the patched price code itself: price * durability / maximum, the whole price when an item has no durability.
#include "worn_price.cpp"

#define NOMINMAX
#include <windows.h>

#include <cstring>

int main() {
    // int(int price, int durability, int maximum): push rbx / push r15 / mov r15d,ecx / mov eax,edx / mov ebx,r8d
    constexpr uint8_t Enter[] = {0x53, 0x41, 0x57, 0x44, 0x8b, 0xf9, 0x8b, 0xc2, 0x41, 0x8b, 0xd8};
    constexpr uint8_t Leave[] = {0x41, 0x8b, 0xc7, 0x41, 0x5f, 0x5b, 0xc3};  // mov eax,r15d / pop r15 / pop rbx / ret
    auto* page = static_cast<uint8_t*>(VirtualAlloc(nullptr, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
    if (page == nullptr) {
        std::printf("FAILED: no memory\n");
        return 1;
    }
    const auto& patch = worn_price::Patches[1];
    std::memcpy(page, Enter, sizeof(Enter));
    std::memcpy(page + sizeof(Enter), patch.bytes, patch.size);
    std::memcpy(page + sizeof(Enter) + patch.size, Leave, sizeof(Leave));
    const auto sell = reinterpret_cast<int (*)(int price, int durability, int maximum)>(page);

    int failed = 0;
    const struct { int price, durability, maximum, want; } cases[] = {
        {1000, 40, 40, 1000}, {1000, 10, 40, 250}, {1000, 0, 40, 0}, {1000, 0, 0, 1000}, {20000000, 200, 250, 16000000}};
    for (const auto& c : cases) {
        const int got = sell(c.price, c.durability, c.maximum);
        if (got != c.want) {
            std::printf("FAILED: %d at %d of %d sells for %d, not %d\n", c.price, c.durability, c.maximum, got, c.want);
            ++failed;
        }
    }
    return failed;
}
