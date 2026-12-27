// [CHOSEN, not recovered] Thor keeps one local match per Android game process.
// See docs/android-thor/BOT-ROUTING.md and B2BF/OpenBF2 issues 71, 135 and 137.
#pragma once
#include <cstdlib>

namespace thorcoop {
inline bool localHost()
{
    const char* local = std::getenv("BF2_PORT_LOCAL_COOP");
    return (local && local[0] == '1' && !local[1]) || std::getenv("THOR_PR_MAP_COUNT") != nullptr;
}

inline bool assisted()
{
    static const bool active = [] {
        const char* selected = std::getenv("THOR_BOT_ROUTING");
        return selected && selected[0] == '1' && !selected[1] && localHost();
    }();
    return active;
}

// The first actual occupant can claim an empty vehicle with a different template
// team in co-op. Keep the existing check between two occupied seats.
inline bool seatConflict(int team, int occupantTeam, int occupied)
{
    return team > 0 && team != occupantTeam && (occupied != 0 || !localHost());
}
}
