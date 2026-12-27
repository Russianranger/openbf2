# Project Reality 1.9 on Thor

The 0.4.0 preview extends the local co-op client introduced in 0.2.0
alongside [Thor 0.1.9](THOR-019.md). These
Android choices are intentional [CHOSEN, not recovered]. They build on
[sami16kazah's Project Reality work](https://github.com/sami16kazah/open-bf2-android/blob/3a511adef3a0c11e5f3fc9bc5001d7f216fe828d/docs/project-reality.md)
and the discussions about
[the PR client](https://github.com/sami16kazah/open-bf2-android/issues/9),
[controls](https://github.com/sami16kazah/open-bf2-android/issues/1) and
[performance](https://github.com/sami16kazah/open-bf2-android/issues/12).
The game and mod files come from your own installation. No game data is
included in the APK.

## Play a round

1. Install the preview as an update. Keep the existing app and its private
   data. Android normally prevents installing an older build over version code 13.
2. Choose **Project Reality** in Deployment or Setup, then **Import PR or
   add maps**. You can use PR without importing BF2 first.
3. Choose the installed 1.9 folder containing `mods`, `python` and
   `pylib-2.7.12.zip`, or the folder holding `setup.exe` and its numbered
   `.bin` parts. The installed-folder route copies the mod and its maps.
   The installer route lets you select maps. Use trusted, complete files,
   as the engine runs the mod's scripts. Keep the app open during import.
   If interrupted, select the same source again. The originals are retained.
4. Choose a co-op map and layer. Start with 15 bots total, 50% skill, Low
   detail and 60 FPS. The display stays at native resolution. Try 30 FPS
   to reduce power use. [Bot routing](BOT-ROUTING.md) defaults to Assisted.
   Select Original to compare routes without changing skill or the rotation.
   The first load can take several minutes.
5. Choose a kit and spawn point. Start with a rifleman. Some PR kits
   require squad membership. Use either stick for the pointer and RT or A
   to select. D-pad Up opens spawn, Left opens squads. Tap B to toggle
   crouch or hold it for 400 ms to go prone. Tap B again to stand.
   Press Back twice within five seconds to leave. **Export game logs**
   includes the current and previous PR logs when present.

## Queue maps

The map and layer buttons select the first entry. Open **Map rotation → Add map**
to append layers. Select a row to start there, move it or remove it. The
launcher saves up to 16 entries in order. Missing layers drop out when you
rescan. The last map leads back to the first. **Rounds per map** applies
to every entry, from one to five rounds. **Round limit** accepts the
map's own limit or a preset from 10 to 90 minutes. Both the launcher
and game process validate the saved list before a local match starts.

## Vehicles and HUD

| Control | In a vehicle |
| --- | --- |
| D-pad Down | Switch to the next free seat reported in F1–F8. |
| X | Use smoke or flares when the seat supports them. Otherwise use reload. |
| Hold Y | Exit. A short tap, seat change or loss of focus cancels the hold. |
| RB | Cycle the vehicle's weapons. |
| Right stick | Control the turret or aircraft. |

Open **Vehicle and flight controls** to set turret and flight sensitivity,
invert pitch or change helicopter tilt assist. **Extra HUD** defaults to
vehicle information. It can also show the current magazine and spare
magazines for infantry, plus an estimated frame rate. Select **Off** to
hide the strip. Infantry sights hide the strip while zoomed. This setting
works independently of the touch controls.

**Detailed script logs** enables script diagnostics and helicopter input
traces for the next deployment. It stays off by default. The controller
skips hidden touch layout work, reuses stick calculations' buffers and
stops polling the native HUD on activity pause. These changes keep the
selected display resolution. Measure frame rate and heat on the device.

## PR service record

Complete a co-op round and return to the launcher. **Service record and
achievements** shows totals, the last eight rounds and progress towards
six local awards. You can also reach it from **Career → Project Reality
service record**. Finish a round, win, earn five teamwork points in one
round, score ten kills in one round, complete three different maps or
complete 25 rounds to earn the respective awards.

The local host records the human player's team and scoreboard before the
end-of-round cleanup. Each completed result is written to private storage
and renamed only after a successful flush. The launcher commits each ID
once to `app_reality/local-rounds.sqlite` before deleting the result file.
Leaving during play earns no credit for the unfinished round. Results from
older builds cannot be reconstructed. PR results are local to this app
installation and never grant BFHQ ranks, badges or weapon unlocks.

## Scope and limits

The preview hosts a rotation of installed co-op layers with internet hosting off.
This uses the engine's local server and can run without an internet
connection. It does not expose a browser for joining PR servers. The
player slot cap is 64 including the human, even on a 128 layer. The layer
determines the map layout. The engine balances bots between teams.
PR online services, voice chat and the Windows launcher UI are outside
the preview. PR has its own controller layout. Known upstream
limitations include some bot kit variants, tank fire control and thermal
sight effects.

The BF2 client, AI, Vulkan renderer and BFHQ stay on their existing
paths. The separate `:prgame` process loads the GLES client,
`libdice_py27.so` and `libpr_ai.so`. The SDL, audio and C++ runtime are
shared APK files. Each process has its own memory. PR stores imported
files in `ProjectReality`, writes AI overrides to the imported copy and
uses its own profiles, shader cache, touch preferences and logs.
The Android manifest retains the existing package name and signing
identity. No changes to the BF2 network protocol or career format are
required.

## Build and verification

Use the Thor wrapper on `android-thor-pr`. Its PR step can also run on a
Linux x86-64 host with the Thor SDK and NDK, SPIR-V headers, curl, patch,
Make, Perl, pkg-config, Python 3, CMake and Ninja. Use paths without spaces
and a dedicated work directory. Set `SPIRV_INCLUDE` to the directory
containing `unified1/spirv.h` if it differs from `/usr/include/spirv`.

```sh
bash android/reality/build.sh "$PWD/out/pr-work"
```

The build pins the donor at `3a511adef3a0c11e5f3fc9bc5001d7f216fe828d`
and its engine at `2445d0c0fa28432aa65a7d7a51b98e2c447bdb3a`.
It applies the GLES engine patch and `android/reality/native/prepare.py`
inside that work directory, compiles a
distinct AI plugin and stages the selected import, HUD and input sources
there. It excludes the donor launcher and online discovery UI. Reapply and
review the build recipe slices, Java adapter and controller patch if
changing either pin.

Pass `--reality "$PWD/out/pr-work/out/thor"` to the Thor APK packager,
the Android 13 `android/thor/tests/run_ticket_runtime.py` harness and
`Code/Tests/android_apk_runtime/verify.py` alongside their usual arguments.
The Java tests use synthetic filenames, map descriptions, AI scripts,
input events, HUD states and completed rounds. They exercise launcher
recreation and importing a result on resume. A separate Android ARM64
fixture tests the result writer used by the PR host.
The ARM64 test resolves the APK's real client, Python, audio, SDL and JNI
exports, then opens the AI plugin using the client's loader. It does not
initialize a round, open a socket or exercise the physical GPU.

For the first handheld test, queue two different co-op layers with one
round each and a 10-minute limit. Check spawn, squad selection, crew
status, seat switching and hold to exit. Let the first round finish.
Confirm the second layer starts, then leave mid-round. Open the PR
record twice and check for exactly one new result and the first award.
Check the original BF2 soldier in BFHQ. If a transition fails, use
**Export game logs** before starting another match. These gameplay
checks require installed files and a device.
