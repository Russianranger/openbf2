#pragma once

namespace dice { namespace hfe {
// [CHOSEN] Narrow B2BF #133 to the actual local AI dispatch. A network sender
// with low byte 255 cannot use an empty commander slot. Scans and vehicle drops
// keep their previous authorization, as do requests after a human takes command.
inline bool acceptsCommanderRequest(int commander, int connection, bool aiAsset)
{
#if !DEDICATED
    if (aiAsset && commander == -1 && connection == -1)
        return true;
#endif
    return commander == static_cast<unsigned char>(connection);
}
} }
