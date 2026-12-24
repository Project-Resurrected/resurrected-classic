// byte_patch::Apply on a fake image: all sites or none, and a failed check writes nothing.
#include "byte_patch.h"

#include <cstring>
#include <vector>

namespace {
int g_failed = 0;
void Check(bool ok, const char* what) {
    if (!ok) {
        std::printf("FAILED: %s\n", what);
        ++g_failed;
    }
}

struct Image {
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

int main() {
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
