// ai-zealot: Zakarumites and Zealots (AI ZakarumZealot, D2R think 0x5ba2f0) flee as in 1.06b D2Game 0x6fd2ae10.
//
// They run from a player whose quest flag 21 (Khalim's Will) is set for the difficulty. D2R lets only plain ones do so, and only
// in Act III; 1.06b has neither test. The rest is D2R's think with 1.06b's numbers: aip1-3 must be AIParam 1-3 and aip4
// AIParam 4 + 10 per difficulty. 1.09d is the same; the patch sites are Resurrected 09's.
#include "byte_patch.h"

namespace {

constexpr byte_patch::Patch ZealotFlees[] = {
    {0x5ba391, "champions and uniques stand", 6, {0x0f, 0x85, 0xe5, 0x00, 0x00, 0x00}, {0x90, 0x90, 0x90, 0x90, 0x90, 0x90}},
    {0x5ba40a, "only in Act III", 2, {0x75, 0x68}, {0x90, 0x90}},
};

}  // namespace

void InstallAiZealot(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    if (byte_patch::Apply(*context, ZealotFlees, report, size)) {
        std::snprintf(report, size, "on: Zealots flee as in 1.06b");
    }
}
