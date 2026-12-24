// The monster AI parts: each whole think runs against recorders and scripted rolls, and the moves it made are compared.
#include "ai_mephisto.cpp"
#include "ai_oblivion_knight.cpp"

#include <cstring>
#include <string>
#include <vector>

namespace {

int g_failed = 0;
std::string g_log;
std::vector<int32_t> g_rolls;
int32_t g_life = 100;
bool g_blocked = false;  // the next walking move cannot start

void Log(const char* what, int32_t a) { g_log += std::string(g_log.empty() ? "" : " ") + what + std::to_string(a); }
int32_t Walk(const char* what, int32_t a) {
    Log(what, a);
    const bool blocked = g_blocked;
    g_blocked = false;
    return blocked ? 0 : 1;
}

void Record() {
    move.roll = [](Unit*, uint32_t) noexcept {
        if (g_rolls.empty()) {
            Log("UNEXPECTED-ROLL", 0);
            return 0;
        }
        const int32_t roll = g_rolls.front();
        g_rolls.erase(g_rolls.begin());
        return roll;
    };
    move.lifePercent = [](Unit*) noexcept { return g_life; };
    move.idle = [](Game*, Unit*, int32_t frames) noexcept { Log("idle", frames); };
    move.attack = [](Game*, Unit*, int32_t mode, Unit*) noexcept { Log("attack", mode); };
    move.speed = [](Unit*, int32_t, int32_t percent, uint8_t steps) noexcept { Log("speed", percent + steps); };
    move.approach = [](Game*, Unit*, Unit*, int32_t mode) noexcept { return Walk("approach", mode); };
    move.flee = [](Game*, Unit*, Unit*, uint8_t dist, int32_t) noexcept { return Walk("flee", dist); };
    move.circle = [](Game*, Unit*, Unit*, uint8_t dist, int32_t) noexcept { return Walk("circle", dist); };
    move.chase = [](Game*, Unit*, Unit*, uint8_t dist, int32_t) noexcept { return Walk("chase", dist); };
    move.cast = [](Game*, Unit*, uint8_t mode, int32_t skill, Unit*, int32_t, int32_t, uint8_t) noexcept {
        Log(("cast" + std::to_string(skill) + "/").c_str(), mode);
        return uint8_t {1};
    };
}

// One monster with a target. Run() thinks once with these rolls; it must use them all and make exactly these moves.
struct Monster {
    uint8_t control[0x80] {};
    uint8_t record[0x200] {};
    uint8_t body[0x200] {};
    Context c {};
    Monster(int32_t dist, bool contact) {
        c.control = control;
        c.record = record;
        c.target = reinterpret_cast<Unit*>(body + 0x100);
        c.dist = dist;
        c.contact = contact;
    }
    void Run(Think think, std::vector<int32_t> rolls, const char* expected, const char* what) {
        g_log.clear();
        g_rolls = std::move(rolls);
        think(nullptr, reinterpret_cast<Unit*>(body), &c);
        if (g_log != expected || !g_rolls.empty()) {
            std::printf("FAILED: %s: \"%s\", expected \"%s\", %zu rolls left\n", what, g_log.c_str(), expected, g_rolls.size());
            ++g_failed;
        }
    }
};
void Check(bool ok, const char* what) {
    if (!ok) {
        std::printf("FAILED: %s\n", what);
        ++g_failed;
    }
}

void Mephisto() {
    Monster m(2, true);
    m.Run(MephistoThink, {10, 1}, "circle3", "Mephisto in reach starts a volley on 10 and circles first");
    Check(m.c.Memory(0) == 3 && m.c.Memory(1) == 2 && m.c.Memory(2) == 2, "the volley counts from 1 + 3, minus this think");
    m.c.contact = 0;
    m.Run(MephistoThink, {32, 50}, "cast186/5", "the volley's first third");
    m.Run(MephistoThink, {65, 50}, "cast185/5", "its second third");
    Check(m.c.Memory(2) == 2, "the volley goes on while its count lasts");
    m.Run(MephistoThink, {66, 49}, "cast334/5", "its last third");
    Check(m.c.Memory(2) == 0 && m.c.Memory(1) == 0, "the count ends the volley, a roll under 50 the casting");

    Monster melee(1, true);
    melee.Run(MephistoThink, {11, 79, 79}, "attack4", "Mephisto in reach strikes");
    melee.Run(MephistoThink, {11, 79, 80}, "cast192/5", "or casts the nova");
    melee.Run(MephistoThink, {11, 80}, "speed50 circle3", "or circles");

    Monster away(21, false);
    away.Run(MephistoThink, {}, "speed50 chase6", "beyond 20 he comes closer");
    away.c.dist = 20;
    away.Run(MephistoThink, {50, 65}, "idle10", "no volley: he waits");
    away.Run(MephistoThink, {50, 64, 65}, "circle4", "circles when further than 5");
    away.c.dist = 5;
    away.Run(MephistoThink, {50, 64, 65}, "speed4 approach7", "or walks in");

    g_life = 20;
    Monster weak(4, false);
    weak.Run(MephistoThink, {39}, "speed50 flee8", "at 20% life he runs");
    g_blocked = true;
    weak.Run(MephistoThink, {39}, "speed50 flee8 circle3", "a blocked retreat becomes the volley's first move");
    Check(weak.c.Memory(2) == 0, "without staying in the volley");
    weak.Run(MephistoThink, {40, 65, 2, 0, 34}, "cast186/5", "low life raises the volley's chance to 66 and shortens casting");
    Check(weak.c.Memory(1) == 3, "34 is not under 50 - 16");
    g_life = 100;
}

void OblivionKnight() {
    g_knightCurse = [](Game*, Unit*, int32_t skill, int32_t) noexcept { Log("random", skill); };
    g_commonCurse = [](Game*, Unit*, int32_t skill, int32_t) noexcept { Log("curse", skill); };
    g_log.clear();
    g_rolls = {0, 1, 5};
    for (int i = 0; i < 3; ++i) {
        KnightCurse(nullptr, nullptr, 212, 3);
    }
    Check(g_log == "curse76 random212 random212", "one knight's curse in six is Iron Maiden");
}

}  // namespace

int main() {
    Record();
    Mephisto();
    OblivionKnight();
    return g_failed;
}
