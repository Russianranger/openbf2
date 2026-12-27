"""Stage Android-only PR additions in the pinned external build directory."""
from pathlib import Path
import sys

game = Path(sys.argv[1]) / "Code/BF2/Game"


def replace(path, before, after):
    text = path.read_text()
    if text.count(after) == 1:
        return
    if text.count(before) != 1:
        raise RuntimeError(f"Review PR integration against the new upstream source in {path}")
    path.write_text(text.replace(before, after))


logic = game / "GameLogic/ServerGameLogic.cpp"
server = game / "GameServer/GameServer.cpp"
header = Path(__file__).with_name("ThorRound.h")
dest = logic.with_name(header.name)
if not dest.exists() or dest.read_bytes() != header.read_bytes():
    dest.write_bytes(header.read_bytes())
replace(logic, '#include "ServerGameLogic.h"', '''#include "ServerGameLogic.h"
#if defined(__ANDROID__) && defined(BF2_PROJECT_REALITY)
#include "ThorRound.h"
#endif''')

boundary = "    setGameStatus(GameStatus_EndGame, false, 0.0f);\n    killAllPlayers();"
replace(logic, boundary, r'''#if defined(__ANDROID__) && defined(BF2_PROJECT_REALITY)
    // [CHOSEN, not recovered] Capture the local scoreboard before end-of-round cleanup.
    const char* const receipts = std::getenv("THOR_PR_RESULTS");
    if (receipts && getGameStatus() == GameStatus_Playing && m_roundStartTick != ~0u &&
        world::playerManager && compareIgnoreCase(game->getCurrentMapGameMode(), "gpm_coop") == 0)
    {
        world::IPlayer* const local = world::playerManager->getLocalHumanPlayer();
        const world::PlayerScoreData* const score =
            local && !local->getIsAIPlayer() ? local->getScoreData() : nullptr;
        if (score && !thorpr::writeRound(receipts, game->getCurrentMapName(), game->getCurrentMapMaxPlayers(),
            local->getTeam(), winnerTeam, score->m_score, score->m_field04, score->m_field14,
            score->m_field10, WorldPref::getTickCount() - m_roundStartTick))
            std::fprintf(stderr, "[thor-pr] round skipped or receipt could not be written\n");
    }
#endif
''' + boundary)

# +loadLevel is still required at startup. The generated maplist already has its
# first entry with the selected layer. Inserting a layer-zero copy breaks rotation.
startup = '        if (!menu)\n        {\n            // Fold the requested level'
replace(server, startup, r'''#if defined(__ANDROID__) && defined(BF2_PROJECT_REALITY)
        // [CHOSEN, not recovered] Use the validated list from the PR activity in order.
        if (const char* expected = std::getenv("THOR_PR_MAP_COUNT"))
        {
            const MapList::Entry* first = mapList->getEntry(0);
            if (!first || mapList->getMapCount() != std::atoi(expected) ||
                compareIgnoreCase(first->name, level) != 0)
            {
                std::fprintf(stderr, "[thor-pr] selected rotation failed to load\n");
                bf2Engine->quitNextFrame();
                return false;
            }
            mapList->setCurrentMap(0, true);
        }
        else
#endif
''' + startup)
