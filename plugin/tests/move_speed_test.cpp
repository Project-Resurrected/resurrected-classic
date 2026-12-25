// movespeed: only the starting percentage changes. charge: runs the patched code of both sides against 1.06b's formula.
#include "charge.cpp"
#include "move_speed.cpp"

#include <windows.h>

#include <initializer_list>

namespace {

int g_failed = 0;
void Check(bool ok, const char* what) {
    if (!ok) {
        std::printf("FAILED: %s\n", what);
        ++g_failed;
    }
}

// The stretch as one function (stat, velocity) -> velocity in percent.
using Speed = int32_t (*)(int32_t stat, int32_t velocity);
auto Build(std::initializer_list<uint8_t> before, const byte_patch::Patch* first, std::initializer_list<uint8_t> between,
           const byte_patch::Patch* second, std::initializer_list<uint8_t> after) -> Speed {
    auto* code = static_cast<uint8_t*>(VirtualAlloc(nullptr, 0x1000, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE));
    uint8_t* at = code;
    const auto put = [&at](const uint8_t* bytes, size_t size) { std::memcpy(at, bytes, size), at += size; };
    put(before.begin(), before.size());
    put(first->bytes, first->size);
    put(between.begin(), between.size());
    if (second != nullptr) {
        put(second->bytes, second->size);
    }
    put(after.begin(), after.size());
    return reinterpret_cast<Speed>(code);
}

// 1.06b D2Game 0x6fd4aea6: each step rounds down.
auto Charge106b(int32_t stat, int32_t velocity) -> int32_t { return velocity * stat / 100 * 150 / 100; }

}  // namespace

int main() {
    for (const auto& p : move_speed::Patches) {
        Check(p.expected[7] == 100 && p.bytes[7] == 75 && std::memcmp(p.expected, p.bytes, 7) == 0, p.what);
    }

    // push rsi,rdi / mov eax,ecx / mov esi,edx | patch | cmp eax,edi / cmovg edi,eax | patch | mov eax,edi / imul eax,esi / pop / ret
    const Speed client = Build({0x56, 0x57, 0x8b, 0xc1, 0x8b, 0xf2}, &charge::Patches[0], {0x3b, 0xc7, 0x0f, 0x4f, 0xf8},
                               &charge::Patches[1], {0x8b, 0xc7, 0x0f, 0xaf, 0xc6, 0x5f, 0x5e, 0xc3});
    // push rsi,rbx / mov ebx,ecx / mov esi,edx | patch | mov eax,r8d / imul eax,esi / pop / ret
    const Speed server = Build({0x56, 0x53, 0x8b, 0xd9, 0x8b, 0xf2}, &charge::Patches[2], {}, nullptr,
                               {0x41, 0x8b, 0xc0, 0x0f, 0xaf, 0xc6, 0x5b, 0x5e, 0xc3});
    for (int32_t stat = -40; stat <= 300; ++stat) {
        const int32_t ours = client(stat, 11 << 8) / 100, want = Charge106b(stat < 25 ? 25 : stat, 11 << 8);
        Check(server(stat, 11 << 8) / 100 == ours, "client and server charge at the same speed");
        Check(ours - want >= 0 && ours - want <= 1, "the speed is 1.06b's, to 1/256");
    }
    Check(client(75, 11 << 8) / 100 == 3168, "without bonuses 12.375");
    return g_failed;
}
