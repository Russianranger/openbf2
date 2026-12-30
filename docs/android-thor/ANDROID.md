# OpenBF2 for the AYN Thor

The ARM64 preview combines the Android SDL/Vulkan client from mackillerGR with kr4uzi's Battlefield 2 1.50 bot implementation and an optional Project Reality 1.9 client based on sami16kazah's Android port. The package is `io.github.russianranger.openbf2`. Bring your own game files for the mode you want to play.

## Update an existing installation

Install 0.4.1 (version code 14) over the existing Thor build signed with the same key, including the 0.4.0 preview. Keep the app installed to preserve imported files and the private offline career database. Android normally blocks downgrades.

## Offline deployment in 0.4.1

Open **Deployment** in BF2 or Project Reality. Each launcher remembers its own settings.

| Setting | In the match |
| --- | --- |
| **Bot start · Wait for me** (default) | Bots wait for your first successful spawn. A rejected kit keeps the round on hold. |
| **Bot start · Immediate** | Bots can deploy while you choose a kit. Tickets can start changing before you spawn. |
| **Bot routing · Assisted** | Squadmates get priority near your deployment. Other bots spread across available friendly objectives. Human-only points and vehicle assignments stay protected. |
| **Bot routing · Original** | Keep the original bot spawn selection and routing. |
| **Bot activity · On** (default) | A strip at the top shows how many bots are deployed, moving or stationary. It also tells you when bots are waiting for you. Switch it off here to hide it. |

The movement counters need two position samples, about two seconds apart. A stationary bot may be defending or aiming. A side with only one active bot spawn still uses that one point.

Both clients also handle long lists of menu objects during shutdown without adding a stack frame for every entry.

### 0.4.1 verification

The signed ARM64 APK is 92,989,555 bytes with SHA-256 `f2ace52ec219dd4ee27b70f9d86174392a66788b8878920f465a1bb2298c6df9`. The package and signing certificate match 0.4.0. [Engine source](https://github.com/Russianranger/openbf2/commit/98fabf616afe8f1e808fe8a5f44f1906eb017327)

All 71 distinct Android tests and 14 ARM64 checks passed. The 0.4.0 clients failed the long registry test on a 256 KiB stack. Each updated client completed three runs of 65,536 entries. The renderer passed 100 terrain cleanup cycles. The controlled 63-bot test exercised the selection policy with two friendly objectives and one opposing flag. The [device checklist](../../android/aidll/THOR-TESTS.md) covers the remaining live match, vehicle and map rotation checks.

## Bot routing in 0.4.0

In either deployment screen, select **Bot routing** to switch between **Assisted** and **Original**. Each launcher remembers its own selection. Assisted is the default for bot matches. It checks whether capture and firing positions are on the unit's navigation island, recognizes blocked reverse movement and slows cars and tanks for friendly traffic. The skill slider remains independent. Both modes include a fix for an empty vehicle whose default team differs from its first occupant.

See the [routing details and handheld comparison](https://github.com/Russianranger/openbf2/blob/android-engine-pr/docs/android-thor/BOT-ROUTING.md). This update relies on the map's existing navigation data.

### 0.4.0 preview verification

The signed test APK is 92,952,691 bytes with SHA-256 `a265b400f79974f5f85f224d1d8c0ba1e59fefd8a79abc7357eba38edc54692a`. The package and signing certificate match 0.3.0. Both native clients and both AI plugins were rebuilt. The renderer and Flash libraries were retained from 0.3.0.

The 21 controller tests, 32 Android launcher and career tests and all ten packaged ARM64 checks passed. The [AI fixtures](../../android/aidll/THOR-TESTS.md) exercised both sets of navigation objects under ARM64 emulation. Live traffic, full rounds and performance at 64 players still need a handheld test with installed game data.

## Play Project Reality

Open **Deployment → Project Reality → Import PR or add maps**. Choose your installed PR 1.9 folder or the folder containing the complete multipart installer. Select a co-op map and layer and deploy. Start with 15 bots and 50% skill. PR uses separate profiles and does not award BFHQ progress. See the [PR controller and testing guide](https://github.com/Russianranger/openbf2/blob/android-engine-pr/docs/android-thor/REALITY.md).

In the 0.3.0 preview, **Map rotation** saves up to 16 co-op layers. Set rounds per map and an optional time limit before deploying. In a vehicle, press D-pad Down to switch seats, X for smoke or flares when available and hold Y to exit. **Vehicle and flight controls** and **Extra HUD** adjust the controls and information strip independently of touch visibility.

After a completed round, open **Career → Project Reality service record** for the latest results, lifetime statistics and six local achievements. The PR host records only finished rounds. For a short device test, queue two layers with a ten-minute limit and leave after the second one loads. Check that the first result appears once and your BF2 record stays the same.

### 0.3.0 preview verification

The test APK is 92,936,307 bytes with SHA-256 `ccd2c8d75ace6bded130c62864f177a92009970f4187d2efef69302430d6d4be`. This build reuses the 16 BF2 and shared native libraries from the signed 0.2.0 preview, rebuilds the three PR libraries, and packages both clients with the same signing identity.

The 21 controller tests and 31 Android launcher, career and deployment tests passed. All ten ARM64 checks passed, including loading the packaged PR client and AI plugin and testing the result writer with synthetic scores. Live co-op, automatic map changes, PR scoring and thermal performance still need a handheld test with installed PR files.

## Play an offline round

1. Open **Setup** to choose your player name. On a first installation, choose **Import Battlefield 2 installation** and select the folder containing `mods/bf2`, `python` and `pylib-2.3.4.zip`. Existing imports appear automatically.
2. In **Deployment**, choose **Select map**, then **Map size**. Each entry identifies the installed layout and whether it supports bots. Choose the two faction counts independently on a bot-supported layout. The default is eight per side, in addition to your soldier. **Solo exploration** opens an installed Conquest layout with zero bots. Your selected roster returns when you switch back to a bot-supported layout.
3. Under **Starting tickets**, set either faction to 1–9,999 or leave its field blank to use the map default. **Set both from team 1** copies the first value to both factions. **Map defaults** clears both values for this map. The launcher remembers each map separately across its sizes, including imported layouts. Changes apply to the next offline deployment.
4. Set **Bot skill** for both sides (10–100%, initially 50%). **Setup → Frame limit** takes effect at the next launch and defaults to 60 FPS. Choose **Deploy**. At the team, kit and spawn screens, move the right stick and click with RT. On the squad or commander map, use LT for leader orders, RB to zoom and the left stick to pan. The game reads the music named in the map descriptor and fades it as gameplay starts.
5. Under **Controls → Controller bindings**, assign a Battlefield action to a button or key. You can also assign an action to a hold. With the default Xbox layout, tap B to crouch, hold B for prone, then tap B to stand. Crouch also toggles on the touchscreen. The launcher remembers your **Show touch controls** setting.
6. In a match, **D-pad Up** toggles spawn and kit selection. **D-pad Left** toggles your squad or commander panel. Both work while you wait to respawn. Move the right stick and press RT to select an item. If you already use those directions, your bindings take priority.
7. Tap the gear or hold Start to open the game options. During a match, **Spawn / kit selection** and **Squad / commander** are available here too, even with the touch controls hidden. **Return to game** closes the panel, **Export logs** opens the Android save dialog, and **Return to launcher** leaves the current match available. Use **Resume match** to return with updated controls. To switch maps, use **End current match**, confirm, then deploy again.
8. Finish a bot round to credit the local soldier. Open **BFHQ** in the Battlefield 2 main menu to review career progress and earned badges, or use **Career** in the launcher for a summary. You can also start an eligible Singleplayer match from **Deployment → Battlefield 2 main menu**.

The [controller guide](https://github.com/Russianranger/openbf2/blob/android-engine/docs/android-thor/CONTROLS.md) uses the logical button names from the Thor's Xbox mode. **LAN** hosts Conquest at the chosen map size or joins a compatible server. Joining may require a product key from your own installation.

## Build and sign

Use a Linux x86-64 host, Git, Python 3, Make, CMake, Ninja, JDK 17 or 21, Android SDK platform 35, build-tools 35.0.0, and NDK r28c. Set `JAVA_HOME`, `ANDROID_HOME` and `ANDROID_NDK_HOME`. The PR step also uses SPIR-V headers, Perl, curl, patch and pkg-config. Use a build path without spaces. The first build fetches the pinned engine and dependencies. Run from the repository root.

```sh
android/build_thor.sh \
  --keystore /private/keys/openbf2.p12 --alias openbf2-thor \
  --storepass /private/keys/store.pass --previous-apk /private/releases/OpenBF2-Thor-0.1.7-arm64.apk \
  --output out/OpenBF2-Thor-arm64.apk
```

The build checks out the pinned Android engine under `ports/android-engine`. It builds `libmain.so`, the AI plug-in, the Flash player, the renderer and GPU loader hooks from source. The Stage 3 bundle supplies the Android graphics backend, SDL, Python and audio support libraries. The packager verifies the APK signature, native ZIP alignment and compatibility with the previous APK when one is supplied.

## Original source baselines

| Input | Revision |
| --- | --- |
| Russianranger Thor design baseline | `4af39ef4157bc1566a32bbb4021ad2f2c3c8a239` |
| kr4uzi gameplay and bot engine | `02cc5ac818582689efe3452755f40e5f55edc2c7` |
| mackillerGR Stage 3.7 Android branch | `aefe0f802d9969fa03c0ebad9c9af742dc6231fd` |

## 0.1.8 test build for ammo, spawn and squad controls

The Android HUD shows the primary weapon’s loaded rounds, a fill bar and the number of spare magazines when applicable. The counter stays visible with touch controls hidden. It clears when the weapon has no visible ammunition count, when you die or enter a menu, and while you are down.

**Controller bindings** includes the spawn and kit selection action. Existing profiles receive the new defaults only on free directions and only for actions they have not already assigned. The update also corrects a D-pad axis error that sent Right when pressing Up.

The ARM64 terrain cleanup fix uses native tree links and stops at the map’s sentinel. With a 128 GiB guest address range, the old library reproduced the reported fault at `libRendDX9.so+0x241fdc` with return address `+0x241ff4`. The updated renderer completed 100 creation and cleanup cycles under the same conditions.

### Verification

The signed test APK is 50,349,970 bytes with SHA-256 `7bcde882a47fdbcf849b531ff9e3f71319480ad1e7e8b51fc04a61aff236ab47`. Package, original signing certificate, version increase, 16 KiB alignment and all 16 packaged native libraries were checked. [Engine revision](https://github.com/Russianranger/openbf2/commit/d72028a12843571c10f651e5a9bb3d425e2913b3)

The ARM64 tests exercised the packaged HUD filter through 16 spawn and squad transitions and passed 29 ammo, sight and optic checks. Android 13 UI tests covered controller profiles, the gear menu and ammo visibility. These tests use controlled input and weapon state. A live Thor round is still needed to check reloads, switching kits during respawn, joining a squad and exiting the map.

## 0.1.7 offline weapons and bot support

Install over your current Thor build. Keep the existing app installed to retain imported game data and your local soldier. The package uses the original signing certificate and [this pinned engine](https://github.com/Russianranger/openbf2/commit/e2ab7708c1c4502fd77427dadfe5c964ee530baf).

### Career

Finish an offline match, then open **BFHQ → Weapons** from the game menu. BFHQ shows kills, deaths, kill/death ratio and time held by weapon category. The favourite weapon uses the category held longest. **Career** in the launcher breaks these results down by individual weapon. History begins with matches on 0.1.7. Earlier rounds keep their recorded totals, ranks, awards and unlock purchases. The game leaves unmeasured accuracy blank or marked with a dash.

| New Basic badge | Required enemy bot kills in one completed round |
| --- | --- |
| Pistol | 5 using pistols |
| Knife | 7 using the knife |
| Explosive Ordnance | 5 combined using C4, claymores or anti-tank mines. Hand grenades do not count. |

The original seven kit badges and seven base unlock choices remain available. Quitting a round early discards its new results. LAN matches stay separate.

### Bot and engine changes

- When a human commander is absent, local AI can request UAV flights, artillery and supplies. Damage to commander assets uses the correct fraction of remaining health.
- Maps with their own strategy script use it in place of the two defaults. The importer checks infantry navigation headers. The engine checks cluster data before using it.
- The engine now handles outer terrain tiles, tree and pole contacts, gear limits, vehicle categories, trimmed inputs, weapon changes, map outlines and compass scrolling more consistently. It also initializes gameplay fields for damage, ammunition, scoring, spawning and vehicle state.
- Existing team counts, 63-bot limit, map sizes, tickets, gamepad bindings and offline progression remain in place. See the [upstream changes](https://github.com/Russianranger/openbf2/blob/android-engine/docs/upstream-hosted-play.md) and [local career format](https://github.com/Russianranger/openbf2/blob/android-engine/docs/android-offline-bfhq.md).

### Verification

The signed ARM64 package is 50,345,874 bytes. Its SHA-256 is `4287ca3bf23104f7ef89299e364895434f583c2f0c7ff036217f6d6dba7caf4c`. Package verification matched all 16 native libraries. The ARM64 Android runtime checks included 968 Flash callback checks with a test movie, 44 JNI and host checks, 22 terrain, input and weapon-change checks, and the embedded Python career script with controlled match events. The commander tests passed 511 client and 507 dedicated checks. The Android 13 test suite passed 16 tests including existing soldier migration, replay of a round receipt and explosive category totals.

The [AI tests and precision comparison](../../android/aidll/THOR-TESTS.md) cover navigation and the cost of one aiming calculation. A physical handheld playthrough with imported BF2 data is pending. To verify the update, check your old soldier first, finish a bot round with five pistol kills, then reopen BFHQ after restarting. Check for one Basic Pistol badge and the same cumulative kill count. In a 64-player game, let AI command first, then take command and check asset availability.

## 0.1.6 offline BFHQ

Choose **Deployment → Battlefield 2 main menu**, then use or create an offline Battlefield profile and open **BFHQ**. After a deployed round, select **Continue** at the debrief and open the game menu with Menu/Escape. If the menu still shows the active session, use **Disconnect** to reach BFHQ. Your soldier's score, kills, deaths, and completed rounds carry forward from 0.1.5, along with progress on the same nine-rank ladder. Badges count qualifying rounds played on 0.1.6.

- Finish a bot round to save its score and any new badges. An in-round medal notification marks reaching the threshold. The saved badge appears in BFHQ after round completion. Quitting an unfinished round discards its result.
- Earn the Basic Assault or Special Operations Combat Badge with five enemy bot kills using the corresponding kit in one round. Anti-Tank, Engineer, Medic, Support, and Sniper each require ten. Team kills and bot-on-bot kills do not count toward these badges.
- Each promotion from Lance Corporal (500 points) onward on this local ladder earns one choice among the seven base-game kit weapons. An existing soldier receives credit for qualifying ranks reached on the saved score. In BFHQ, select a stock kit weapon and confirm the unlock. At a subsequent deployment, cycle the weapon for that kit before spawning. A confirmed selection persists when the app closes.
- This release records basic kit badges. Veteran and expert badges, ribbons, medals, and categories such as lifetime vehicle time and accuracy are outside this ruleset. LAN, solo exploration, and third-party ranked servers do not contribute to this career.

The upstream integration restores local round-summary delivery and the original end-of-round movie, handles invalid AI control points on authored layouts, and restores squad requests, commander handoff, and radio message accounting. It also honors authored model detail distances and corrects ARM64 resource cleanup during shutdown.

The signed APK is 50,341,952 bytes with SHA-256 `ef043ca08d99070f2d4da00a8c953b7e4027689d637af569abb2119267a3ccee`. Its signing certificate matches 0.1.5. In a controlled test, its stock co-op scripts recorded a 162-point round with eight kills, one death, and the Basic Assault badge. Importing that round into a 350-point 0.1.5 career earned Lance Corporal at 512 points. The badge and purchased G3 survived reopening the database. The packaged ARM64 deployment code then assembled the G3 for both USMC and MEC Assault and retained it on redeployment. The original movie navigation and native Flash callbacks were checked separately. A full playthrough and visual inspection on the physical Thor are still pending. [Engine revision](https://github.com/Russianranger/openbf2/commit/1a3f4aeac06ee8fe591c2c7584a9dc34708d7c43)

## 0.1.5 offline starting tickets and launcher icon

The signed ARM64 update is 50,255,762 bytes with SHA-256 `4a85020ad21c473eb0cb7392d737a2f210cb1e083497dc3b3bbeb9941c1379d4`. The package and signing certificate match 0.1.4. All 16 packaged libraries passed payload and alignment checks. The APK’s own engine passed 40 starting-ticket and reset checks. The Android 13 launcher passed 12 deployment and ticket tests. [Engine revision](https://github.com/Russianranger/openbf2/commit/23432b974c345c902edfa260a0e70efe4d3f9cd4)

**Deployment → Starting tickets** uses each team’s selected count when a fresh offline round starts. This applies to bot matches and solo exploration. The existing game rules still handle flag bleed, deaths and end-of-round scoring. In the original co-op script, both teams’ 20% warning thresholds use the first team’s starting value, which can affect warning timing when the starting ticket counts differ. The launcher records the requested counts in the exported game log. The app icon now uses a red BF2 mark with a transparent background.

Headless Karkand tests used the original Battlefield 2 round scripts. On the imported 64-player co-op layout, Team 1 used its 100-ticket default and Team 2 started with the selected 234. A player death reduced Team 2 to 233. Timed bleed reduced Team 1 to 96. The next round and an explicit map restart both restored 100/234. Stock 16-player co-op also started and restarted at 456/789, at its original 100/110 defaults, and at the 1/9,999 limits.

The 0.1.4 Karkand test on the Thor loaded the imported co-op 64 layout with 32 and 31 bots configured. Its last sampled frame was 33,900. A native segmentation fault followed the presentation-suspended message. The original trace showed the crash reporter and signal trampoline. This update records the interrupted ARM64 instruction and return addresses before unwinding, so a future export can identify where the fault occurred.

That export also recorded 20 unsuccessful weapon and equipment texture lookups, shader compiler errors and three failed allocations for a debug graph vertex buffer. All 20 named textures have matching DDS files in the Battlefield 2 1.50 patch’s `mods/bf2/Objects_client.zip`. The export leaves open whether the Thor import contained these files and how the engine resolved their paths.

## 0.1.4 map sizes, vehicles and Singleplayer

The signed ARM64 update is 50,198,162 bytes with SHA-256 `c17dbf4c2451343a2391b1d1e3e07c336bfea95138e112779c4b3325abf79ece`. It uses the original 0.1.3 signing certificate and passed Android v3 signature verification and 16 KiB native ZIP alignment. This branch pins the [released Android engine](https://github.com/Russianranger/openbf2/commit/dd739a2e14c754f40d5bd43ce728d16c5a580c29).

Stock Battlefield 2 1.50 includes bot navigation and co-op placements for the 16-player versions of Karkand and Gulf of Oman. The stock 32- and 64-player Conquest versions can be explored alone. To play a larger layout with bots:

1. On a device with Internet access, download a pack with authored co-op maps, such as [Battlefield 2 – 64 Coop – 20 Year Anniversary v1.3](https://www.moddb.com/mods/battlefield-2-64-coop-20-year-anniversary/downloads/battlefield-2-64-coop-20-year-anniversary). Extract it and make its `Levels` folder available on the Thor.
2. Open **Setup → Import bot map pack**. Select the extracted pack folder containing `Levels`, or the `Levels` folder itself. The importer copies complete level archives and their map information into a separate location. Your base Battlefield installation is still required.
3. Open **Deployment → Select map → Map size**. Choose a size marked **Bots supported (map pack)**. The base game's layouts remain available. The importer supports self-contained map data using base BF2 assets. A mod requiring additional global objects or scripts may also need those dependencies.

The importer accepted all 22 maps in the published v1.3 pack (archive MD5 `65720fea72218852962463ffedb69d65`). In headless matches, all 16 bots moved on the 32-player Gulf of Oman and 64-player Karkand layouts alongside a local test soldier. With the imported pack mounted alongside stock, Gulf of Oman 64 ran with one local test soldier and eight bots per team. All 16 bots moved and one kill was recorded. Stock Karkand Singleplayer also spawned its selected three and five bots, and stock 64-player Conquest spawned the test soldier with no bots.

The stock map descriptors for Karkand, Gulf of Oman and Road to Jalalabad all request the MEC theme. Dalian Plant requests the China theme and Midnight Sun requests the US theme. The exported log identifies the requested map, the music resource and playback errors.

The first-run **Singleplayer** button now opens BF2's map selection screen. Select a map and press **Start**. **Deploy** in the Android launcher still starts the selected match directly. On foot, using a weapon's sights switches to the authored aim-down-sights HUD and hides the hip-fire reticle. The M4 optic dot, hit feedback and vehicle reticles are preserved.

The Android effect loader now uploads the complete vehicle lighting structure and all seven texture-coordinate matrices. In a software Vulkan test, the old shader drew 100,854 black Humvee pixels. The corrected shader lit 100,577 pixels across the same model silhouette. With the original M1A2 and T-90 meshes and textures, both animated UV phases matched the CPU reference at all four detail levels, including draws following stale texture transforms. Extracted APK libraries passed 20 aim-down-sights checks, 88 map-file and metadata checks, and 240 stock soldier-kit checks. Loading music tests used the original map descriptors, generated Ogg samples and the packaged audio engine to check track selection and fade. Physical rendering and full-match play with the new APK remain handset checks.

## 0.1.3 deployment and terrain

The 0.1.3 APK is 50,124,434 bytes. Its SHA-256 is `095d81a57f758b965e37bba9ceb09357dba961e5670fd37b756168a24da87dab`. The package passed APK v3 signing verification with the 0.1.2 certificate and 16 KiB ZIP alignment. The released [engine revision](https://github.com/Russianranger/openbf2/commit/a060521a026b9e7fe3e91a83de7bf47eefa5db72) is pinned in this branch.

The Thor owner confirmed that 0.1.2 corrected the weapon sights and soldier models. The new Karkand screenshots showed adjacent patches of textured ground and empty backdrop. The ARM64 terrain loader was reading the detailed tiles at a 400-byte stride while their native records occupy 416 bytes. The loader now uses the same native stride for the parent records and their children.

Against stock Battlefield 2 1.50 Operation Road Rage data, the old loader corrupted four child links and gave 49 of the 64 detailed tiles an empty draw count. The corrected ARM64 loader preserved all links and counts. In a software Vulkan render of four adjacent tiles through the stock terrain shader, all four rendered after the change. One of those four rendered before the fix. Physical Karkand rendering remains a device check.

The launcher uses the imported map's display name, preview and team names. The offline roster supports zero through 63 bots combined, reserving one player slot for the human. Deployment retains the map's 16-player placement layout. On Android 13, the actual launcher selected a second imported map, saved different counts for the two factions and opened the binding editor. Headless Karkand tests queried the live roster for 0/0, 0/5, 7/0, 3/5, 31/32 and 63/0 bots. The engine also honored the launcher when a test installation supplied conflicting AI population settings. The 63-bot capacity test did not measure handheld frame rate.

Direct-start games now ask the BF2 music player to fade the loading track on the first ready game frame. The stock audio library faded a test track over five seconds, kept an independent playing source at its original gain, and restarted the next round's music at normal volume.

The delivered controller bridge passed 124 native action-mapping checks. Android 13 tests covered button capture, tap/hold discrimination, remapping across the launcher and game processes, the gear touch target and returning to the same session. The final APK payloads matched those exercised by the runtime tests. The packaged AI completed a headless Karkand round and entered a second one. The existing 20-kit soldier-pose and material-state regressions also passed.

## 0.1.2 handheld fixes

The 0.1.2 ARM64 APK is 50,054,802 bytes, SHA-256 `758320d3a25f7292f7f01af951155c79d05db133a00037640d71c8fc4fc7f13c`. Android package identity, the 0.1.1 signing certificate, APK v3 verification and native 16 KiB ZIP alignment were checked against the final package. The [Android engine revision](https://github.com/Russianranger/openbf2/commit/c4a565fb0ef7e10f7bfb8f7a59a5ab95c7a7871e) supplies the game, renderer and input changes.

The previous build reached a live match on a physical AYN Thor. Device screenshots showed a black map load, a dark rectangle over the M4 sight, and equipment floating above a soldier. The renderer log identified the bundled Turnip driver at 1920×1080. This update retains that resolution.

| Area | Change and validation |
| --- | --- |
| Deployment, pause and Flash menus | SDL uses absolute mouse input when BF2 shows the pointer. The right stick moves a visible cursor and RT clicks. Returning to the game restores relative aiming. Android 13 input tests cover movement, a held trigger, mode changes and disconnects. |
| Android launcher and touch controls | The right stick and RT also work in the launcher, its map selector, the career dialog and the LAN browser. The launcher saves **Show touch controls** immediately. Turning it off hides the virtual buttons and leaves menu touch and the controller cursor available. |
| Map loading | Direct offline matches display the selected map’s imported artwork and available engine progress. The loader recognizes the DDS data inside stock `Info/loadmap.png` files. Independent decoding of a stock 512×512 file matched all pixels. The loading layer clears when the client reaches deployment or gameplay. |
| Weapon sights | The Android effects implementation now applies material blend and depth changes made after a rendering pass starts. A DXVK software-Vulkan test used the stock 1.50 M4 sight. The broken path exposed zero scene pixels. The corrected path exposed the same 37,315 scene pixels as an explicit blend-state override in a 256×256 test. |
| Soldier equipment | The ARM64 client now passes the live soldier bone array to the carried kit. The old x86 calling convention put an empty pointer in that argument on ARM64. Against the actual ARM64 renderer, all 20 stock US and MEC skinned kit variants followed the supplied pose. The test checked 167 bone matrices. |

The Thor log also recorded a Vulkan surface loss during frame presentation. The Android activity now stops new frame presentation when the surface becomes unavailable and resumes after SDL receives a valid surface. Physical background and foreground behavior still needs a Thor retest.

The extracted renderer and engine passed 23 menu, font and coordinate checks, and all 240 soldier attachment checks using 20 kit variants. Two startup and teardown cycles each registered and removed the 298 AI commands. Android 13 tests covered a saved touch setting, stick and trigger behavior, loading presentation, Android surface callbacks, and reopening the career database after a promotion. The physical Thor check below remains open.

For the handset check, launch Strike at Karkand in airplane mode. Look for the map art before deployment. Use the right stick and RT to choose a spawn point, aim through an M4 sight, and inspect a nearby soldier's helmet and kit. Logs can be exported from the launcher while touch controls are hidden.

## 0.1.1 changes

- Invalid navigation-island IDs now trigger an all-island search. Recycled firearms invalidate their AI handles. Retired weapon records remain alive while a bot plan holds them, and weapon-dependent actions stop when their target weapon disappears. [Eon64 AI fixes](https://github.com/eonflux7/openbf2-eon64/blob/main/docs/eon64/upstream-fixes.md)
- The Android renderer reads the native lightmap and vegetation fields using the ARM64 layout. The game registers the stock `rotateUV` property for vehicle tracks. [Android lighting fix](https://github.com/mackillerGR/OpenBF2/commit/f858672137ac4d6e60bf8f118202a095bf33a7ba) · [Track fix](https://github.com/kr4uzi/OpenBF2/commit/399de762c433d7d417734e38715707ace7ac0816)
- The Flash menus, font renderer and pointer use the same centered 4:3 viewport. The stock HUD and field of view support wide displays. [Menu and HUD update](https://github.com/kr4uzi/OpenBF2/pull/50)
- The shared ARM numeric routines use the upstream client arithmetic policy with signaling-NaN handling and retain the exact path for the AI and dedicated server. The existing Android decal code already uses direct float operations. [ARM arithmetic](https://github.com/kr4uzi/OpenBF2/pull/51)

## 0.1.1 validation

The signed ARM64 APK is 50,034,322 bytes, SHA-256 `9d97f398e7965ef2a2f2371e13e8cfb957789ca5629ead38d0e7869a07b2357e`. Its package name and signing certificate match the signed 0.1.0 APK. Version code 2, the v3 signature and 16 KiB native ZIP alignment passed verification. All 16 packaged libraries match the build outputs or pinned support bundle. The four rebuilt images use the Android engine at [f542e5ea](https://github.com/Russianranger/openbf2/commit/f542e5ea674a59b56b57b3dde378729dd6b295ee).

- **Offline bot match.** An ARM64 dedicated server loaded Strike at Karkand with the AI extracted from the signed APK. The process mapping matched its SHA-256. A test-only first-spawn override started eight bots per team. A five-ticket round ended and a second round entered play with all 16 bots. A separate run used the full ticket setting. The co-op game script recorded three bot-on-bot kills by two attackers, and team tickets changed from 100/110 to 100/105. Tracing confirmed that recycled firearms released their AI records. The same APK's engine and AI also registered and removed 298 AI console commands on each of two initialization cycles.
- **Menu and graphics code.** The extracted engine, renderer, Flash player, AI, audio and Python libraries loaded under Android 13 Bionic. All 23 UI checks passed, including glyph rasterization, renderer callbacks, menu-edge coordinates and release events in the widescreen margins. The fixtures run without a GPU.
- **Offline career.** The APK's ARM64 Python and career script processed a controlled human result through the original 1.50 scoring and co-op scripts. Repeated round-end notifications produced one receipt. A separate Android 13 native SQLite launcher test awarded Private First Class at 159 points, retained it after closing and reopening, and counted a replayed receipt only once.
- **Regression coverage.** The weapon-lifetime test passed 2,000 recycle cycles. The Android navigation test exercised empty and invalid islands, fallback polygon selection and material rejection. The armament test covered recycled and removed weapon slots. See the [AI tests](../../Code/Tests/aidll/recycling-regressions.md) and [numeric policy tests](../native-numeric-policy.md).

Physical Thor testing is still needed to verify a human can finish a full client match, the baked lighting and tank tracks look correct, and the controller feels right. Frame rate and thermals have not been measured. The existing nine-rank career tracks local score. Awards and weapon unlock progression remain future work.

## 0.1.0 validation

The signed v0.1.0 APK is 49,985,170 bytes. Its SHA-256 is `f5bdc2d222f8b8087b44ca3f9c495d83a8b41e045694c43cba990a980894ab3f`. The package identity, CRCs, APK v3 signature and native ZIP alignment passed verification. Its ARM64 engine, Python, AI, Flash menu, renderer and audio libraries loaded under Android 13 Bionic. The engine registered and removed all 298 AI console commands across two load/unload cycles.

An ARM64 dedicated server loaded EA's public 1.50 server data for Strike at Karkand with the AI library extracted from the signed APK. The process's mapped file confirmed the library actually loaded. Eight bots spawned on each team with a test-only override allowing the first spawn without a human. The scoreboard recorded a bot kill, the five-ticket round ended, and a second live round started with 16 bots. A longer server run also recorded movement, multiple kills, deaths, respawns and ticket changes. The Android client uses its own listen server for human play.

The packaged Python interpreter and career hook processed a controlled local human result through the original scoring and co-op scripts. In an Android 13 Robolectric test using native SQLite, the production launcher read the resulting receipt and displayed Private First Class, 159 points, one completed round, eight kills and one death. Closing and reopening the launcher retained the result. Replaying the same receipt left one database row. Separate tests excluded bots and remote players and exercised the folder picker and LAN browser buttons.

Physical Thor rendering, controls, LAN peer connectivity and a player completing a round with the full retail client remain to be verified. The 0.1.0 Stage 3 renderer could omit baked lighting on static objects. The first handheld check is a Karkand round in airplane mode followed by reopening **Offline career**. Version 0.1.0 implemented nine local score-based ranks. See the 0.1.6 section above for offline BFHQ support.
