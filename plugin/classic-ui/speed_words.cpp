// speedwords: an item names its speed bonuses in words, "Fast Cast Rate", and shows no number, as in 1.06b.
//
// The words are lines of stats of their own (merge/ports/speed_words.py). D2R's stats with the real bonus keep their
// text, because the advanced stats page shows it, but have no priority. When D2R loads the stat table (0x31e310) it lists
// the stats an item can show, and both its own item text (0x2da760) and the loader's walk that list. It takes each stat
// with a text function (+0x32); here it takes each stat with a priority (+0x30, all below 256) instead. Plugins load
// before the tables.
#include "byte_patch.h"

namespace speed_words {

constexpr byte_patch::Patch Patches[] = {
    // cmp byte [rax+0x32],0 -> [rax+0x30] / je past the entry
    {0x31f0fd, "stats an item shows", 6, {0x80, 0x78, 0x32, 0x00, 0x74, 0x19}, {0x80, 0x78, 0x30, 0x00, 0x74, 0x19}},
};

}  // namespace speed_words

void InstallSpeedWords(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    if (byte_patch::Apply(*context, speed_words::Patches, report, size)) {
        std::snprintf(report, size, "on: speed bonuses on items in words");
    }
}
