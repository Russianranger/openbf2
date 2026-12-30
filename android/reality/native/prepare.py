"""Stage Android-only PR additions in the pinned external build directory."""
from pathlib import Path
import re
import subprocess
import sys
import tempfile

game = Path(sys.argv[1]) / "Code/BF2/Game"
blocks = re.compile(r"^#if defined\(__ANDROID__\) // Thor co-op\n.*?^#endif\n", re.M | re.S)


def original_block(match):
    return match.group().partition("\n#else\n")[2].removesuffix("#endif\n")


if len(sys.argv) == 3 and sys.argv[2] == "--check-spawn-patch":
    # The bot hooks intersect the donor's diagnostic hunks. Reverse-check that
    # file in isolation with just our marked blocks removed, without dirtying
    # the build tree or forcing a recompile on every incremental build.
    path = Path("Code/BF2/Game/GameLogic/ServerGameLogic.cpp")
    engine = Path(sys.argv[1]).resolve()
    with tempfile.TemporaryDirectory() as tmp:
        copy = Path(tmp) / path
        copy.parent.mkdir(parents=True)
        copy.write_text(blocks.sub(original_block, (engine / path).read_text()))
        subprocess.run(["git", "apply", "--check", "--reverse", "--include=" + str(path),
                        engine.parent / "patches/0001-gles-native-device.patch"], cwd=tmp, check=True)
    sys.exit(0)


def replace(path, before, after):
    text = path.read_text()
    if text.count(after) == 1:
        return
    if text.count(before) != 1:
        raise RuntimeError(f"Review PR integration against the new upstream source in {path}")
    path.write_text(text.replace(before, after))


def stage_coop():
    """Bring only marked Android blocks into PR. Keep its engine and direct steering fallback intact."""
    base = Path(__file__).resolve().parents[3] / "Code/BF2"
    target = game.parent
    ai = Path("AI/AIDLL/AI")
    for relative in (Path("Game/ThorCoop.h"), Path("Game/ThorDeployment.h"), ai / "AIUtils/ThorGroundOrders.h"):
        content = (base / relative).read_bytes()
        output = target / relative
        if not output.exists() or output.read_bytes() != content:
            output.write_bytes(content)

    # A block with an #else replaces that exact stock text. Insert-only blocks
    # are anchored by the following line(s). Fail on missing or ambiguous text.
    for relative, count in (
        (Path("External/BFMeme/NamedObjectRegistry.cpp"), 5),
        (Path("External/BFMeme/NamedObjectRegistry.h"), 1),
        (Path("Game/GameLogic/ServerGameLogic.cpp"), 6),
        (Path("Game/Objects/Game/PlayerControlObject.cpp"), 2),
        (ai / "AIStrategicEntity/AIStrategicArea.cpp", 2),
        (ai / "AIBot/BotNavigation.cpp", 3),
        (ai / "AIPlanInterpreter/CommonControls.cpp", 2),
        (ai / "AIBotBehaviourPattern/BBPFire2d.cpp", 3),
        (ai / "AIBotBehaviourPattern/BBPFire2dDriver.cpp", 3),
        (ai / "AIBotBehaviourPattern/BBPFireInfantery.cpp", 2),
    ):
        source = (base / relative).read_text()
        changes = list(blocks.finditer(source))
        if len(changes) != count:
            raise RuntimeError(f"Recheck Android co-op hooks for {relative}")
        path = target / relative
        previous = path.read_text()
        updated = blocks.sub(original_block, previous)
        for change in changes:
            code = change.group()
            if "\n#else\n" in code:
                anchor = original_block(change)
            else:
                rest = source[change.end():].splitlines(keepends=True)
                anchor = rest[0]
                for line in rest[1:4]:
                    if source.count(anchor) == 1:
                        break
                    anchor += line
                if source.count(anchor) != 1:
                    raise RuntimeError(f"Ambiguous Android co-op hook in {relative}")
                code += anchor
            if updated.count(anchor) != 1:
                raise RuntimeError(f"Review PR integration against the new upstream source in {path}")
            updated = updated.replace(anchor, code)
        if previous != updated:
            path.write_text(updated)


stage_coop()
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
