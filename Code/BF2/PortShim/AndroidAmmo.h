#pragma once
// [CHOSEN, not recovered] Game-thread snapshot for the handheld ammo readout.
// Wire layout shared with AmmoReadout.java. A zero capacity means hidden.
// An empty magazine is a real zero. Spare magazines exclude the loaded one.
#include <cstdint>
namespace androidcontrols {
inline std::uint64_t ammoSnapshot(int rounds, int capacity, int mags, int maxMags,
                                  bool showClips, bool reloading) {
    if (capacity <= 0 || capacity > 65535 || rounds < 0 || rounds > 65535) return 0;
    std::uint64_t value = unsigned(rounds) | (std::uint64_t(capacity) << 16);
    if (showClips) {
        if (maxMags < 0) value |= 1ull << 49; // unlimited reserve
        else if (mags >= 0 && mags <= 65536) {
            value |= 1ull << 48;
            if (mags > 0) value |= std::uint64_t(mags - 1) << 32;
        }
    }
    if (reloading) value |= 1ull << 50;
    return value;
}
}
