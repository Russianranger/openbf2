#pragma once

#include <cstring>

// [CHOSEN, not recovered] Android launcher policy. Keep input out of .con
// strings until it has passed the same bounds as the game server.
namespace androidlaunch {
inline bool parse(const char* value, int& result)
{
    if (!value || !*value) return false;
    int n = 0;
    for (const char* p = value; *p; ++p)
    {
        if (*p < '0' || *p > '9' || p - value >= 3) return false;
        n = n * 10 + (*p - '0');
    }
    result = n;
    return true;
}

inline bool frameLimit(const char* value, int& rate)
{
    int n = 0;
    if (!parse(value, n) || (n != 0 && n != 30 && n != 45 && n != 60 && n != 90 && n != 120))
        return false;
    rate = n;
    return true;
}

inline bool botSkill(const char* value, int& skill)
{
    int n = 0;
    if (!parse(value, n) || n < 10 || n > 100) return false;
    skill = n;
    return true;
}
}
