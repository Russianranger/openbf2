# Offline bot routing on Android

In the BF2 or Project Reality deployment screen, select **Bot routing** to toggle between **Assisted** (default) and **Original**. Each launcher remembers its own choice. It takes effect on the next launch. Keep skill, team sizes and map layer the same when comparing runs.

## Deployment in 0.4.1

Both offline launchers save **Bot start** and **Bot activity** separately from routing and difficulty. These settings apply on the next deployment.

- **Wait for me** is the default. The first bot wave waits until your soldier spawns successfully. A rejected kit or an unavailable point leaves the wave on hold.
- **Immediate** releases bots at the first eligible spawn opportunity. The match can begin and tickets can change while you are choosing a kit. The round state, team, kit, ticket and spawn checks still apply.
- **Bot activity** defaults to **On**. The top strip shows deployed bots out of the AI roster, with moving and stationary counts across both teams. It works with touch controls hidden. Turn it off in Deployment for a clear HUD.

The server samples positions every 60 simulation ticks, about two seconds at normal speed. Moving means at least one metre of net horizontal displacement, including vehicle travel. A bot can be stationary while defending, aiming or turning. Dead and downed bots are excluded from the deployed count. Bots without two position samples are excluded from both movement counts. The strip hides when a round ends or updates stop.

With **Assisted**, the server starts with the AI's valid infantry spawn. It favors up to three friendly deployments in your group or the closest permitted infantry group. Your squad has priority when it includes bots. Otherwise teammates can fill in. Other deployments favor the friendly objective with the fewest live bot deployments, then its least used group. Ties favor the AI's original choice. Separate groups serving one objective share its count. Ownership and availability are checked again for each deployment.

A human-only point stays human-only. Existing squad reservations, automatic vehicle entries and scripted transforms keep their original behavior. One available group can still receive the entire team. **Original** keeps the upstream choice of spawn groups. Neither mode adds new spawn points or navigation data.

## Scope

[CHOSEN, not recovered] These are optional local co-op changes in the Thor fork. See [the discussion of optional changes](https://github.com/B2BF/OpenBF2/issues/71), [orders outside navigation coverage](https://github.com/B2BF/OpenBF2/issues/137), [vehicle team mismatches](https://github.com/B2BF/OpenBF2/issues/135) and [larger Android layouts](https://github.com/sami16kazah/open-bf2-android/issues/5).

- The BF2 launcher only requests assistance for **Deploy** on a bot-capable layout. The BF2 menu, zero-bot solo layouts and LAN launches leave it off. PR uses its own co-op activity. The game process sets `THOR_BOT_ROUTING=1` for Assisted and `0` for Original. Native code also requires `BF2_PORT_LOCAL_COOP=1` or the PR launcher's `THOR_PR_MAP_COUNT`. The selection is fixed for the life of that process, including PR rotations.
- Both settings include a local vehicle stability fix in `PlayerControlObject::updateTeam`. The first occupied seat determines the vehicle team even when the empty vehicle had a different template team. The existing mismatch check between actual occupants remains. This does not grant permission to enter a locked vehicle.
- The shared logic is in `Game/ThorCoop.h` and `AI/AIDLL/AI/AIUtils/ThorGroundOrders.h` under `Code/BF2`. The Android PR build copies these headers and only the marked Android hooks into its pinned build tree. It preserves PR's other navigation changes, including its separate handling of invalid island hints. The native classes keep their existing fields and virtual methods.

## What Assisted changes

- **Capturing a flag.** A unit on a valid polygon already within the inner 80% of the capture radius can stay put. The strategic area first tries eight dispersed positions, then the near side, flanks and far side at 75% and 40% radius, then the center. Candidates must be on the unit's own navigation island for its equipment, with a valid polygon and allowed material. If no candidate qualifies, the original order logic still gets a chance.
- **Moving to fire.** Vehicle firing plans retain a moving target on the same island. For a disconnected target they sample back toward the vehicle, keeping a position on its own island. An infantry indirect-fire plan that has to move searches within its weapon's range of the existing impact reference. An unsuccessful search supplies no substitute firing point.
- **Blocked paths.** Reverse and left-turn inputs count as effort. With forward or reverse throttle above 0.1 in magnitude and displacement within 0.5 m of the existing progress reference, the stuck response can fire after 4 seconds on foot or 7 seconds in a vehicle. A retry restarts the timer. Turning alone cannot trigger the shorter timeout. The existing 10 and 20 second tests still apply otherwise.
- **Friendly traffic.** Cars and tanks use their existing obstacle list and projected lane. Above 2 m/s, a friendly directly ahead within 15 m can lower the speed limit, including a soldier who previously only prompted a horn. The limit allows 1.25 seconds of closing time plus 1.5 m clearance. Stricter braking wins. This does not add a new scan, change reverse controls or override the existing maneuver for bypassing obstacles.

The original pathfinder still decides whether a full route exists. The same island is a useful filter, never a guarantee of a clear path. Unmapped or disconnected map areas can still strand bots. No new navigation meshes, weapons, accuracy bonuses or game data are included.

## Verification

The APK verifier runs the production deployment policy on a controlled 63-bot roster. It checks a human-only spawn near a vehicle pad, a squad with a bot, two friendly objectives with three groups, a single opposing flag, movement, casualties and a new round. Both packaged clients also run a registry teardown test covering callback order, failure propagation and 65,536 siblings on a 256 KiB stack.

For a device comparison, launch the same PR co-op layer twice. Wait at the kit screen with **Wait for me** first, then repeat with **Immediate**. Watch the deployed count before and after spawning, change seats, finish or leave the round, and start another map. Compare the PR spawn group log with **Original** on the same layer. The Android log records the selected options under `ThorBots`. When activity is enabled the native log includes periodic `[thor-bots]` counts.

The wrapper's [AI test guide](https://github.com/Russianranger/openbf2/blob/android-thor-pr/android/aidll/THOR-TESTS.md) covers both ARM64 builds. The synthetic fixture uses real map lookups and supplies test positions and inputs. It does not simulate a match. The Android launcher tests cover default and saved choices, and the APK verifier checks both plugins for the routing switch.

For a handheld comparison, use the same layer, skill and bot counts in each mode. Watch a crowded flag in Strike at Karkand and a crossing or vehicle queue in Gulf of Oman. Compare vehicles waiting behind troops, backing away from walls and following targets across water. In PR, repeat on a co-op layer with vehicles and let the rotation advance. If a unit gets stuck, note the mode, map, layer, flag, vehicle and direction of travel. Export game logs before the next launch.
