// [CHOSEN, not recovered] Android PR co-op only. No network, profile or BFHQ writes.
#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <string>
#include <unistd.h>

namespace thorpr {
// Called once on the host thread at the same boundary that posts the end-of-round event.
// A separate, immutable local receipt survives a process exit before the launcher resumes.
inline bool writeRound(const char* prefix, const std::string& map, int layer,
                       int team, unsigned winner, int score, int teamwork, int kills, int deaths,
                       unsigned elapsedTicks)
{
    if (!prefix || !*prefix || map.empty() || map.size() > 128 || layer < 1 || layer > 128 ||
        team < 1 || team > 2 || winner > 2 || kills < 0 || deaths < 0 || elapsedTicks < 30 ||
        map.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_.-")
            != std::string::npos)
        return false;
    static unsigned sequence = 0;
    const std::string path = std::string(prefix) + "-" + std::to_string(++sequence) + ".round";
    const std::string tmp = path + ".part";
    std::FILE* out = std::fopen(tmp.c_str(), "w");
    if (!out) return false;
    const bool written = std::fprintf(out, "PR1\t%lld\t%s\t%d\t%d\t%u\t%d\t%d\t%d\t%d\t%u\n",
        static_cast<long long>(std::time(nullptr)), map.c_str(), layer, team, winner, score, teamwork,
        kills, deaths, elapsedTicks / 30u) > 0 && std::fflush(out) == 0 && ::fsync(::fileno(out)) == 0;
    if (std::fclose(out) != 0 || !written || std::rename(tmp.c_str(), path.c_str()) != 0) {
        std::remove(tmp.c_str());
        return false;
    }
    return true;
}
}
