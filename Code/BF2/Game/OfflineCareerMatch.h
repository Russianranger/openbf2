#pragma once
#include <cstdlib>
#include <cstring>

namespace dice { namespace hfe { namespace offline_career_match {
// Match authorization is separate from the menu's readable local career. Never
// infer it from profile ID or the presence of bots on a remote/LAN server.
inline bool enabled()
{
#if defined(__ANDROID__) || defined(BF2_OFFLINE_CAREER_TEST)
    const char* direct = std::getenv("BF2_PORT_LOCAL_COOP");
    const char* menu = std::getenv("BF2_PORT_OFFLINE_MATCH");
    return (direct && std::strcmp(direct, "1") == 0)
        || (menu && std::strcmp(menu, "1") == 0);
#else
    return false;
#endif
}
inline bool singleplayer(const char* mode)
{
    return mode && std::strlen(mode) == 3 && (mode[0] == 's' || mode[0] == 'S')
        && (mode[1] == 'p' || mode[1] == 'P')
        && mode[2] >= '1' && mode[2] <= '3' && mode[3] == 0;
}
inline void selectMenuMode(const char* mode, bool armed)
{
#if defined(__ANDROID__) || defined(BF2_OFFLINE_CAREER_TEST)
    unsetenv("BF2_PORT_LOCAL_COOP");
    if (armed && singleplayer(mode)) setenv("BF2_PORT_OFFLINE_MATCH", "1", 1);
    else unsetenv("BF2_PORT_OFFLINE_MATCH");
    if (singleplayer(mode)) unsetenv("BF2_PORT_CAREER_DISABLED");
    else setenv("BF2_PORT_CAREER_DISABLED", "1", 1);
#else
    (void)mode; (void)armed;
#endif
}
} } }
