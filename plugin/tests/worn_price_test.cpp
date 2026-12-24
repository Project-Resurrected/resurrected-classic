// Runs the patched price code itself. The patches lie at their own addresses in a copy of that stretch of the image, so
// their jumps and calls work; the places they lead to are stand-ins.
#include "worn_price.cpp"

#define NOMINMAX
#include <windows.h>

#include <cstring>
#include <initializer_list>

namespace {

constexpr uint64_t First = 0x340000, Size = 0x50000;
uint8_t* g_image = nullptr;
int g_failed = 0;

void Put(uint64_t rva, std::initializer_list<uint8_t> code) {
    std::memcpy(g_image + rva - First, code.begin(), code.size());
}

void Expect(const char* what, int got, int want) {
    if (got != want) {
        std::printf("FAILED: %s: %d, not %d\n", what, got, want);
        ++g_failed;
    }
}

// The registers the code reads and writes, and its stack frame.
struct State {
    int64_t rax, rbx, rdi, r9, r10, r12, r14, r15, rsi, rcx;
    alignas(8) uint8_t frame[0x100];
    int& At(int offset) { return *reinterpret_cast<int*>(frame + 0x60 + offset); }  // [rbp + offset]
};

// Loads the registers from the State, jumps to `from` and stores them again when the code reaches `to`.
void Run(State& state, uint64_t from, uint64_t to) {
    uint8_t saved[96];
    std::memcpy(saved, g_image + to - First, sizeof(saved));
    // push rbp,rbx,rdi,rsi,r12,r13,r14,r15 / sub rsp,40 / mov r13,rcx / lea rbp,[r13+0x50+0x60] / the State / jmp rdx
    Put(First, {0x55, 0x53, 0x57, 0x56, 0x41, 0x54, 0x41, 0x55, 0x41, 0x56, 0x41, 0x57, 0x48, 0x83, 0xec, 0x28, 0x4c, 0x8b, 0xe9,
                0x49, 0x8d, 0xad, 0xb0, 0x00, 0x00, 0x00, 0x49, 0x8b, 0x45, 0x00, 0x49, 0x8b, 0x5d, 0x08, 0x49, 0x8b, 0x7d, 0x10,
                0x4d, 0x8b, 0x4d, 0x18, 0x4d, 0x8b, 0x55, 0x20, 0x4d, 0x8b, 0x65, 0x28, 0x4d, 0x8b, 0x75, 0x30, 0x4d, 0x8b, 0x7d, 0x38,
                0x49, 0x8b, 0x75, 0x40, 0xff, 0xe2});
    Put(to, {0x49, 0x89, 0x45, 0x00, 0x49, 0x89, 0x5d, 0x08, 0x49, 0x89, 0x7d, 0x10, 0x4d, 0x89, 0x65, 0x28, 0x4d, 0x89, 0x75, 0x30,
             0x4d, 0x89, 0x7d, 0x38, 0x49, 0x89, 0x75, 0x40, 0x49, 0x89, 0x4d, 0x48, 0x48, 0x83, 0xc4, 0x28, 0x41, 0x5f, 0x41, 0x5e, 0x41, 0x5d, 0x41, 0x5c,
             0x5e, 0x5f, 0x5b, 0x5d, 0xc3});
    reinterpret_cast<void (*)(State*, void*)>(g_image)(&state, g_image + from - First);
    std::memcpy(g_image + to - First, saved, sizeof(saved));
}

void Worn() {
    const struct { int price, durability, maximum, want; } cases[] = {
        {1000, 40, 40, 1000}, {1000, 10, 40, 250}, {1000, 0, 40, 0}, {1000, 0, 0, 1000}, {20000000, 200, 250, 16000000}};
    for (const auto& c : cases) {
        State s{};
        s.r15 = c.price, s.rax = c.durability, s.rbx = c.maximum;
        Run(s, 0x37049a, 0x3704a7);
        Expect("worn", static_cast<int>(s.r15), c.want);
    }
}

void Stack() {
    const int npc[] = {0, 1024, 256};  // npc.txt row: id, sell mult, buy mult
    const int* row = npc;
    const struct { int price, quantity, want; } cases[] = {{98, 32, 784}, {6, 75, 112}, {60000, 200, 3000000}};
    for (const auto& c : cases) {
        State s{};
        s.At(-0x41) = c.price, s.r12 = c.quantity;
        std::memcpy(&s.At(-0x19), &row, sizeof(row));
        Run(s, 0x3706c8, 0x37071b);
        Expect("stack", static_cast<int>(s.r14), c.want);
    }
}

// An item is a pointer to its inventory, that a pointer to the first gem. Which way does the code go on?
void HasGems() {
    Put(0x34a360, {0x48, 0x8b, 0x01, 0xc3});                                       // mov rax,[rcx] / ret
    Put(0x388c10, {0x33, 0xc0, 0x48, 0x85, 0xc9, 0x74, 0x03, 0x48, 0x8b, 0x01, 0xc3});  // 0 for no inventory
    const void* gem[] = {nullptr};
    const void* full[] = {gem};
    const void* empty[] = {nullptr};
    const struct { const void* inventory; int quality, magic; uint64_t to; } cases[] = {
        {full, 2, 0, 0x36fd23}, {full, 3, 0, 0x36fd23}, {full, 7, 1, 0x36fd23},  // straight to the gems
        {full, 1, 0, 0x36f854}, {empty, 2, 0, 0x36f854}, {nullptr, 2, 0, 0x36f854},
        {full, 1, 1, 0x36f87c}, {empty, 4, 1, 0x36f87c}, {nullptr, 7, 1, 0x36f87c}};
    for (const auto& c : cases) {
        for (uint64_t end : {0x36fd23, 0x36f854, 0x36f87c}) {  // mov esi,end / jmp to the common end
            const int32_t jump = static_cast<int32_t>(0x36fe40 - (end + 10));
            uint8_t code[10] = {0xbe, 0, 0, 0, 0, 0xe9};
            std::memcpy(code + 1, &end, 4);
            std::memcpy(code + 6, &jump, 4);
            std::memcpy(g_image + end - First, code, sizeof(code));
        }
        const void* item[] = {c.inventory};
        State s{};
        s.rdi = reinterpret_cast<int64_t>(item), s.At(-0x2d) = c.quality, s.At(-0x39) = c.magic, s.At(-0x25) = 1;
        Run(s, 0x36f84d, 0x36fe40);
        Expect("has gems", static_cast<int>(s.rsi), static_cast<int>(c.to));
        if (c.to == 0x36f854) {
            Expect("divisor", static_cast<int>(s.rax), 1);
        }
    }
}

void Gems() {
    uint8_t row[0x100]{};
    const int skull = 100000;
    std::memcpy(row + 0xe8, &skull, sizeof(skull));
    State s{};
    s.r12 = 1000, s.At(-0x41) = 1001, s.At(-0x45) = 1002;
    for (int gem = 0; gem < 3; ++gem) {
        s.rax = reinterpret_cast<int64_t>(row);
        Run(s, 0x36fda4, 0x36fdbc);
    }
    const int64_t item = 0x1122334455667788;
    std::memcpy(s.frame + 0x60 + 0x5f, &item, sizeof(item));
    Run(s, 0x36fdc1, 0x36fdda);
    Expect("gems, buy", static_cast<int>(s.r12), 32000);
    Expect("gems, sell", static_cast<int>(s.r15), 32002);
    Expect("gems, repair", s.At(-0x45), 32004);
    Expect("item", s.rdi == item, 1);

    State none{};  // no gem: `je` at 0x36fd5c, taken
    none.r12 = 1000, none.At(-0x41) = 1001, none.At(-0x45) = 1002, none.rdi = item;
    Run(none, 0x36fd5c + 2 + g_image[0x36fd5d - First], 0x36fdda);
    Expect("no gems, buy", static_cast<int>(none.r12), 1000);
    Expect("no gems, sell", static_cast<int>(none.r15), 1001);
    Expect("no gems, repair", none.At(-0x45), 1002);
    Expect("item kept", none.rdi == item, 1);
}

void LowQuality() {
    State s{};
    s.r12 = 1000, s.r9 = 1003, s.r10 = 3;
    Run(s, 0x37022f, 0x36fcc7);
    Expect("divisor of a stack", static_cast<int>(s.rcx), 1);
    Expect("low quality, buy", 1000 + static_cast<int>(s.rsi), 250);
    Expect("low quality, sell", 1003 + static_cast<int>(s.r14), 250);
    Expect("low quality, repair", 3 + static_cast<int>(s.r15), 0);
}

}  // namespace

int main() {
    g_image = static_cast<uint8_t*>(VirtualAlloc(nullptr, Size, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
    if (g_image == nullptr) {
        std::printf("FAILED: no memory\n");
        return 1;
    }
    for (const auto& patch : worn_price::Patches) {
        std::memcpy(g_image + patch.rva - First, patch.bytes, patch.size);
    }
    Worn();
    Stack();
    Gems();
    LowQuality();
    HasGems();  // last: it writes over the places the code leads to
    return g_failed;
}
