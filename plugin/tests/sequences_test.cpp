// The 1.06b sequence lists: how long each plays, on which frame it hits, and which entries of D2R's table point to it.
#include "sequences.cpp"

#include <map>
#include <vector>

namespace {
int g_failed = 0;
void Check(bool ok, const char* what) {
    if (!ok) {
        std::printf("FAILED: %s\n", what);
        ++g_failed;
    }
}

template <size_t N>
auto Places(const std::array<sequences::FrameBytes, N>& list, uint8_t event) -> std::vector<size_t> {
    std::vector<size_t> places;
    for (size_t i = 0; i < N; ++i) {
        if (list[i].event == event) {
            places.push_back(i);
        }
    }
    return places;
}
}  // namespace

int main() {
    using namespace sequences;
    using Hits = std::vector<size_t>;
    Check(JabOneHand.size() == 12 && Places(JabOneHand, 1) == Hits {3, 9}, "Jab, javelin: 12 frames, 2 hits");
    Check(JabTwoHand.size() == 14 && Places(JabTwoHand, 1) == Hits {3, 10}, "Jab, spear: 14 frames, 2 hits");
    Check(Places(JabOneHand, 3) == Hits {1, 7} && Places(JabTwoHand, 3) == Hits {1, 8}, "Jab: a swing sound before each hit");
    Check(ImpaleOneHand.size() == 22 && Places(ImpaleOneHand, 1) == Hits {10}, "Impale, javelin: 22 frames, 1 hit");
    Check(ImpaleTwoHand.size() == 25 && Places(ImpaleTwoHand, 1) == Hits {12}, "Impale, spear: 25 frames, 1 hit");
    Check(Lightning.size() == 23 && Places(Lightning, 1) == Hits {9}, "Lightning: 23 frames, 1 bolt");

    constexpr uint64_t Base = 0x7ff600000000, DoubleSwingFrames = 0x23842f0, HandTest = 0x567905;
    std::map<uint64_t, Entry> entries;
    std::map<int, int> doubleSwing;  // place -> event after the patch
    for (const byte_patch::Patch& patch : BuildPatches(Base)) {
        Check(patch.size != 0, "no empty patch");
        if (patch.rva == HandTest) {
            // cmp eax,9 / jmp +0x0b reaches the jump at byte 16, which is now jl
            Check(patch.bytes[2] == 9 && patch.bytes[3] == 0xeb && 5 + patch.bytes[4] == 16 && patch.bytes[17] == 0x8c, "hand test");
        } else if (patch.rva >= DoubleSwingFrames && patch.rva < DoubleSwingFrames + 17 * sizeof(FrameBytes)) {
            Check((patch.rva - DoubleSwingFrames) % sizeof(FrameBytes) == 0, "whole frames");
            for (uint32_t at = 0; at < patch.size; at += sizeof(FrameBytes)) {
                Check(std::memcmp(patch.expected + at, patch.bytes + at, 5) == 0, "only the event changes");
                doubleSwing[static_cast<int>((patch.rva + at - DoubleSwingFrames) / sizeof(FrameBytes))] = patch.bytes[at + 5];
            }
        } else {
            Entry before {}, after {};
            std::memcpy(&before, patch.expected, sizeof(before));
            std::memcpy(&after, patch.bytes, sizeof(after));
            Check(patch.size == sizeof(Entry) && before.frames > Base && before.count == before.length, "D2R's entry");
            Check(after.count == after.length && after.step == 0x100, "one place each game frame");
            Check(entries.emplace(patch.rva, after).second, "each entry once");
        }
    }
    Check(doubleSwing == std::map<int, int> {{4, 0}, {5, 1}, {9, 0}, {13, 1}}, "Double Swing, Frenzy: hits at 5 and 13");
    Check(entries.size() == 23, "2 Jab, 2 Impale, 14 Lightning, 5 Leap Attack");
    const auto points = [&entries](uint64_t entry, const void* frames, size_t count) {
        return entries[entry].frames == reinterpret_cast<uint64_t>(frames) && entries[entry].count == count;
    };
    Check(points(0x2383168, JabOneHand.data(), 12) && points(0x2383180, JabTwoHand.data(), 14), "Jab's entries");
    Check(points(0x2383e28, ImpaleOneHand.data(), 22) && points(0x2383e40, ImpaleTwoHand.data(), 25), "Impale's entries");
    Check(points(0x2384530, Lightning.data(), 23) && points(0x2384668, Lightning.data(), 23), "Lightning's first and last entry");
    Check(entries[0x2384b20].frames == Base + LeapAttackFrames && entries[0x2384b20].count == 22, "Leap Attack uses D2R's short list");
    return g_failed;
}
