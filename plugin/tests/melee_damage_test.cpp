// meleedamage: 1.06b's product, with stand-ins for the game's functions. The weapon always rolls 10.
#include "melee_damage.cpp"

#include <map>

namespace {
std::map<int32_t, int32_t> g_stats;
int32_t g_mastery = 0, g_masteryCritical = 0;
bool g_undead = false, g_blunt = false;
uint32_t g_seed[2] = {1, 0};
int32_t g_unit[64] = {}, g_target[64] = {1}, g_weapon[64] = {4};
bool g_armed = true;

auto UnitOf(int32_t* memory) -> d2r::Unit* { return reinterpret_cast<d2r::Unit*>(memory); }
auto Stat(d2r::Unit*, int32_t stat, int32_t) noexcept -> int32_t { return g_stats[stat]; }
auto StatNoParam(d2r::Unit*, int32_t stat) noexcept -> int32_t { return g_stats[stat]; }
auto Seed(d2r::Unit*) noexcept -> uint32_t* { return g_seed; }
auto Weapon(d2r::Unit*) noexcept -> d2r::Unit* { return g_armed ? UnitOf(g_weapon) : nullptr; }
auto Undead(d2r::Unit*) noexcept -> int32_t { return g_undead; }
auto IsType(d2r::Unit*, int32_t type) noexcept -> int32_t { return type == 57 && g_blunt; }
auto Mastery(d2r::Unit*, d2r::Unit*, void*, int32_t kind) noexcept -> int32_t { return kind == 1 ? g_mastery : g_masteryCritical; }
// D2R 0x44d710: strength counts without a weapon too, the mastery adds up
auto WeaponRoll(d2r::Unit*, int32_t, d2r::Unit*, int32_t, int32_t, int32_t percent, int32_t flat, uint8_t share) noexcept -> int32_t {
    percent += g_stats[25] + g_stats[0] + (g_armed ? g_mastery : 0);
    return (2560 * (100 + std::max(percent, -90)) / 100 + flat) * share / 128;
}

template <class Fn>
void Found(sigscan::Entry& entry, Fn* function) {
    entry.address = reinterpret_cast<decltype(entry.address)>(function);
    entry.state = sigscan::State::Ok;
}

// The hit in hundredths of the weapon's roll. `percent` is what D2R's 0x44c030 hands over.
auto Hit(int32_t percent, bool* critical = nullptr, uint8_t share = 128) -> int32_t {
    alignas(8) uint8_t damage[0x200] = {};
    std::memcpy(damage + 0x1c, &percent, sizeof(percent));
    melee_damage::Physical(UnitOf(g_unit), UnitOf(g_target), damage, 0, share);
    if (critical != nullptr) {
        *critical = (d2r::At<uint16_t>(damage, 4) & 0x2000) != 0;
    }
    return (d2r::At<int32_t>(damage, 0x18) * 100 + 1280) / 2560;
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
    d2r::api.unitStat = Stat;
    d2r::api.unitStatNoParam = StatNoParam;
    d2r::api.unitSeed = Seed;
    Found(d2r::sig::ClientUnitWeapon, Weapon);
    Found(d2r::sig::MasteryBonus, Mastery);
    Found(d2r::sig::ItemIsType, IsType);
    Found(melee_damage::g_isUndead, Undead);
    Found(melee_damage::g_weaponRoll, WeaponRoll);

    bool critical = false;
    check(Hit(0, &critical) == 100 && !critical, "a plain hit");
    g_stats[0] = 100;
    g_mastery = 73;
    check(Hit(100) == 519, "strength 100, skill 100%, mastery 73%: 5.19 (D2R 3.73)");
    g_stats[0] = 150;
    g_mastery = 123;
    check(Hit(150) == 892, "150, 150%, 123%: 8.92 (D2R 5.23)");
    check(Hit(150, nullptr, 64) == 446, "half the weapon's damage");

    g_stats = {{0, 100}};
    g_mastery = 0;
    g_undead = g_blunt = true;
    check(Hit(50) == 300, "a mace on undead: 2 x 1.5 (D2R 2.5)");
    g_stats[122] = 100;
    check(Hit(150) == 600, "and 100% damage to undead: 2 x 1.5 x 2");
    g_blunt = false;
    check(Hit(100) == 400, "a sword with it: 2 x 2");
    g_undead = false;
    check(Hit(0) == 200, "neither on others");

    g_stats[141] = 100;
    check(Hit(0, &critical) == 400 && critical, "deadly strike");
    g_stats[337] = 100;
    check(Hit(0) == 800, "with Critical Strike");
    g_masteryCritical = 100;
    check(Hit(0) == 1600, "with the mastery's critical hit");

    g_unit[0] = 1;
    check(Hit(0) == 400, "a monster doubles once");
    g_undead = true;
    check(Hit(100) == 600, "and keeps D2R's sum");

    g_unit[0] = 0;
    g_undead = g_armed = false;
    g_mastery = 73;
    g_stats = {{0, 100}};
    check(Hit(50) == 150, "bare hands: no strength bonus, no mastery");
    return failed;
}
