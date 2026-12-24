// byte_patch::Apply on a fake image: all sites or none, and a failed check writes nothing.
#include "byte_patch.h"

#include <algorithm>
#include <cstring>
#include <initializer_list>
#include <vector>

namespace {
int g_failed = 0;
void Check(bool ok, const char* what) {
    if (!ok) {
        std::printf("FAILED: %s\n", what);
        ++g_failed;
    }
}

constexpr uint8_t NoFunctions[0x200] = {};

struct Image {
    uintptr_t exeBase = reinterpret_cast<uintptr_t>(NoFunctions);
    mutable std::vector<uint8_t> code = {0x10, 0x11, 0x12, 0x13, 0x14, 0x15};
    bool CheckExpectedBytes(uint64_t rva, const void* expected, uint32_t size) const noexcept {
        return std::memcmp(code.data() + rva, expected, size) == 0;
    }
    bool PatchBytes(uint64_t rva, const void* expected, uint32_t size, const void* bytes, uint32_t) const noexcept {
        if (!CheckExpectedBytes(rva, expected, size)) {
            return false;
        }
        std::memcpy(code.data() + rva, bytes, size);
        return true;
    }
};
}  // namespace

// An image with one function at 0x400 in two parts, whose entry is `code`, and the loader's section at 0x500.
auto Replaced(std::initializer_list<uint8_t> code, uint64_t rva) -> bool {
    std::vector<uint8_t> image(0x600);
    const auto put = [&image](size_t at, uint32_t value) { std::memcpy(image.data() + at, &value, sizeof(value)); };
    put(0x3c, 0x40);
    put(0x46, 1);                            // sections
    put(0x54, 0xf0);                         // size of the optional header
    put(0x58 + 0x38, 0x600);                 // size of the image
    put(0x58 + 0x88, 0x300), put(0x58 + 0x8c, 24);
    put(0x300, 0x400), put(0x304, 0x440), put(0x308, 0x340);
    put(0x30c, 0x440), put(0x310, 0x480), put(0x314, 0x350);
    image[0x350] = 4 << 3 | 1, image[0x352] = 1;  // chained, one unwind code
    put(0x358, 0x400), put(0x35c, 0x440), put(0x360, 0x340);
    std::memcpy(image.data() + 0x148, ".maho", 6);
    put(0x150, 0x100), put(0x154, 0x500);
    std::copy(code.begin(), code.end(), image.begin() + 0x400);
    put(0x490, 0x006a25ff);                  // jmp [0x500], reached by e9
    return byte_patch::ReplacedByLoader(image.data(), rva);
}

int main() {
    Check(Replaced({0xff, 0x25, 0xfa, 0, 0, 0}, 0x420), "jmp [slot] into the loader's section: the body is dead");
    Check(Replaced({0xff, 0x25, 0xfa, 0, 0, 0}, 0x460), "the function's second part is dead too");
    Check(Replaced({0xe9, 0x8b, 0, 0, 0}, 0x420), "the same over one more jump");
    Check(!Replaced({0xff, 0x25, 0xfa, 0, 0, 0}, 0x4a0), "padding belongs to no function");
    Check(!Replaced({0xff, 0x25, 0, 0, 0, 0}, 0x420), "a hook with its address beside it runs the original");
    Check(!Replaced({0xe9, 0, 0, 0, 0x10}, 0x420), "so does a jump out of the image");
    Check(!Replaced({0x48, 0x89, 0x5c, 0x24, 0x10}, 0x420), "plain code");
    char report[200] = "";
    constexpr byte_patch::Patch good[] = {{0, "a", 2, {0x10, 0x11}, {0x20, 0x21}}, {4, "b", 1, {0x14}, {0x24}}};
    Image image;
    Check(byte_patch::Apply(image, good, report, sizeof(report)), "good patches apply");
    Check(image.code == std::vector<uint8_t> {0x20, 0x21, 0x12, 0x13, 0x24, 0x15}, "exactly the named bytes change");

    constexpr byte_patch::Patch bad[] = {{0, "a", 2, {0x10, 0x11}, {0x20, 0x21}}, {4, "b", 1, {0x99}, {0x24}}};
    Image other;
    Check(!byte_patch::Apply(other, bad, report, sizeof(report)), "a wrong site refuses");
    Check(other.code == Image {}.code, "a wrong site leaves every byte alone");
    Check(std::strstr(report, "nothing patched") != nullptr, "the report says so");
    return g_failed;
}
