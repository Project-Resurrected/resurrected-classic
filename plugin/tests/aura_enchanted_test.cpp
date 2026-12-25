// auraenchanted: 1.06b's auras and levels, and what the engine is asked for.
#include "aura_enchanted.cpp"

#include "fake_engine.h"

namespace {

int32_t g_level = 0, g_learned = 0, g_learnedLevel = 0, g_selected = 0, g_calls = 0;
auto Stat(d2r::Unit*, int32_t stat, int32_t) noexcept -> int32_t { return stat == 12 ? g_level : -1; }
void Learn(d2r::Unit*, int32_t skill, int32_t level, int32_t one) noexcept {
    g_learned = skill;
    g_learnedLevel = one == 1 ? level : -1;
    ++g_calls;
}
void Select(d2r::Unit*, int32_t left, int32_t skill, int32_t owner) noexcept { g_selected = left == 0 && owner == -1 ? skill : -1; }

}  // namespace

int main() {
    using namespace aura_enchanted;
    int failed = 0;
    const auto check = [&failed](bool ok, const char* what) {
        if (!ok) {
            std::printf("FAILED: %s\n", what);
            ++failed;
        }
    };
    const int32_t levels[] = {16, 32, 64, 32, 32, 16, 16};
    int count[7] = {};
    for (int i = 0; i < 7; ++i) {
        check(Level(Auras[i], 64) == levels[i], "the level at monster level 64");
    }
    check(Level(Auras[2], 0) == 1, "level 0 counts as 1");
    for (uint32_t name = 0; name < 0x10000; ++name) {
        ++count[&Pick(static_cast<uint16_t>(name)) - Auras];
    }
    for (const int n : count) {
        check(n > 9000 && n < 9700, "each aura is as likely as the others");
    }

    d2r::api.unitStat = Stat;
    const auto bind = [](sig_patch::Entry& entry, auto* function) {
        entry.address = reinterpret_cast<uint64_t>(function);
        entry.state = sigscan::State::Ok;
    };
    bind(g_learn, Learn);
    bind(g_select, Select);
    uint8_t data[0x40] = {}, unit[0x200] = {};
    const uint8_t* const dataAddress = data;
    std::memcpy(unit + d2r::rva::UnitData, &dataAddress, sizeof(dataAddress));
    unit[d2r::rva::UnitType] = 1;
    auto* const monster = reinterpret_cast<d2r::Unit*>(unit);

    data[TypeFlags] = 0x2;
    data[SuperUniqueRow] = 37;
    data[NameSeed] = 9;
    g_level = 65;
    GiveAura(monster);
    check(g_learned == 123 && g_learnedLevel == 16 && g_selected == 123, "Lord De Seis: Conviction, a quarter of his level");
    data[SuperUniqueRow] = 28;
    GiveAura(monster);
    check(g_learned == 108 && g_learnedLevel == 65 && g_selected == 108, "Bremm Sparkfist: always Blessed Aim, his level");
    data[TypeFlags] = 0x8;
    GiveAura(monster);
    check(g_learned == Pick(9).skill, "a unique: by its name");

    g_calls = 0;
    SetUp(monster, 30, 0);
    check(g_calls == 0, "a minion gets nothing");
    SetUp(monster, 30, 1);
    check(g_calls == 1, "a leader gets one");
    unit[d2r::rva::UnitType] = 0;
    GiveAura(monster);
    check(g_calls == 1, "only monsters get one");
    check(Site.bytes[Address - 2] == 0x48 && Site.bytes[Address - 1] == 0xb8, "the function's address follows mov rax");
    return failed;
}
