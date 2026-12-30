// [TEMP] Exercise the production deployment policy and activity sampler with
// controlled rosters. No game data, network connection, or server required.
#include "../../BF2/Game/ThorDeployment.h"
#include <cassert>
#include <cstring>

namespace {
using namespace thorcoop;
struct Position { float x = 0, z = 0; };
struct Body {
    Position pos;
    const Position& getAbsolutePosition() { return pos; }
};
struct Point {
    bool vehicle = false;
    bool getEnterOnSpawn() { return vehicle; }
    bool getAIEnterOnSpawn() { return false; }
    bool getActive(bool ai, int) { return ai; }
};
struct Group {
    int team = 1, squad = -1;
    unsigned objective = 1;
    bool active = true, humanOnly = false, unavailable = false;
    Point point;
    Position pos;
    int getTeam() { return team; }
    int getSquad() { return squad; }
    bool getActive(bool ai) { return active && ai; }
    bool getOnlyForHuman() { return humanOnly; }
    unsigned getControlPointId() { return objective; }
    const Position& getPos() { return pos; }
    std::vector<Point*> getSpawnPoints() { return {&point}; }
    Point* getSpawnPoint(bool ai) { return ai && !unavailable ? &point : nullptr; }
};
struct Player {
    int id = 0, team = 1, group = 3, squad = 0;
    bool alive = false, down = false, bot = true, leader = false;
    Body body;
    int getId() { return id; }
    int getTeam() { return team; }
    int getSquadId() { return squad; }
    bool getIsSquadLeader() { return leader; }
    bool getIsAlive() { return alive; }
    bool getIsManDown() { return down; }
    bool getIsAIPlayer() { return bot; }
    int getSpawnGroup() { return group; }
    void setSpawnGroup(int value) { group = value; }
    Body* getVehicle() { return alive ? &body : nullptr; }
};

void roster()
{
    Group points[17];
    std::map<int, Group*> groups;
    for (int i : {3,4,5,10,12,13,14,15,16}) {
        groups[i] = &points[i];
        points[i].objective = i;
        points[i].pos.x = float(i);
    }
    points[4].objective = 3; // two groups at one objective
    points[10].humanOnly = true;
    points[12].team = 2;
    points[13].active = false;
    points[14].squad = 7;
    points[15].point.vehicle = true;
    groups[192] = &points[16]; // reserved dynamic group
    groups.erase(16);
    Player actors[64];
    std::vector<Player*> players;
    for (int i = 0; i < 64; ++i) {
        actors[i].id = i;
        players.push_back(&actors[i]);
        if (i > 32) {
            actors[i].team = 2;
            actors[i].group = 12;
        }
    }
    Player& local = actors[0];
    local.bot = false;
    local.group = 10;
    local.body.pos.x = 15;
    Activity activity;
    activity.sample(players, 300, true);
    assert((activity.read() & ((1ULL << 41) - 1)) == ((1ULL << 40) | 63));
    local.alive = true;
    int count[17] = {};
    for (int i = 1; i <= 63; ++i) {
        auto& bot = actors[i];
        Point* point = distribute(&bot, players, groups, &points[bot.group].point);
        assert(bot.group == 3 || bot.group == 4 || bot.group == 5 || bot.group == 12);
        assert(point == &points[bot.group].point);
        if (i <= 3) assert(bot.group == 5); // nearest legal infantry flag
        ++count[bot.group];
        bot.alive = true;
    }
    assert(count[12] == 31 && count[3] == 8 && count[4] == 8 && count[5] == 16);
    activity.sample(players, 359, false);
    assert(activity.read() & (1ULL << 40));
    activity.sample(players, 360, false);
    assert((activity.read() & ((1ULL << 41) - 1)) == ((63ULL << 10) | 63));
    for (int i = 1; i <= 62; ++i) actors[i].body.pos.x += 2;
    activity.sample(players, 420, false);
    assert((activity.read() & ((1ULL << 41) - 1)) == ((1ULL << 30) | (62ULL << 20) | (63ULL << 10) | 63));
    actors[1].down = true;
    actors[2].alive = false;
    activity.sample(players, 480, false);
    assert(((activity.read() >> 10) & 1023) == 61 && ((activity.read() >> 30) & 1023) == 61);
    actors[1].down = false;
    actors[2].alive = true;
    activity.sample(players, 540, false);
    assert(((activity.read() >> 30) & 1023) == 61); // two unmeasured arrivals
    activity.reset();
    assert(!activity.read());
    activity.sample(players, 1, false);
    assert(((activity.read() >> 20) & 0xfffff) == 0);

    for (int i = 1; i <= 63; ++i) actors[i].alive = false;
    local.squad = 2;
    points[10].humanOnly = false;
    actors[2].squad = 2;
    auto* fallback = &points[3].point;
    assert(distribute(&actors[1], players, groups, fallback) == fallback);
    assert(distribute(&actors[2], players, groups, fallback) == &points[10].point);
    assert(actors[2].group == 10);
    actors[2].group = 3;
    points[10].unavailable = true;
    assert(distribute(&actors[2], players, groups, fallback) == fallback);
    assert(actors[2].group == 3);
    points[10].unavailable = false;
    fallback->vehicle = true;
    assert(distribute(&actors[2], players, groups, fallback) == fallback);
    assert(distribute(&local, players, groups, &points[10].point) == &points[10].point);
    std::puts("63 bots: closest legal support, 16/16 by objective, 31 at sole opposing flag. Movement and reset passed.");
}
}

int main(int argc, char** argv)
{
    using namespace thorcoop;
    assert(argc == 2);
    setenv("THOR_BOT_START", "1", 1);
    setenv("THOR_BOT_ROUTING", "1", 1);
    if (!std::strcmp(argv[1], "bf2")) {
        setenv("BF2_PORT_LOCAL_COOP", "1", 1);
        setenv("THOR_BOT_START", "0", 1);
        assert(startPolicy() == Start::WithPlayer && assisted());
    } else if (!std::strcmp(argv[1], "pr")) {
        setenv("THOR_PR_MAP_COUNT", "2", 1);
        setenv("THOR_BOT_ROUTING", "0", 1);
        assert(startPolicy() == Start::Immediate && !assisted());
    } else {
        assert(startPolicy() == Start::Default && !assisted());
    }
    assert(waitForPlayer(Start::Default, true, false, true));
    assert(!waitForPlayer(Start::Default, false, false, true));
    assert(!waitForPlayer(Start::Immediate, true, false, true));
    assert(waitForPlayer(Start::WithPlayer, false, false, true));
    assert(!waitForPlayer(Start::WithPlayer, true, false, false));
    assert(!waitForPlayer(Start::WithPlayer, true, true, true));
    roster();
}
