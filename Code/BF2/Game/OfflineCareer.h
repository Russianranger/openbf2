#ifndef BF2_GAME_OFFLINECAREER_H
#define BF2_GAME_OFFLINECAREER_H

#include <cstddef>
#include <string>
#include <vector>

// [CHOSEN, not recovered] Android's private earned career, shared by the original
// BFHQ presentation and the local server. It never represents a GameSpy account.
namespace dice { namespace bf2 { namespace offlineCareer {
struct Award { int id, level, earnedAt; };
struct WeaponStats { int category, kills, deaths, seconds; };
struct Snapshot
{
    int score = 0, kills = 0, deaths = 0, rounds = 0, rank = 0, credits = 0;
    std::vector<int> unlocks;
    std::vector<Award> awards;
    std::vector<WeaponStats> weapons;
    std::string name;
};
bool decode(const int* values, std::size_t count, Snapshot& out);
#if defined(BF2_IMAGE_SWIFFPLAYER) && !defined(__ANDROID__)
// Desktop movie plugins have no Android application or JNI provider. Keep their
// existing host ABI and link inputs unchanged.
inline bool active() { return false; }
inline int profileId() { return 0; }
inline bool read(Snapshot&) { return false; }
inline void invalidate() {}
inline bool selectUnlock(int) { return false; }
#else
bool active();
int profileId();
bool read(Snapshot& out);
void invalidate();
bool selectUnlock(int id);
#endif
bool isBaseUnlock(int id);
} } }
#endif
