// The monster AI parts: each whole think runs against recorders and scripted rolls, and the moves it made are compared.
#include "ai_arrow_trap.cpp"
#include "ai_bat.cpp"
#include "ai_blunderbore.cpp"
#include "ai_brute.cpp"
#include "ai_claw_viper.cpp"
#include "ai_corrupt_archer.cpp"
#include "ai_diablo.cpp"
#include "ai_evil_hole.cpp"
#include "ai_fallen.cpp"
#include "ai_fallen_shaman.cpp"
#include "ai_fetish.cpp"
#include "ai_fetish_shaman.cpp"
#include "ai_finger_mage.cpp"
#include "ai_frog.cpp"
#include "ai_gloam.cpp"
#include "ai_greater_mummy.cpp"
#include "ai_high_council.cpp"
#include "ai_maggot_queen.cpp"
#include "ai_maggot_young.cpp"
#include "ai_mephisto.cpp"
#include "ai_oblivion_knight.cpp"
#include "ai_panther_javelin.cpp"
#include "ai_panther_woman.cpp"
#include "ai_pet.cpp"
#include "ai_regurgitator.cpp"
#include "ai_sand_raider.cpp"
#include "ai_skeleton_mage.cpp"
#include "ai_spider.cpp"
#include "ai_summoner.cpp"
#include "ai_thorn_hulk.cpp"
#include "ai_vampire.cpp"
#include "ai_vulture.cpp"
#include "ai_water_watcher.cpp"
#include "ai_zakarum_priest.cpp"
#include "ai_zealot.cpp"

#include <algorithm>
#include <cstring>
#include <string>
#include <vector>

namespace {

int g_failed = 0;
std::string g_log;
std::vector<int32_t> g_rolls;
int32_t g_life = 100;
bool g_blocked = false;  // the next walking move cannot start
bool g_inMelee = false;
int32_t g_level = 0;     // of any skill
std::vector<int32_t> g_states;
Search g_found;  // what a search finds
struct Corpse {
    Unit* unit;
    int32_t radius;  // the smallest search that takes its room
};
std::vector<Corpse> g_corpses;
int32_t g_class = 0;
Unit* g_owner = nullptr;
int32_t g_targetDist = 0;  // to any unit that is no group member
int32_t g_nearDist = -1, g_nearContact = 0;  // the nearest target, none below 0
GroupEvent g_event;
struct Member {
    int32_t baseClass, dist;
    bool dead, blessed;
};
std::vector<Member> g_group;
int32_t g_mode = 12;                         // of any unit
int32_t g_fire = 0, g_cold = 0;              // resistances
bool g_line = true;
bool g_spot = true;  // a frog can surface here
const uint8_t* g_record = nullptr;  // the monstats row of the monster that thinks

void Log(const char* what, int32_t a) { g_log += std::string(g_log.empty() ? "" : " ") + what + std::to_string(a); }
// The game finds no skill that the monster's row does not give it, so a cast of one does nothing.
bool Owns(int32_t skill) {
    int16_t owned[8];
    std::memcpy(owned, g_record + 0x1c4, sizeof(owned));
    return std::find(owned, owned + 8, skill) != owned + 8;
}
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
    move.delay = [](Game*, Unit*, int32_t frames) noexcept { Log("delay", frames); };
    move.attack = [](Game*, Unit*, int32_t mode, Unit*) noexcept { Log("attack", mode); };
    move.speed = [](Unit*, int32_t, int32_t percent, uint8_t steps) noexcept { Log("speed", percent + steps); };
    move.approach = [](Game*, Unit*, Unit*, int32_t mode) noexcept { return Walk("approach", mode); };
    move.closeTo = [](Game*, Unit*, Unit*, uint8_t dist) noexcept { return Walk("close", dist); };
    move.runIn = [](Game*, Unit*, Unit*, int32_t mode) noexcept { return Walk("run", mode); };
    move.flee = [](Game*, Unit*, Unit*, uint8_t dist, int32_t) noexcept { return Walk("flee", dist); };
    move.circle = [](Game*, Unit*, Unit*, uint8_t dist, int32_t) noexcept { return Walk("circle", dist); };
    move.wander = [](Game*, Unit*, uint8_t dist) noexcept { return Walk("wander", dist); };
    move.chase = [](Game*, Unit*, Unit*, uint8_t dist, int32_t) noexcept { return Walk("chase", dist); };
    move.cast = [](Game*, Unit*, uint8_t mode, int32_t skill, Unit*, int32_t, int32_t, uint8_t) noexcept {
        Log(((Owns(skill) ? "cast" : "NOT-OWNED") + std::to_string(skill) + "/").c_str(), mode);
        return uint8_t {1};
    };
    move.castSequence = [](Game*, Unit*, int32_t skill, Unit*, int32_t, int32_t) noexcept { Log(Owns(skill) ? "sequence" : "NOT-OWNED", skill); };
    move.canUse = [](Game*, Unit*, int32_t skill, Unit*, int32_t, int32_t) noexcept -> int32_t { return Owns(skill); };
    move.skillLevel = [](Unit*, int32_t skill) noexcept { return Owns(skill) ? g_level : 0; };
    move.setState = [](Unit*, int32_t state, int32_t on) noexcept { Log(on != 0 ? "state" : "clear", state); };
    move.search = [](Game*, Unit*, Search* out, SearchFn, int32_t) noexcept {
        *out = g_found;
        return g_found.found;
    };
    move.corpses = [](Game*, Unit*, int32_t radius, int32_t nth, Unit** corpse) noexcept {
        int32_t count = 0;
        for (const Corpse& c : g_corpses) {
            if (c.radius <= radius && count++ == nth) {
                *corpse = c.unit;
            }
        }
        return count;
    };
    move.tellGroup = [](Game*, Unit*, GroupEvent* event) noexcept { Log("tell", event->type); };
    // a member's "unit" is its row in g_group; any other unit has the states of g_states
    static const auto member = [](Unit* unit) noexcept -> const Member* {
        const auto* m = reinterpret_cast<const Member*>(unit);
        return !g_group.empty() && m >= g_group.data() && m < g_group.data() + g_group.size() ? m : nullptr;
    };
    move.hasState = [](Unit* unit, int32_t state) noexcept -> int32_t {
        const Member* m = member(unit);
        return m != nullptr ? m->blessed : std::find(g_states.begin(), g_states.end(), state) != g_states.end();
    };
    move.dead = [](Unit* unit) noexcept -> int32_t { return member(unit)->dead; };
    move.inMelee = [](Unit*) noexcept -> int32_t { return g_inMelee; };
    move.targetable = [](Unit*) noexcept { return 1; };
    move.distance = [](Unit*, Unit* to) noexcept { return member(to) != nullptr ? member(to)->dist : g_targetDist; };
    move.baseClass = [](Game*, Unit* unit) noexcept { return member(unit)->baseClass; };
    move.overlay = [](Unit*, int32_t overlay, int32_t) noexcept { Log("overlay", overlay); };
    move.unitType = [](Unit*) noexcept { return 1; };
    move.classId = [](Unit*) noexcept { return g_class; };
    move.owner = [](Unit*) noexcept { return g_owner; };
    move.kill = [](Game*, Unit*, Unit*) noexcept { Log("dies", 0); };
    move.killerOf = [](Game*, Unit* unit) noexcept { return unit; };
    move.levelId = [](Unit*) noexcept { return g_level; };
    move.position = [](Unit*, int32_t*, int32_t*) noexcept { return true; };
    move.mode = [](Unit*) noexcept { return g_mode; };
    move.stat = [](Unit*, int32_t stat) noexcept { return stat == 39 ? g_fire : g_cold; };
    move.friendly = [](Unit*, Unit*) noexcept { return 1; };
    move.clearLine = [](Unit*, Unit*) noexcept -> int32_t { return g_line; };
    move.summonerMet = [](Game*, Unit*, Unit*) noexcept { Log("met", 0); };
    move.emerge = [](Game*, Unit*) noexcept -> int32_t { return g_spot; };
    move.nearest = [](Game*, Unit*, int32_t* dist, int32_t* contact) noexcept {
        *dist = g_nearDist;
        *contact = g_nearContact;
        return g_nearDist < 0 ? nullptr : reinterpret_cast<Unit*>(&g_found);
    };
    move.unitById = [](Game*, int32_t, uint32_t id) noexcept { return id == 0 ? nullptr : reinterpret_cast<Unit*>(&g_found); };
    move.nextEvent = [](Unit*) noexcept { return g_event.type == 0 ? nullptr : &g_event; };
    move.dropEvent = [](Game*, Unit*) noexcept { g_event.type = 0; };
    move.group = [](Game* game, Unit* unit, void* out, MemberFn each) noexcept {
        for (Member& m : g_group) {
            if (each(game, unit, reinterpret_cast<Unit*>(&m), out)) {
                return;
            }
        }
    };
}

alignas(8) uint8_t g_game[0x200] {};
int32_t& g_frame = *reinterpret_cast<int32_t*>(g_game + 0x170);

// One monster with a target. Run() thinks once with these rolls; it must use them all and make exactly these moves.
struct Monster {
    uint8_t control[0x80] {};
    uint8_t record[0x200] {};
    uint8_t body[0x200] {};
    Context c {};
    void Skills(std::vector<int16_t> ids, uint8_t mode) {
        std::memcpy(record + 0x1c4, ids.data(), ids.size() * 2);
        std::memset(record + 0x1d4, mode, ids.size());
    }
    void Aips(std::vector<int16_t> values) {
        for (size_t i = 0; i < values.size(); ++i) {
            Aip(static_cast<int>(i) + 1, values[i]);
        }
    }
    Monster(int32_t dist, bool contact) {
        c.control = control;
        c.record = record;
        c.target = reinterpret_cast<Unit*>(body + 0x100);
        c.dist = dist;
        c.contact = contact;
    }
    void Aip(int n, int16_t value) { std::memcpy(record + 0x90 + (n - 1) * 6, &value, sizeof(value)); }
    void Run(Think think, std::vector<int32_t> rolls, const char* expected, const char* what) {
        g_log.clear();
        g_rolls = std::move(rolls);
        g_record = record;
        think(reinterpret_cast<Game*>(g_game), reinterpret_cast<Unit*>(body), &c);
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
    m.Skills({185, 186, 192, 334}, A2);
    m.Run(MephistoThink, {10, 1}, "circle3", "Mephisto in reach starts a volley on 10 and circles first");
    Check(m.c.Memory(0) == 3 && m.c.Memory(1) == 2 && m.c.Memory(2) == 2, "the volley counts from 1 + 3, minus this think");
    m.c.contact = 0;
    m.Run(MephistoThink, {32, 50}, "cast186/5", "the volley's first third");
    m.Run(MephistoThink, {65, 50}, "cast185/5", "its second third");
    Check(m.c.Memory(2) == 2, "the volley goes on while its count lasts");
    m.Run(MephistoThink, {66, 49}, "cast334/5", "its last third");
    Check(m.c.Memory(2) == 0 && m.c.Memory(1) == 0, "the count ends the volley, a roll under 50 the casting");

    Monster melee(1, true);
    melee.Skills({185, 186, 192, 334}, A2);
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
    weak.Skills({185, 186, 192, 334}, A2);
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

void FetishShaman() {
    g_fetishShaman = [](Game*, Unit*, Context*) noexcept { Log("d2r", 0); };
    g_level = 7;
    Monster m(6, false);
    m.Aip(1, 30);
    m.Aip(2, 45);
    m.Skills({178, 177, 327}, A1);
    m.Run(FetishShamanThink, {}, "d2r0", "a shaman breathes fire below the skill's level in distance");
    g_states = {12};
    m.Run(FetishShamanThink, {49}, "clear12 circle4", "and stops breathing before anything else");
    g_states.clear();

    m.c.dist = 8;
    m.Run(FetishShamanThink, {79}, "chase6", "alone he closes in to 6");
    g_group = {{141, 40, false, false}, {212, 26, false, false}};
    m.Run(FetishShamanThink, {44}, "cast177/7", "he blesses a member within 26 while a fetish is left");
    m.Run(FetishShamanThink, {45, 50}, "idle10", "or not");
    g_group = {{396, 5, false, true}};
    m.Run(FetishShamanThink, {50}, "idle10", "a blessed member needs nothing");
    g_group.clear();

    uint8_t corpse[0x20] {};
    g_found.found = reinterpret_cast<Unit*>(corpse);
    g_found.count = 2;
    g_found.dist = 15;
    m.Run(FetishShamanThink, {45}, "tell10 sequence327", "30 + 8 for each of two corpses raises one");
    g_found.dist = 16;
    m.Run(FetishShamanThink, {45}, "chase10", "or walks to it");
    m.c.dist = 7;
    m.Run(FetishShamanThink, {46, 0}, "circle4", "46 does not");
    g_found = {};
    g_level = 0;
}

void Pet() {
    Check(PetReach(1) == 6 && PetReach(10) == 11 && PetReach(60) == 25, "a pet strays 6 + half the pets, at most 25");
    //              dist reach trail mode onWay sameArea
    Check(PetFollowMode({5, 6, 40, 1, false, true}) == WalkStay, "near an idle owner it stays");
    Check(PetFollowMode({5, 6, 40, 2, false, true}) == WalkAside, "beside a walking one it walks along");
    Check(PetFollowMode({5, 6, 40, 1, true, true}) == WalkAside, "or one still on the way");
    Check(PetFollowMode({7, 6, 40, 2, false, true}) == WalkTo, "past its reach it follows");
    Check(PetFollowMode({5, 6, 40, 1, false, false}) == WalkTo, "and into another area");
    Check(PetFollowMode({100, 6, 40, 1, false, true}) == WalkTo, "at 100 it still walks");
    Check(PetFollowMode({101, 6, 24, 1, false, true}) == WalkWarp, "past 100 it warps");
    Check(PetFollowMode({24, 6, 24, 1, false, true}) == WalkOffTrail, "near the trail it leaves it");
    Check(PetFollowMode({25, 6, 24, 1, false, true}) == WalkTo, "unless it is 25 away");
    Check(PetFollowMode({5, 6, 24, 2, false, true}) == WalkAside, "or walking along");
}

void Bat() {
    Monster m(6, false);
    m.Run(BatThink, {}, "attack10 delay8", "a bat rises");
    m.Run(BatThink, {79}, "attack11 delay1", "hovers a frame");
    g_life = 49;
    m.Run(BatThink, {80}, "attack11 delay1", "also when weak and further than 5");
    g_life = 50;
    m.Run(BatThink, {80}, "attack9", "and comes in on 80");
    g_life = 34;
    m.Run(BatThink, {32}, "flee12", "below 35% life it flees");
    m.Run(BatThink, {}, "attack10 delay8", "and rises again");
    g_inMelee = true;
    m.Run(BatThink, {}, "attack9", "in melee it needs no roll");
    g_inMelee = false;
    m.c.Memory(1) = 20;
    m.Run(BatThink, {24}, "wander6", "it flees 20 times at most");
    m.c.dist = 8;
    m.Run(BatThink, {25}, "idle30", "from 8 on it waits");
    m.c.dist = 7;
    m.Run(BatThink, {25}, "approach0", "nearer it attacks");
    m.Run(BatThink, {}, "approach0", "once in reach");
    m.c.contact = 1;
    m.Run(BatThink, {49}, "attack5", "with one blow");
    m.Run(BatThink, {50, 33, 65}, "attack4", "or the other");
    m.Run(BatThink, {50, 32}, "flee12", "or flees");
    Check(m.c.Memory(0) == BatCircle, "to circle again");
    g_life = 100;
}

void SandRaider() {
    Monster m(4, false);
    m.Aips({40, 70, 75, 15, 18});
    m.Skills({156}, 14);
    m.Run(SandRaiderThink, {69}, "clear90 clear91 circle0", "a raider circles from afar");
    m.Run(SandRaiderThink, {70, 69}, "approach0", "or comes in");
    m.c.contact = 1;
    m.Run(SandRaiderThink, {70, 74}, "attack4", "strikes");
    m.Run(SandRaiderThink, {70, 75}, "idle15", "or waits AIParam 4");
    m.c.Memory(0) = 17;
    m.Run(SandRaiderThink, {70, 74}, "overlay46 attack4", "glows and still acts");
    m.Run(SandRaiderThink, {35}, "state91 cast156/14", "then lands the enraged blow");
    Check(m.c.Memory(0) == 0 && m.c.Memory(1) == 0, "which calms him");
    g_life = 39;
    g_class = 30;
    m.c.Memory(0) = 18;
    m.Run(SandRaiderThink, {34}, "state90 circle0", "class 30 glows blue; nobody near counts as a try");
    Check(m.c.Memory(2) == 1, "of ten");
    uint8_t other[1] {};
    g_found.found = reinterpret_cast<Unit*>(other);
    m.Run(SandRaiderThink, {}, "state90 approach0", "a weak one joins another monster");
    g_found = {};
    g_life = 100;
    g_class = 0;
}

void FallenShaman() {
    Monster m(14, false);
    m.Aips({45, 60, 60});
    m.Skills({181, 160}, 14);
    g_nearDist = 14;
    m.Run(FallenShamanThink, {59}, "tell1 cast160/14", "a shaman throws fire within 15");
    m.Run(FallenShamanThink, {60, 59}, "circle3", "or circles");
    g_nearDist = 15;
    m.Run(FallenShamanThink, {60}, "idle10", "or waits");
    uint8_t corpse[1] {};
    g_found.found = reinterpret_cast<Unit*>(corpse);
    g_found.count = 1;
    m.Run(FallenShamanThink, {44}, "tell1 sequence181", "he raises his dead");
    m.Run(FallenShamanThink, {45, 60}, "idle10", "on one roll");
    m.c.contact = 1;
    m.Run(FallenShamanThink, {}, "attack4", "in melee he strikes");
    g_found = {};
    g_nearDist = -1;
}

void PantherWoman() {
    Monster m(9, false);
    m.Aips({70, 70, 8, 6, 15});
    m.Run(PantherWomanThink, {69}, "speed75 run7", "a panther woman runs in");
    m.Run(PantherWomanThink, {70, 14}, "circle3", "or circles");
    m.Run(PantherWomanThink, {70, 15}, "idle6", "or waits without her kind");
    uint8_t kin[1] {};
    g_found.found = reinterpret_cast<Unit*>(kin);
    g_found.dist = 9;
    m.Run(PantherWomanThink, {70, 15}, "speed75 approach7", "or joins it from 9");
    g_found.dist = 8;
    m.Run(PantherWomanThink, {70, 15}, "idle6", "not from 8");
    g_found = {};
    m.c.contact = 1;
    m.Run(PantherWomanThink, {69}, "attack4", "in reach she strikes");
    m.Run(PantherWomanThink, {70}, "idle6", "or waits");
}

void ClawViper() {
    Monster m(7, false);
    m.Aips({75, 50, 50, 40, 15});
    m.Skills({107}, 14);
    m.Run(ClawViperThink, {49}, "approach7", "a viper walks in first");
    m.Run(ClawViperThink, {50, 39}, "cast107/14 state90", "then charges");
    m.Run(ClawViperThink, {50, 40}, "clear90 idle15", "or waits");
    m.c.dist = 8;
    m.Run(ClawViperThink, {50}, "clear90 idle15", "a charge needs less than 8");
    m.c.contact = 1;
    m.Run(ClawViperThink, {74, 49}, "clear90 attack4", "in reach it strikes");
    m.Run(ClawViperThink, {74, 50}, "clear90 attack5", "in two ways");
    m.Run(ClawViperThink, {75}, "clear90 idle15", "or waits");
}

void Vampire() {
    Monster m(12, false);
    m.Aips({55, 20, 24, 0, 3});
    m.Skills({169, 170, 171, 183}, 7);
    g_nearDist = 20;
    m.Run(VampireThink, {19, 49, 49}, "cast169/7", "a vampire shoots the nearest");
    m.Run(VampireThink, {19, 49, 50}, "cast183/7", "in two ways");
    m.Run(VampireThink, {19, 50}, "cast170/7", "or lays a fire wall");
    g_level = 36;
    m.Run(VampireThink, {19, 74, 0}, "cast169/7", "in Act I it only shoots");
    g_level = 0;
    m.Run(VampireThink, {20}, "approach7", "or walks in from more than 10");
    m.Aip(5, 4);
    m.Run(VampireThink, {19, 0}, "cast171/7", "one that knows only the meteor casts it");
    m.Aip(5, 3);
    m.c.contact = 1;
    m.Run(VampireThink, {54, 31}, "attack4", "in reach it strikes");
    m.Run(VampireThink, {55, 33}, "idle15", "or waits");
    m.c.contact = 0;
    g_life = 32;
    g_blocked = true;
    m.Run(VampireThink, {}, "flee8", "weak it runs, blocked or not");
    g_life = 75;
    g_blocked = true;
    m.Run(VampireThink, {19, 20}, "speed0 flee8 cast170/7", "cornered it casts");
    m.c.dist = 14;
    m.Run(VampireThink, {19, 21, 0}, "cast169/7", "from 14 it stops running and shoots");
    g_life = 76;
    m.Run(VampireThink, {}, "approach7", "above 75% it comes back");
    g_life = 100;
    m.c.dist = 24;
    m.Run(VampireThink, {}, "approach7", "once roused it comes from any distance");
    m.c.target = nullptr;
    m.Run(VampireThink, {}, "idle10", "without a target it calms");
    m.c.target = reinterpret_cast<Unit*>(m.body);
    m.Run(VampireThink, {}, "idle15", "and waits from aip3 on");
    g_nearDist = -1;
}

void Fetish() {
    Monster m(9, false);
    m.Run(FetishThink, {}, "speed50 approach7", "a fetish runs in");
    m.c.contact = 1;
    for (int i = 0; i < 4; ++i) {
        m.Run(FetishThink, {}, "attack4", "strikes four times");
    }
    m.Run(FetishThink, {}, "speed50 flee14", "and runs away");
    m.c.dist = 13;
    m.Run(FetishThink, {20}, "idle10", "until 13 away");
    Check(m.c.Memory(0) == FetishRush, "then comes back");
    g_life = 33;
    m.c.Memory(0) = FetishFight;
    m.c.Memory(1) = 9;
    m.Run(FetishThink, {}, "attack4", "it finishes a weak target");
    g_life = 100;
    g_event.type = EventRaising;
    g_event.aboutId = 1;
    m.Run(FetishThink, {}, "speed50 approach0", "it runs to its shaman's call");
    Check(g_event.type == 0 && m.c.Memory(0) == FetishRush, "once");
}

void Brute() {
    Monster m(3, true);
    m.Aips({75, 0, 0});
    m.Run(BruteThink, {74, 0}, "attack4", "a brute strikes");
    m.Run(BruteThink, {75, 0}, "idle15", "or waits, never circles");
    m.c.contact = 0;
    g_life = 60;
    m.Run(BruteThink, {}, "speed40 run7", "hurt it runs faster");
    g_life = 10;
    m.Run(BruteThink, {}, "speed60 run7", "by 60 at most");
    g_life = 100;
}

void ThornHulk() {
    Monster m(1, true);
    m.Aips({80, 15, 10, 30});
    m.Skills({215}, 5);
    m.Run(ThornHulkThink, {79, 29}, "idle1", "a hulk starts its flurry");
    for (int i = 0; i < 5; ++i) {
        m.Run(ThornHulkThink, {}, "cast215/5", "strikes five times");
    }
    m.Run(ThornHulkThink, {79, 29}, "idle1", "and may start again at once");
    m.c.contact = 0;
    m.Run(ThornHulkThink, {}, "run7", "a lost target ends it");
    m.c.contact = 1;
    m.Run(ThornHulkThink, {79, 30, 14}, "attack5", "single blows");
    m.Run(ThornHulkThink, {80, 10}, "idle15", "or it waits");
}

void Blunderbore() {
    Monster m(1, true);
    m.Aips({75, 15, 60, 12, 40});
    m.Skills({97}, 14);
    m.Run(BlunderboreThink, {74, 39}, "cast97/14", "a blunderbore smites");
    m.Run(BlunderboreThink, {74, 40}, "attack4", "or strikes");
    m.Run(BlunderboreThink, {75}, "idle15", "and rolls for its first blow too");
    m.c.contact = 0;
    m.Run(BlunderboreThink, {59}, "approach7", "it walks in");
    m.Run(BlunderboreThink, {60}, "idle12", "or waits");
}

void MaggotYoung() {
    Monster m(1, true);
    m.Aips({75, 15, 60, 15});
    m.Run(MaggotYoungThink, {74}, "attack4", "a young maggot bites");
    m.Run(MaggotYoungThink, {74}, "attack4", "and bites again");
    m.Run(MaggotYoungThink, {75}, "idle15", "or waits");
}

void Spider() {
    Monster m(9, false);
    m.Aips({45, 33, 15, 75, 25});
    m.Skills({173}, 5);
    m.Run(SpiderThink, {15, 19}, "wander6", "a spider creeps");
    m.Run(SpiderThink, {15, 20}, "idle15", "or waits");
    m.Run(SpiderThink, {14}, "run0", "until it hunts");
    m.Run(SpiderThink, {}, "run0", "and keeps on");
    m.c.contact = 1;
    m.c.dist = 1;
    m.Run(SpiderThink, {45, 14}, "circle4", "it circles on aip3");
    g_life = 24;
    m.Run(SpiderThink, {45}, "cast173/5", "hurt it spins a web");
    m.Run(SpiderThink, {20}, "flee4", "and runs");
    m.c.contact = 0;
    m.c.dist = 8;
    m.Run(SpiderThink, {}, "circle12", "to 8 away");
    m.c.Memory(0) = SpiderHurt;
    g_life = 76;
    m.Run(SpiderThink, {14}, "run0", "it comes back above 75%");
    g_life = 100;
}

void Vulture() {
    g_vulture = [](Game*, Unit* unit, Context*) noexcept { *reinterpret_cast<int32_t*>(reinterpret_cast<uint8_t*>(unit) + 0x0c) = g_level; };
    Monster m(1, true);
    g_level = 4;
    m.Run(VultureThink, {}, "delay12", "a vulture waits after its blow");
    g_level = 1;
    m.Run(VultureThink, {}, "", "not after anything else");
    m.c.contact = 0;
    g_level = 4;
    m.Run(VultureThink, {}, "", "nor out of reach");
    g_level = 0;
}

void GreaterMummy() {
    Check(std::memcmp(GreaterMummyCircles[0].expected, GreaterMummyCircles[0].bytes, 4) == 0 && GreaterMummyCircles[0].bytes[4] == 0x90,
          "only the mummy's jump to waiting goes");
}

void Zealot() {
    Check(ZealotPatches[0].bytes[0] == 0x90 && ZealotPatches[1].bytes[1] == 0x90 && ZealotPatches[1].size == 2, "both gates go");
    Check(ZealotPatches[2].size == 4 && ZealotPatches[2].bytes[3] == 0x90, "and a pause leaves the next strike to chance");
}

void MaggotQueen() {
    Check(MaggotQueenRest[0].expected[3] == 25 && MaggotQueenRest[0].bytes[3] == 1, "a queen rests aip2 frames, not 25 times that");
}

void WaterWatcher() {
    Monster m(11, false);
    m.Aips({70, 5, 600, 500, 20});
    m.Skills({176, 180}, 14);
    alignas(8) uint8_t head[0x20] {};
    head[0x0c] = 1;
    g_owner = reinterpret_cast<Unit*>(head);
    g_frame = 1000;
    m.Run(WatcherLimbThink, {}, "cast176/14 delay8", "a limb dives first");
    Check(m.c.Memory(1) == 1088, "for the low byte of 600 frames");
    g_frame = 1088;
    m.Run(WatcherLimbThink, {}, "delay20", "it stays down");
    g_frame = 1089;
    m.Run(WatcherLimbThink, {}, "cast180/8", "and comes up within 12");
    Check(m.c.Memory(1) == 1089 + 244, "for the low byte of 500 frames");
    m.Run(WatcherLimbThink, {5}, "idle20", "it waits out of reach");
    m.c.contact = 1;
    m.Run(WatcherLimbThink, {69}, "attack4", "and strikes in reach");
    m.c.dist = 13;
    m.c.contact = 0;
    g_frame = 2000;
    m.Run(WatcherLimbThink, {}, "cast176/14 delay8", "beyond 12 it dives");
    head[0x0c] = 12;
    m.Run(WatcherLimbThink, {39}, "dies0", "it dies with its head");
    g_owner = nullptr;
    m.Run(WatcherLimbThink, {}, "dies0", "or without one");

    Monster h(20, false);
    h.Aips({70, 5, 600, 500, 20});
    h.Skills({176, 180}, 14);
    g_nearDist = 12;
    h.Run(WatcherHeadThink, {}, "cast176/14 delay8", "a head dives first");
    g_frame = 3000;
    h.Run(WatcherHeadThink, {75}, "delay20", "it stays down on 75");
    h.Run(WatcherHeadThink, {74}, "cast180/8", "or comes up");
    g_frame = 4000;
    h.Run(WatcherHeadThink, {5, 69}, "attack4", "spits");
    h.Run(WatcherHeadThink, {4}, "cast176/14 delay20", "or dives again");
    g_nearDist = -1;
}

void SkeletonMage() {
    Monster m(10, false);
    m.Aips({35});
    g_nearDist = 10;
    g_targetDist = 10;
    m.Run(SkeletonMageThink, {29}, "speed10 close10", "a mage comes closer from 10");
    m.Run(SkeletonMageThink, {30, 34}, "attack4", "or shoots");
    m.Run(SkeletonMageThink, {30, 35, 19}, "circle4", "or circles");
    g_targetDist = 5;
    m.Run(SkeletonMageThink, {0, 34}, "attack4", "on Normal it never steps back");
    m.c.difficulty = 2;
    m.Run(SkeletonMageThink, {49}, "speed25 flee5", "on Hell half the time");
    g_blocked = true;
    m.Run(SkeletonMageThink, {49}, "speed25 flee5 attack4", "or shoots when it cannot");
    g_targetDist = 0;
    g_nearDist = -1;
}

void PantherJavelin() {
    Monster m(7, false);
    m.Aips({70, 70, 12, 10, 15});
    g_nearDist = 7;
    m.Run(PantherJavelinThink, {9}, "flee16 delay15", "a thrower steps back");
    m.Run(PantherJavelinThink, {10, 69}, "attack4", "or throws");
    g_nearDist = 13;
    m.Run(PantherJavelinThink, {69}, "chase4", "beyond 12 she comes closer");
    m.Run(PantherJavelinThink, {70, 70}, "idle15", "or waits");
    g_nearDist = 30;
    g_found.found = reinterpret_cast<Unit*>(m.body);
    g_found.dist = 13;
    m.Run(PantherJavelinThink, {70}, "approach7", "from 30 she joins her kind");
    g_found = {};
    g_nearDist = -1;
}

void FingerMage() {
    Monster m(6, false);
    m.Aips({40, 40, 50, 30});
    m.Skills({196}, 8);
    m.Run(FingerMageThink, {}, "approach7", "a groper walks up to 6");
    m.c.dist = 5;
    m.Run(FingerMageThink, {39}, "cast196/8", "and throws");
    m.Run(FingerMageThink, {40}, "idle12", "or waits");
    g_states = {0x54};
    m.Run(FingerMageThink, {40}, "approach0", "it comes to a caught target");
    g_states.clear();
    g_life = 29;
    m.Run(FingerMageThink, {}, "flee9", "weak it runs");
    for (int i = 0; i < 5; ++i) {
        m.Run(FingerMageThink, {25}, "speed0 flee14", "five steps");
    }
    m.Run(FingerMageThink, {25}, "idle15", "and no more");
    g_life = 100;
    g_inMelee = true;
    m.Run(FingerMageThink, {}, "cast196/8", "in melee it throws at once");
    g_inMelee = false;
}

void Frog() {
    g_frog = [](Game*, Unit*, Context*) noexcept { Log("d2r", 0); };
    Monster m(33, false);
    m.Aips({60, 45});
    m.Skills({176, 180}, S1);
    m.Run(FrogThink, {}, "d2r0", "a frog further than 32 dives with D2R's code");
    m.c.dist = 32;
    g_spot = false;
    m.Run(FrogThink, {}, "idle8", "within 32 it waits for a free spot");
    g_spot = true;
    m.Run(FrogThink, {}, "cast180/8", "and surfaces");
    m.Run(FrogThink, {65}, "close4", "it stays up at any distance");
    m.Run(FrogThink, {66}, "circle4", "or circles");
    m.c.dist = 11;
    m.Run(FrogThink, {44}, "attack5", "within 12 it spits");
    m.c.contact = 1;
    m.Run(FrogThink, {59}, "attack4", "in reach: strike,");
    m.Run(FrogThink, {79}, "attack5", "spit,");
    m.Run(FrogThink, {84}, "circle3", "circle,");
    m.Run(FrogThink, {89}, "approach0", "press on");
    m.Run(FrogThink, {90}, "delay25", "or wait");
    m.c.Memory(2) = 1;
    m.Run(FrogThink, {}, "d2r0", "under water D2R's code decides");
}

void Regurgitator() {
    alignas(8) uint8_t corpse[0x200] {}, other[0x200] {};
    *reinterpret_cast<int32_t*>(corpse + d2r::rva::UnitIdField) = 77;
    *reinterpret_cast<int32_t*>(other + d2r::rva::UnitIdField) = 78;
    Monster m(9, false);
    m.Aips({70, 50, 40, 0, 3});
    m.Skills({214}, S1);
    m.Run(RegurgitatorThink, {3, 39}, "approach0", "no corpse: a Corpulent walks on");
    m.Run(RegurgitatorThink, {3, 40}, "idle8", "or waits");
    m.Run(RegurgitatorThink, {2}, "wander8", "a far search without a corpse");
    g_corpses = {{reinterpret_cast<Unit*>(corpse), 24}, {reinterpret_cast<Unit*>(other), 24}};
    m.Run(RegurgitatorThink, {2, 0}, "close1", "aip5 looks in the rooms within 24");
    Check(m.c.Memory(0) == 2 && m.c.Memory(1) == 77, "it remembers the corpse");
    m.c.Memory(0) = 0;
    m.Run(RegurgitatorThink, {2, 1}, "close1", "for one at random");
    Check(m.c.Memory(1) == 78, "the second");
    m.c.Memory(0) = 0;
    g_corpses = {{reinterpret_cast<Unit*>(corpse), 2}};
    m.Run(RegurgitatorThink, {0, 20, 2, 0}, "close1", "one in five eats in its own room, aip5 looks further");
    g_targetDist = 2;
    m.Run(RegurgitatorThink, {99}, "idle8", "it has arrived");
    m.Run(RegurgitatorThink, {99}, "cast214/8", "it eats");
    m.c.contact = 1;
    m.Run(RegurgitatorThink, {99}, "flee8", "full and in reach it backs off");
    m.c.contact = 0;
    m.Run(RegurgitatorThink, {99}, "attack5", "then spits");
    m.Run(RegurgitatorThink, {99}, "flee16", "and runs");
    m.Run(RegurgitatorThink, {0, 19}, "close1", "the corpse in its room");
    g_targetDist = 3;
    m.Run(RegurgitatorThink, {99}, "wander8", "not reached in one walk: it gives up");
    m.Run(RegurgitatorThink, {0, 19}, "close1", "again");
    g_targetDist = 2;
    m.Run(RegurgitatorThink, {99}, "idle8", "arrived");
    g_mode = 1;
    m.Run(RegurgitatorThink, {99}, "wander8", "the corpse is gone");
    g_mode = 12;
    g_corpses.clear();
    g_targetDist = 0;
    m.c.contact = 1;
    m.Run(RegurgitatorThink, {3, 69}, "attack4", "in reach it strikes");
}

void ZakarumPriest() {
    Monster m(1, true);
    m.Aips({25, 5, 50});
    m.Skills({179, 183, 184, 205}, S1);
    m.Run(ZakarumPriestThink, {24}, "attack4", "a priest in reach strikes");
    m.Run(ZakarumPriestThink, {25}, "circle4", "or circles, and never casts");
    g_life = 32;
    m.Run(ZakarumPriestThink, {}, "cast184/8", "below 33% life he teleports");
    m.Run(ZakarumPriestThink, {32}, "attack4", "but not twice running; lost life adds an eighth");
    g_life = 100;
    m.c.contact = 0;
    g_found.found = m.c.target;
    m.Run(ZakarumPriestThink, {24}, "cast179/8", "he heals on one roll in four");
    m.Run(ZakarumPriestThink, {25, 24, 4}, "cast205/8", "casts Blizzard");
    m.Run(ZakarumPriestThink, {25, 24, 49}, "cast183/8", "then lightning");
    g_found = {};
    m.Run(ZakarumPriestThink, {24, 5, 50}, "idle12", "or waits");
    m.Run(ZakarumPriestThink, {25, 29}, "circle4", "no cast: circles");
    m.Run(ZakarumPriestThink, {25, 30}, "idle20", "or waits longer");
    g_line = false;
    m.Run(ZakarumPriestThink, {24, 4}, "cast205/8", "behind a wall only Blizzard");
    g_line = true;
}

void HighCouncil() {
    Monster m(8, false);
    m.Aips({65, 4, 30, 20});
    m.Skills({62, 179}, S1);
    m.Run(HighCouncilThink, {3}, "approach7", "a member at full life never casts");
    g_life = 98;
    m.Run(HighCouncilThink, {3}, "idle8", "a hurt one stops on aip2");
    m.Run(HighCouncilThink, {39}, "cast62/8", "for a Hydra");
    m.c.Memory(0) = 2;
    m.Run(HighCouncilThink, {40}, "idle12", "with nobody to heal he waits");
    m.c.Memory(0) = 2;
    g_found.found = m.c.target;
    m.Run(HighCouncilThink, {79}, "cast179/8", "or heals");
    g_found = {};
    m.c.Memory(0) = 2;
    m.c.contact = 1;
    m.Run(HighCouncilThink, {}, "flee6", "reached while casting he steps away");
    m.c.Memory(0) = 0;
    m.Run(HighCouncilThink, {64}, "attack4", "in reach he strikes");
    m.Run(HighCouncilThink, {65, 29}, "attack8", "or shoots");
    m.Run(HighCouncilThink, {65, 30, 4}, "idle12", "or waits");
    m.Run(HighCouncilThink, {}, "attack8", "and then shoots for sure");
    g_life = 19;
    m.c.contact = 0;
    for (int i = 0; i < 5; ++i) {
        m.Run(HighCouncilThink, {4}, "flee6 delay32", "below 20% life he runs");
    }
    m.Run(HighCouncilThink, {4}, "wander12", "five times at most");
    g_life = 100;
}

void Summoner() {
    Monster m(3, false);
    m.Aips({40, 50, 20, 0, 60});
    m.Skills({55, 44, 47, 51, 72}, SC);
    g_fire = 10;
    m.Run(SummonerThink, {59, 40, 32}, "met0 flee6 cast44/7", "the Summoner steps away; cold is the better element: Frost Nova");
    m.Run(SummonerThink, {60, 39}, "cast55/7", "Glacial Spike the next time");
    m.Run(SummonerThink, {60, 40, 33, 49}, "cast47/7", "Fire Ball");
    m.Run(SummonerThink, {60, 40, 33, 49}, "cast51/7", "Fire Wall");
    m.Run(SummonerThink, {60, 40, 33, 50, 19}, "cast72/7", "Weaken");
    g_fire = 0;
    g_cold = 10;
    m.c.dist = 5;
    m.Run(SummonerThink, {40, 50, 32}, "cast47/7", "fire is the better element");
    m.Run(SummonerThink, {40, 50, 33, 20}, "wander4", "or he walks");
    m.Run(SummonerThink, {39}, "cast55/7", "Frost Nova needs a target nearer than 4");
    m.Run(SummonerThink, {39}, "cast55/7", "whatever the turn");
}

void ArrowTrap() {
    for (const auto& p : ArrowTrapWait) {
        Check(std::memcmp(p.expected, p.bytes, 3) == 0 && p.expected[3] == 0x4c && p.bytes[3] == 0x44, "the wait goes to the gate's field");
    }
}

void EvilHole() {
    Check(EvilHoleOpens[0].expected[2] == 5 && EvilHoleOpens[0].bytes[2] == 10, "a hole opens at 10, not 5");
}

void Fallen() {
    Check(FallenDistance(-19, 1) == 19 && FallenDistance(20, 0) == 20, "Fallen run from a death within 20 along x");
    Check(FallenDistance(1, 39) == 19 && FallenDistance(0, -40) == 20, "and within 40 along y");
    Check(FallenDistance(13, 12) == 19 && FallenDistance(26, 26) == 19, "an even diagonal counts as y");
}

void Gloam() {
    g_gloam = [](Game*, Unit*, Context* c) noexcept { Log("d2r", c->contact); };
    Monster m(1, true);
    m.Run(GloamThink, {}, "d2r1", "a Gloam that did not just appear keeps D2R's think");
    m.c.Memory(0) = 2;
    m.Run(GloamThink, {}, "d2r0", "one that appeared from afar shoots at a target now beside it");
    Check(m.c.contact == 1, "the context is left as it was");
    m.c.contact = 0;
    m.c.Memory(0) = 3;
    m.Aip(1, 40);
    m.Run(GloamThink, {40}, "d2r1", "one that appeared beside its target strikes though it walked off");
    m.Run(GloamThink, {39}, "d2r0", "or shoots on aip1");
    Check(m.c.Memory(0) == 2, "D2R's think shoots without a roll in that state");
    m.c.Memory(0) = 1;
    m.Run(GloamThink, {}, "d2r0", "flying ones are D2R's again");
}

void CorruptArcher() {
    Check(ArcherSteps[0].bytes[2] == 9 && ArcherSteps[1].bytes[2] == 9, "both steps are 9");
    Check(ArcherSteps[0].expected[4] == 0xba && ArcherSteps[1].expected[4] == 0xa8, "in place of aip8 and aip5");
}

void Diablo() {
    const auto& p = DiabloWaits[0];
    Check(p.bytes[0] == 0xbe && p.bytes[1] == 10, "Diablo waits 10");
    Check(p.bytes[5] == 0xeb && p.rva + 7 + p.bytes[6] == 0x5c9453, "and the jump lands on the idle call");
}

}  // namespace

int main() {
    Record();
    Mephisto();
    OblivionKnight();
    FetishShaman();
    Pet();
    Bat();
    SandRaider();
    FallenShaman();
    PantherWoman();
    ClawViper();
    Vampire();
    Fetish();
    Brute();
    ThornHulk();
    Blunderbore();
    MaggotYoung();
    Spider();
    Vulture();
    GreaterMummy();
    Zealot();
    MaggotQueen();
    WaterWatcher();
    SkeletonMage();
    PantherJavelin();
    FingerMage();
    Frog();
    Regurgitator();
    ZakarumPriest();
    HighCouncil();
    Summoner();
    ArrowTrap();
    EvilHole();
    Fallen();
    Gloam();
    CorruptArcher();
    Diablo();
    return g_failed;
}
