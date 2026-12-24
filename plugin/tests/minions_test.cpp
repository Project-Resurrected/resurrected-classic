// minions: where a leader and a minion go in the handler of modifier 4.
#include "minions.cpp"

#include <cstring>

int main() {
    using namespace minions;
    int failed = 0;
    const auto check = [&failed](bool ok, const char* what) {
        if (!ok) {
            std::printf("FAILED: %s\n", what);
            ++failed;
        }
    };
    const byte_patch::Patch& leader = Patches[0];
    int32_t out = 0;
    std::memcpy(&out, leader.bytes + 5, 4);
    check(leader.bytes[0] == 0x45 && leader.bytes[1] == 0x85 && leader.bytes[2] == 0xc0, "asks for the third argument");
    check(leader.bytes[4] == 0x84 && leader.rva + 9 + out == 0x4954ed, "0, a minion: the end of the handler");
    check(leader.bytes[9] == 0xeb && leader.rva + leader.size + leader.bytes[10] == 0x4953bc, "1, a leader: the bonus");
    return failed;
}
