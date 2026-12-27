# Project Reality 1.9 on Thor

The 0.2.0 preview adds local co-op to [Thor 0.1.9](THOR-019.md). These
Android choices are intentional [CHOSEN, not recovered]. They build on
[sami16kazah's Project Reality work](https://github.com/sami16kazah/open-bf2-android/blob/3a511adef3a0c11e5f3fc9bc5001d7f216fe828d/docs/project-reality.md)
and [the project discussion](https://github.com/sami16kazah/open-bf2-android/issues/9).
The game and mod files come from your own installation. No game data is
included in the APK.

## Play a round

1. Install the preview as an update. Keep the existing app and its private
   data. Android normally prevents installing 0.1.9 over this newer version.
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
   to reduce power use. The first load can take several minutes.
5. Choose a kit and spawn point. Start with a rifleman. Some PR kits
   require squad membership. Use either stick for the pointer and RT or A
   to select. D-pad Up opens spawn, Left opens squads. Tap B to toggle
   crouch or hold it for 400 ms to go prone. Tap B again to stand.
   Press Back twice within five seconds to leave. **Export game logs**
   includes the current and previous PR logs when present.

## Scope and limits

The preview hosts a single selected co-op layer with internet hosting off.
This uses the engine's local server and can run without an internet
connection. It does not expose a browser for joining PR servers. The
player slot cap is 64 including the human, even on a 128 layer. The layer
determines the map layout. The engine balances bots between teams.
No PR online services, voice chat, PC launcher UI, BFHQ credits or PR
career are included. PR has its own controller layout. Known upstream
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
It applies the GLES engine patch inside that work directory, compiles a
distinct AI plugin and stages the selected import, HUD and input sources
there. It excludes the donor launcher and online discovery UI. Reapply and
review the build recipe slices, Java adapter and controller patch if
changing either pin.

Pass `--reality "$PWD/out/pr-work/out/thor"` to the Thor APK packager,
the Android 13 `android/thor/tests/run_ticket_runtime.py` harness and
`Code/Tests/android_apk_runtime/verify.py` alongside their usual arguments.
The Java tests use synthetic filenames, map descriptions and AI scripts.
The ARM64 test resolves the APK's real client, Python, audio, SDL and JNI
exports, then opens the AI plugin using the client's loader. It does not
initialize a round, open a socket or exercise the physical GPU.

On a handheld, check an offline launch, a spawn and a respawn, team
balance, a second map after returning to the launcher and a BF2 match
with the original soldier. Check for the PR log and confirm the original
BFHQ record still opens. These gameplay checks require installed files
and a device.
