# Upstream hosted-play integration

This port adopts reviewed kr4uzi/OpenBF2 changes selectively while preserving
Thor's Android launch flow, shared plugin interfaces and offline-career integration.

| Upstream commit | Behavior |
| --- | --- |
| `ba753e4b` and `1eb842a1` | Reject missing control-point IDs and remove invalid strategic areas. |
| `72fcb9be` | Deliver squad requests to active AI and the local or remote leader's HUD. |
| `0f40c111` (commander-manager portion) | Notify AI when a human applies, accepts or resigns command. |
| `7808f10f` and `d9260b20` | Count host/bot radio messages once; preserve the image's timer precision. |
| `24376672` (Python end-of-round portion) | Deliver round data locally after broadcasting it to connected players. |
| `0f9e1e30` (end-of-round portion) | Register and operate the original end-of-round movie class. |

Commit links use `https://github.com/kr4uzi/OpenBF2/commit/<commit>`.
The companion unused `LoadGameLogic` and unrelated changes in those commits are
not included.

## Thor 0.1.7

| Source | Integration |
| --- | --- |
| [B2BF #133](https://github.com/B2BF/OpenBF2/pull/133) | Allow local AI artillery, UAV and supply requests when the commander seat is empty and the engine sender is exactly -1. Retain the human commander check for other senders, scans, vehicle drops and dedicated servers. |
| [B2BF #131](https://github.com/B2BF/OpenBF2/pull/131) | Use a level's Strategies.ai when present. Otherwise use both default strategy scripts. |
| [B2BF #114](https://github.com/B2BF/OpenBF2/pull/114) | Report current commander asset health divided by maximum health. |
| [B2BF #136](https://github.com/B2BF/OpenBF2/pull/136) | Adapt the navigation checks to Android. Validate infantry file headers during map discovery and check version 5 cluster storage and polygon bounds before publishing the graph. Preserve the existing invalid-island fallback. |
| [kr4uzi #93](https://github.com/kr4uzi/OpenBF2/pull/93) | Correct outer terrain tile edges, lateral tree and pole contacts, vehicle category names and gear bounds. Retain the current action after input trimming and pass both weapon objects to Python. |
| [kr4uzi #107](https://github.com/kr4uzi/OpenBF2/pull/107) | Adopt the gameplay initialization fixes for scoring, spawn state, weapons, damage, vehicles and replicated state. |
| [kr4uzi #85](https://github.com/kr4uzi/OpenBF2/pull/85) and [#94](https://github.com/kr4uzi/OpenBF2/pull/94) | Close combat-area shapes before Flash rasterization and correct the compass wrap and snap argument order. |

The local commander exception leaves asset availability, team ownership and
cooldowns in the existing managers. It does not schedule additional strikes.
The launcher still limits offline play to one human and 63 bots.

To test the terrain, input and Python changes against an extracted APK, run

```sh
python3 Code/Tests/android_apk_runtime/client_regressions.py \
  --source "$PWD" --ndk "$ANDROID_NDK_HOME" --libraries /path/to/arm64-v8a \
  --out /tmp/bf2-client-tests --runner /path/to/android-bionic-runner
```

The three fixtures are from kr4uzi commit `844706d2`. The helper links
them to the extracted engine and embedded Python libraries.

## Existing hosted-play contracts

The engine and AIDLL must be rebuilt together for the changed control-point result
semantics. The native `IMenuLogic::handleInput` bool signature remains unchanged;
the new class adapts to that existing contract and preserves virtual ordering.
End-of-round movies use Thor's existing centered 4:3 viewport, including resize.
No main-menu launch or Singleplayer start/back logic is replaced.

Local delivery preserves the Python result, remote data block, ticket-history
snapshot and configured delay. The current Swiff host parses the data and schedules
the existing round-screen event; the new class makes its factory available.
Dedicated builds contain neither that class nor the local Swiff delivery branch.
These presentation changes do not implement offline progression or unlock policy.

Direct launcher deployments continue using the native loading screen. Their
`ModuleGame` bypass now allows the existing enable/disable/cancel round-menu
events (ECMenu 9, 10 and 5); previously it dropped the results event together with
loading events. The normal results event constructs `BetweenRoundsLogic` and
loads `endOfRound.swf`; the separate `EndOfRoundLogic` factory also supports the
existing explicit activation/restart path. Closing either round menu releases its
cursor and reacquires the gameplay mouse. Android's existing per-frame pointer
selection still respects the HUD's pointer state after the menu is removed.

After continuing from the debrief, the existing game menu key can open the original
main menu and its BFHQ tab. Android direct deployments now allow that explicit
menu request when a game exists, even though startup `GSMenu` is false. They retain
the normal chat, HUD-mode and recent-menu timing gates and do not open a menu
automatically during startup. The stock debrief itself has no BFHQ button. Its
Continue action resumes the game; the original main menu provides Disconnect and
BFHQ. The stock disconnect page waits for the game to stop before returning to its
previous page.

## Focused checks

Use a native POSIX host with GCC and Python3; each output directory is disposable
test data, and no game assets are required:

```sh
python3 Code/Tests/end_of_round_runtime.py --output out/checks/end-of-round
python3 Code/Tests/hosted_end_of_round_data.py --output out/checks/end-of-round-data
python3 Code/Tests/direct_menu_input.py --output out/checks/direct-menu-input
python3 Code/Tests/commander_requests_runtime.py out/checks/commander-requests
python3 Code/Tests/radio_spam_runtime.py out/checks/radio-spam
```

The root native Linux CMake build also provides `bf2_hosted_play_checks`, including
the paired map-guard check. Cross builds omit these host-executed targets. The
Python runners accept `--cxx` and `--runner` for explicit cross-compiler/emulator
execution; the menu, commander and radio checks also accept `--nm`.

The menu fixture compiles both actual round classes, module registry and ClassManager with
real headers. Unused dependencies abort if called. It checks factory identity,
partial initialization, reference ownership, frame dispatch, pointer/keyboard
input, cancellation, resize and dedicated exclusion. It also dispatches real
enable/disable/cancel events in direct and native-menu sessions repeatedly,
checking mouse acquisition and cursor restoration. Its optional
`--registry-source` input supports a negative control using a previous dispatcher.
The data fixture extracts the
production Python-host method unchanged and supplies narrow service observers;
it checks data/history preservation and compile-time/runtime dedicated gates.
The direct-menu fixture likewise executes the complete production input-filter
body using real `GameInput` samples and observed collaborators. It checks explicit
menu input, boot/no-input exclusion, existing HUD/chat/timing gates, dedicated
exclusion and the unchanged native-menu path; `--platform posix` checks the
non-Android policy.

These are component checks. They do not replace an Android native build, a real
SWF-rendering check, or a complete hosted round with representative game data.
