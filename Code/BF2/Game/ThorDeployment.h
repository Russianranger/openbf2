// [CHOSEN] Optional offline Android deployment and activity sampling. No changes
// to server layouts, map data or network messages. See docs/android-thor/BOT-ROUTING.md.
#pragma once
#include "ThorCoop.h"
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <map>
#include <vector>

namespace thorcoop {
enum class Start { Default, WithPlayer, Immediate };

inline Start startPolicy()
{
    static const Start policy = [] {
        const char* value = std::getenv("THOR_BOT_START");
        if (!localHost() || !value || !value[0] || value[1]) return Start::Default;
        return value[0] == '1' ? Start::Immediate :
               value[0] == '0' ? Start::WithPlayer : Start::Default;
    }();
    return policy;
}

inline bool waitForPlayer(Start policy, bool original, bool started, bool bot)
{
    return policy == Start::Default ? original : policy == Start::WithPlayer && !started && bot;
}

struct DeploymentGroup {
    int id;
    unsigned objective;
    int members = 0, occupants = 0;
    float distance = 0;
};

// Called only after the stock game has selected a valid point. Respect explicit
// squad and vehicle assignments. Count successful, living deployments, so failed
// kit requests don't reserve a place and newly captured points can be filled.
template<class Player, class Players, class Groups, class Point>
Point* distribute(Player* bot, const Players& players, const Groups& groups, Point* original)
{
    const int team = bot->getTeam(), selected = bot->getSpawnGroup();
    auto from = groups.find(selected);
    if (!bot->getIsAIPlayer() || !original || original->getEnterOnSpawn() || original->getAIEnterOnSpawn() ||
        team <= 0 || from == groups.end() || !from->second || from->second->getSquad() > 0 ||
        selected <= 0 || selected > 191)
        return original;

    Player* human = nullptr;
    std::map<int, int> deployed;
    for (auto* p : players) {
        if (p == bot || p->getTeam() != team || !p->getIsAlive() || p->getIsManDown()) continue;
        if (p->getIsAIPlayer()) ++deployed[p->getSpawnGroup()];
        else human = p;
    }
    bool support = human != nullptr;
    if (support && human->getSquadId() > 0 && bot->getSquadId() != human->getSquadId()) {
        // Some co-op scripts never put an AI in the local player's squad.
        // Prefer actual squadmates whenever the roster contains them.
        for (auto* p : players)
            if (p->getIsAIPlayer() && p->getTeam() == team && p->getSquadId() == human->getSquadId()) {
                support = false;
                break;
            }
    }
    const int anchor = support ? human->getSpawnGroup() : 0;
    auto* body = support ? human->getVehicle() : nullptr;
    std::vector<DeploymentGroup> choices;
    std::map<unsigned, int> coverage;
    for (const auto& pair : groups) {
        auto* group = pair.second;
        // Static map points only. Dynamic squad-leader groups start at 192.
        if (!group || pair.first <= 0 || pair.first > 191 || group->getTeam() != team ||
            group->getOnlyForHuman() || !group->getActive(true)) continue;
        const int squad = group->getSquad();
        if (squad > 0 && (pair.first != anchor || squad != bot->getSquadId() || bot->getIsSquadLeader()))
            continue;
        // A vehicle-only pad can be the closest group or the least used one.
        // Don't keep choosing it and falling back to the same crowded flag.
        bool infantry = false;
        for (auto* point : group->getSpawnPoints()) {
            if (point && point->getActive(true, team) && !point->getEnterOnSpawn() && !point->getAIEnterOnSpawn()) {
                infantry = true;
                break;
            }
        }
        if (!infantry) continue;
        unsigned objective = group->getControlPointId();
        // Unlinked groups do not all belong to one giant objective.
        if (objective == ~0u) objective = 0x80000000u | unsigned(pair.first);
        const int occupants = deployed[pair.first];
        coverage[objective] += occupants;
        float distance = -1;
        if (body && pair.first != anchor) {
            const auto& here = body->getAbsolutePosition();
            const auto& there = group->getPos();
            const float dx = here.x - there.x, dz = here.z - there.z;
            distance = dx * dx + dz * dz;
        }
        choices.push_back({pair.first, objective, 0, occupants, distance});
    }
    DeploymentGroup *nearest = nullptr, *best = nullptr;
    for (auto& c : choices) {
        c.members = coverage[c.objective];
        if (support && (body || c.id == anchor) && (!nearest || c.distance < nearest->distance)) nearest = &c;
        if (!best || c.members < best->members ||
            (c.members == best->members && (c.occupants < best->occupants ||
             (c.occupants == best->occupants && c.id == selected)))) best = &c;
    }
    if (nearest && nearest->occupants < 3) best = nearest;
    if (!best || best->id == selected) return original;
    auto* point = groups.find(best->id)->second->getSpawnPoint(true);
    if (!point || point->getEnterOnSpawn() || point->getAIEnterOnSpawn()) return original;
    bot->setSpawnGroup(best->id);
    return point;
}

// The server owns all engine pointers. Publish counts in one atomic snapshot,
// never exposing players or vehicles to the Android UI thread.
class Activity {
    struct Position { float x, z; };
    std::map<int, Position> previous;
    unsigned last = 0, serial = 0;
    std::atomic<uint64_t> snapshot{0};
public:
    void reset()
    {
        previous.clear();
        last = 0;
        snapshot.store(0);
    }
    uint64_t read() const { return snapshot.load(); }

    template<class Players>
    void sample(const Players& players, unsigned tick, bool waiting)
    {
        if (read() && tick - last < 60) return; // two seconds at 30 simulation ticks/s
        if (tick < last || tick - last > 120) previous.clear();
        last = tick;
        std::map<int, Position> now;
        unsigned total = 0, up = 0, moving = 0, still = 0;
        for (auto* p : players) {
            if (!p->getIsAIPlayer()) continue;
            ++total;
            if (!p->getIsAlive() || p->getIsManDown()) continue;
            ++up;
            auto* vehicle = p->getVehicle();
            if (!vehicle) continue;
            const auto& v = vehicle->getAbsolutePosition();
            const int id = p->getId();
            now[id] = {v.x, v.z};
            auto before = previous.find(id);
            if (before == previous.end()) continue;
            const float dx = before->second.x - v.x, dz = before->second.z - v.z;
            if (dx*dx + dz*dz >= 1.0f) ++moving;
            else ++still;
        }
        previous.swap(now);
        if (total && serial % 10 == 0)
            std::fprintf(stderr, "[thor-bots] %u/%u deployed, %u moving, %u stationary, %u measuring, waiting=%d\n",
                         up, total, moving, still, up - moving - still, int(waiting));
        snapshot.store(total | (uint64_t(up) << 10) | (uint64_t(moving) << 20) |
                       (uint64_t(still) << 30) | (uint64_t(waiting) << 40) |
                       (uint64_t(++serial) << 41));
    }
};
} // namespace thorcoop
