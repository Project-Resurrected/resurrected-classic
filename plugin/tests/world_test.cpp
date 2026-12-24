// cowlock: who may open the cow level. portals, atma, respec, speedwords: where the jumps land and what else stays.
#include "atma.cpp"
#include "cow_lock.cpp"
#include "portals.cpp"
#include "respec.cpp"
#include "speed_words.cpp"

#include "fake_engine.h"

#include <cstring>

namespace {

uint8_t g_player[0x100], g_game[0x200];
int g_records[3], g_locked = -1, g_opened = 0, g_refused = 0;

auto PlayerData(void*) -> uint8_t* { return g_player; }
auto QuestFlag(int* record, int32_t quest, int32_t bit) -> int32_t { return quest == 4 && bit == 10 && record == &g_records[g_locked]; }
void Message(void*, int32_t, void*) { ++g_refused; }
auto GameOpen(d2r::Game*, d2r::Unit*) noexcept -> int32_t { return ++g_opened; }

auto Opens(uint8_t difficulty) -> bool {
    g_game[d2r::rva::GameDifficulty] = difficulty;
    return cow_lock::Open(reinterpret_cast<d2r::Game*>(g_game), reinterpret_cast<d2r::Unit*>(g_player)) != 0;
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

    fake_engine::Set(d2r::rva::UnitPlayerData, PlayerData);
    fake_engine::Set(d2r::rva::QuestFlag, QuestFlag);
    fake_engine::Set(d2r::rva::ClientMessage, Message);
    cow_lock::g_open = GameOpen;
    for (int i = 0; i < 3; ++i) {
        int* record = &g_records[i];
        std::memcpy(g_player + d2r::rva::PlayerQuests + i * 8, &record, sizeof(record));
    }
    g_locked = 1;  // the Cow King died in Nightmare
    check(Opens(0) && Opens(2) && g_opened == 2 && g_refused == 0, "the other difficulties stay open");
    check(!Opens(1) && g_opened == 2 && g_refused == 1, "Nightmare is closed and says so");

    const auto& party = portals::Patches[0];
    check(party.rva + 5 + party.bytes[4] == 0x58f7c0 && party.bytes[4] == party.expected[4], "the party jump keeps its target");
    const auto& quest = portals::Patches[1];
    check(quest.rva + 2 + quest.bytes[1] == 0x58f8b9, "the quest jump goes to the quest test");

    const auto& entry = respec::Patches[0];
    int32_t was = 0, now = 0;
    std::memcpy(&was, entry.expected + 4, 4);
    std::memcpy(&now, entry.bytes + 4, 4);
    check(was == now && entry.rva + 8 + now == 0x114d52, "the respec jump keeps its target");

    const auto& shown = speed_words::Patches[0];
    check(shown.expected[2] == 0x32 && shown.bytes[2] == 0x30 && std::memcmp(shown.expected + 3, shown.bytes + 3, 3) == 0,
          "an item lists stats by their priority, and nothing else changes");

    check(atma::Patches[0].expected[0] == 0xb0 && atma::Patches[0].bytes[6] == 0, "only Atma's heal flag is cleared");
    return failed;
}
