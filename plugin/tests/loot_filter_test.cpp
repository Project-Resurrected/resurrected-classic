// The shipped default filter (colours, hides nothing) and the hiding example on small made-up tables: only the Classic bank counts.
#include "filter_schema.h"

#include <cstdio>
#include <fstream>

using namespace LootFilter;
namespace fs = std::filesystem;

namespace {
int g_failed = 0;
void Check(bool ok, const char* what) {
    if (!ok) {
        std::printf("FAILED: %s\n", what);
        ++g_failed;
    }
}

void Write(const fs::path& path, std::string_view text) {
    fs::create_directories(path.parent_path());
    std::ofstream(path, std::ios::binary) << text;
}

auto Decide(const Schema::FilterRuleTable* rules, const char* code) {
    Schema::ItemFacts item{};
    item.code = Tables::PackCode(code);
    Schema::EvaluatedDecision decision{};
    (void)Schema::ResolveDecision(rules, item, decision);
    return decision;
}
}  // namespace

int main() {
    const fs::path mod = fs::temp_directory_path() / L"classic_loot_filter_test" / L"ResurrectedClassic";
    std::error_code ec;
    fs::remove_all(mod, ec);
    const fs::path other = mod / L"ResurrectedClassic.mpq" / L"data" / L"global" / L"excel";  // the bank Classic does not use
    const fs::path base = other / L"base";
    Write(base / L"itemtypes.txt", "ItemType\tCode\tEquiv1\tEquiv2\nGem\tgem\t\t\nRuby\tgemr\tgem\t\nAntidote Potion\tapot\t\t\n"
                                   "Thawing Potion\twpot\t\t\nRing\tring\t\t\nHelm\thelm\t\t\nAxe\taxe\t\t\n");
    Write(base / L"misc.txt", "name\tversion\tcode\ttype\nRuby\t0\tgsr\tgemr\nLate Gem\t100\tlat\tgemr\nAntidote\t0\typs\tapot\n"
                              "Thawing\t0\twms\twpot\nRing\t0\trin\tring\n");
    constexpr const char* Header = "name\tversion\tcode\tnormcode\tubercode\tultracode\ttype\n";
    Write(base / L"weapons.txt", std::string(Header) + "Axe\t0\taxe\taxe\t9ax\t7ax\taxe\nCleaver\t0\t9ax\taxe\t9ax\t7ax\taxe\n"
                                                       "Late Axe\t100\t7ax\taxe\t9ax\t7ax\taxe\n");
    Write(base / L"armor.txt", std::string(Header) + "Cap\t0\tcap\tcap\txap\tuap\thelm\nWar Hat\t0\txap\tcap\txap\tuap\thelm\n"
                                                     "Shako\t100\tuap\tcap\txap\tuap\thelm\n");
    for (const wchar_t* table : {L"itemtypes.txt", L"misc.txt", L"weapons.txt", L"armor.txt"}) {
        Write(other / table, "not a table");
    }

    std::string error;
    const auto load = [&](const fs::path& file) { return Schema::LoadFilterRuleTable(file, 1, nullptr, mod, &error); };
    const auto rules = load(CLASSIC_DEFAULT_FILTER);
    if (!rules) {
        std::printf("FAILED: the default filter does not load: %s\n", error.c_str());
        return 1;
    }
    Check(rules->hiddenRules == 0, "the default filter hides nothing");
    const auto hide = load(CLASSIC_HIDE_EXAMPLE);
    Check(hide != nullptr, "the hiding example loads");
    for (const char* potion : {"yps", "wms"}) {
        Check(!Decide(rules.get(), potion).matched, "the default filter leaves the potion alone");
        Check(hide && Decide(hide.get(), potion).matched && !Decide(hide.get(), potion).show, "the example hides the potion");
    }
    Check(hide && !Decide(hide.get(), "gsr").matched, "the example hides nothing else");
    const auto gem = Decide(rules.get(), "gsr");
    Check(gem.show && gem.hasTextColor && gem.textColor[2] == 1.0F, "the default filter colours the gem");
    Check(!Decide(rules.get(), "rin").matched, "other items keep the game's label");
    Check(!Decide(rules.get(), "lat").matched, "a row of another version does not count");

    // Classic has no elite items: a rule for them must match nothing, not everything.
    const fs::path elite = mod / L"elite.json";
    Write(elite, R"({"version": 3, "rules": [{"hide": {"conditions": {"tier": "elite"}}}]})");
    const auto none = load(elite);
    Check(none != nullptr, "an elite rule loads");
    for (const char* code : {"axe", "9ax", "xap", "uap", "gsr"}) {
        Check(none && !Decide(none.get(), code).matched, "an elite rule matches no Classic item");
    }

    fs::remove_all(base, ec);
    Check(!load(CLASSIC_DEFAULT_FILTER), "without the Classic bank the filter refuses instead of reading the other one");
    fs::remove_all(mod.parent_path(), ec);
    return g_failed;
}
