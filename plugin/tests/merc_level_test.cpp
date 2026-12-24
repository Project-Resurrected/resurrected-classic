// merclevel: the patched hire level run as machine code, and what a player's level gives the mercenary.
#include "merc_level.cpp"

#include "fake_engine.h"

namespace {

struct Unit {
    int32_t stat[16];
};
Unit g_player, g_merc;
bool g_hasMerc = true;
int g_gained = 1, g_sent = 0, g_said = 0, g_levelWhenSaid = 0;

auto Stat(Unit* unit, int32_t stat, int32_t) -> int32_t { return unit->stat[stat]; }
void SetStat(Unit* unit, int32_t stat, int32_t value, int32_t) { unit->stat[stat] = value; }
auto MaxLife(Unit* unit) -> int32_t { return unit->stat[d2r::rva::StatMaxLife]; }
auto Pet(void*, Unit*, int32_t type, int32_t) -> Unit* { return g_hasMerc && type == 7 ? &g_merc : nullptr; }
void Send(void*, Unit*) { ++g_sent; }
void Say(void*, Unit* speaker, Unit* player, uint16_t string, int32_t toPlayer) {
    g_said += speaker == &g_merc && player == &g_player && string == 3452 && toPlayer == 1;
    g_levelWhenSaid = speaker->stat[12];
}
void GameLevelUp(d2r::Game*, d2r::Unit*) noexcept { g_player.stat[12] += g_gained; }

// Player and mercenary at these levels, the mercenary at 50 of 100 life; then the player's level goes up by `gained`.
void Run(int32_t player, int32_t merc, int gained, int32_t life = 50 * 256) {
    g_player = {};
    g_merc = {};
    g_player.stat[12] = player;
    g_merc.stat[12] = merc;
    g_merc.stat[6] = life;
    g_merc.stat[7] = 100 * 256;
    g_gained = gained;
    g_sent = g_said = 0;
    merc_level::LevelUp(nullptr, reinterpret_cast<d2r::Unit*>(&g_player));
}

auto MercIs(int32_t level, int32_t life, int32_t maxLife) -> bool {
    return g_merc.stat[12] == level && g_merc.stat[6] == life * 256 && g_merc.stat[7] == maxLife * 256;
}

}  // namespace

int main() {
    int failed = 0;
    const auto check = [&failed](bool ok, const char* what) {
        if (!ok) {
            std::printf("FAILED: %s\n", what);
            ++failed;
        }
    };

    fake_engine::Set(d2r::rva::UnitBaseStat, Stat);
    fake_engine::Set(d2r::rva::SetUnitStat, SetStat);
    fake_engine::Set(d2r::rva::UnitMaxLife, MaxLife);
    fake_engine::Set(merc_level::SayRva, Say);
    fake_engine::Set(merc_level::PetRva, Pet);
    fake_engine::Set(merc_level::SendMercRva, Send);
    merc_level::g_levelUp = GameLevelUp;

    Run(10, 8, 1);
    check(MercIs(9, 110, 110) && g_sent == 1, "one level, 10 life and a full heal");
    check(g_said == 1 && g_levelWhenSaid == 8, "it says so once, before the level goes up");
    Run(10, 5, 3);
    check(MercIs(6, 110, 110), "one level even when the player gains three");
    Run(9, 10, 1);
    check(MercIs(10, 50, 100) && g_sent == 0 && g_said == 0, "nothing at the player's level");
    Run(10, 8, 0);
    check(MercIs(8, 50, 100), "nothing without a new level");
    Run(10, 8, 1, 0);
    check(MercIs(8, 0, 100), "a dead mercenary stays dead");
    g_hasMerc = false;
    Run(10, 8, 1);
    check(g_player.stat[12] == 11 && g_sent == 0, "no mercenary");

    // rcx = the hireling row, edx = the draw; returns the level the way 0x3c195e leaves it in r9d
    const auto& patch = merc_level::Patches[0];
    uint8_t* code = fake_engine::Image() + 0x1000;
    const uint8_t head[] = {0x53, 0x48, 0x89, 0xcb};  // push rbx / mov rbx,rcx
    // the game's next two instructions, mov r8d,10 / cmovl r9d,eax, then mov eax,r9d / pop rbx / ret
    const uint8_t tail[] = {0x41, 0xb8, 0x0a, 0x00, 0x00, 0x00, 0x44, 0x0f, 0x4c, 0xc8, 0x44, 0x89, 0xc8, 0x5b, 0xc3};
    std::memcpy(code, head, sizeof(head));
    std::memcpy(code + sizeof(head), patch.bytes, patch.size);
    std::memcpy(code + sizeof(head) + patch.size, tail, sizeof(tail));
    int32_t row[8] = {};
    const auto level = reinterpret_cast<int32_t (*)(const int32_t*, int32_t)>(code);
    row[7] = 3;  // Level, +1ch
    check(level(row, 0) == 3 && level(row, 7) == 10, "Act 1 Normal: 3 to 10");
    row[7] = 15 + 40;
    check(level(row, 11) == 66, "Act 3 Hell: up to 66");
    return failed;
}
