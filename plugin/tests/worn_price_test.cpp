// Runs the patched price code itself: a worn item, a stack and the gems in an item.
#include "worn_price.cpp"

#define NOMINMAX
#include <windows.h>

#include <cstring>
#include <initializer_list>

namespace {

uint8_t* g_page = nullptr;
int g_failed = 0;

void Append(size_t& at, std::initializer_list<uint8_t> code) {
    std::memcpy(g_page + at, code.begin(), code.size());
    at += code.size();
}

// The patch at `index`, and the ones that continue it.
void Append(size_t& at, size_t index, size_t count) {
    for (size_t i = index; i < index + count; ++i) {
        std::memcpy(g_page + at, worn_price::Patches[i].bytes, worn_price::Patches[i].size);
        at += worn_price::Patches[i].size;
    }
}

void Expect(const char* what, int got, int want) {
    if (got != want) {
        std::printf("FAILED: %s: %d, not %d\n", what, got, want);
        ++g_failed;
    }
}

void Worn() {
    // int(int price, int durability, int maximum): push rbx / push r15 / mov r15d,ecx / mov eax,edx / mov ebx,r8d
    size_t at = 0;
    Append(at, {0x53, 0x41, 0x57, 0x44, 0x8b, 0xf9, 0x8b, 0xc2, 0x41, 0x8b, 0xd8});
    Append(at, 1, 1);
    Append(at, {0x41, 0x8b, 0xc7, 0x41, 0x5f, 0x5b, 0xc3});  // mov eax,r15d / pop r15 / pop rbx / ret
    const auto sell = reinterpret_cast<int (*)(int price, int durability, int maximum)>(g_page);
    Expect("whole", sell(1000, 40, 40), 1000);
    Expect("a quarter left", sell(1000, 10, 40), 250);
    Expect("broken", sell(1000, 0, 40), 0);
    Expect("no durability", sell(1000, 0, 0), 1000);
    Expect("no overflow", sell(20000000, 200, 250), 16000000);
}

void Stack() {
    // int(frame, int quantity): push rbp / push r12 / push r14 / mov rbp,rcx / mov r12d,edx
    size_t at = 0;
    Append(at, {0x55, 0x41, 0x54, 0x41, 0x56, 0x48, 0x8b, 0xe9, 0x44, 0x8b, 0xe2});
    size_t end = at + 0x37071b - worn_price::Patches[2].rva;  // where the jump leads
    Append(at, 2, 2);
    Append(end, {0x41, 0x8b, 0xc6, 0x41, 0x5e, 0x41, 0x5c, 0x5d, 0xc3});  // mov eax,r14d / pop r14 / pop r12 / pop rbp / ret
    const auto sell = reinterpret_cast<int (*)(uint8_t* frame, int quantity)>(g_page);
    alignas(8) uint8_t frame[0x80]{};
    uint8_t* rbp = frame + 0x60;
    const int npc[] = {0, 1024, 256};  // npc.txt row: id, sell mult, buy mult
    const int* row = npc;
    std::memcpy(rbp - 0x19, &row, sizeof(row));
    const struct { int price, quantity, want; } cases[] = {{98, 32, 784}, {6, 75, 112}, {60000, 200, 3000000}};
    for (const auto& c : cases) {
        std::memcpy(rbp - 0x41, &c.price, sizeof(int));
        Expect("stack", sell(rbp, c.quantity), c.want);
    }
}

void Gems() {
    // int(frame, gem, int sum): push rbp,rbx,rdi,r15 / mov rbp,rcx / mov rax,rdx / mov r15d,r8d / mov edi,r8d
    size_t at = 0;
    Append(at, {0x55, 0x53, 0x57, 0x41, 0x57, 0x48, 0x8b, 0xe9, 0x48, 0x8b, 0xc2, 0x45, 0x8b, 0xf8, 0x41, 0x8b, 0xf8});
    Append(at, 4, 2);
    // mov eax,r15d / cmp eax,ebx / jne bad / cmp eax,edi / je good / bad: or eax,-1 / good: pop r15,rdi,rbx,rbp / ret
    Append(at, {0x41, 0x8b, 0xc7, 0x3b, 0xc3, 0x75, 0x04, 0x3b, 0xc7, 0x74, 0x03, 0x83, 0xc8, 0xff,
                0x41, 0x5f, 0x5f, 0x5b, 0x5d, 0xc3});
    const auto add = reinterpret_cast<int (*)(uint8_t* frame, const uint8_t* gem, int sum)>(g_page);
    uint8_t frame[0x80]{}, gem[0x100]{};
    const int price = 100000;
    std::memcpy(gem + 0xe8, &price, sizeof(price));
    int sum = 0;
    for (int want : {10000, 20000, 30000}) {
        sum = add(frame + 0x60, gem, sum);
        Expect("perfect skulls", sum, want);
    }
}

}  // namespace

int main() {
    g_page = static_cast<uint8_t*>(VirtualAlloc(nullptr, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
    if (g_page == nullptr) {
        std::printf("FAILED: no memory\n");
        return 1;
    }
    Worn();
    Stack();
    Gems();
    return g_failed;
}
