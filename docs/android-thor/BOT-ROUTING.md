# Offline bot routing on Android

In the BF2 or Project Reality deployment screen, select **Bot routing** to toggle between **Assisted** (default) and **Original**. Each launcher remembers its own choice. It takes effect on the next launch. Keep skill, team sizes and map layer the same when comparing runs.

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

The wrapper's [AI test guide](https://github.com/Russianranger/openbf2/blob/android-thor-pr/android/aidll/THOR-TESTS.md) covers both ARM64 builds. The synthetic fixture uses real map lookups and supplies test positions and inputs. It does not simulate a match. The Android launcher tests cover default and saved choices, and the APK verifier checks both plugins for the routing switch.

For a handheld comparison, use the same layer, skill and bot counts in each mode. Watch a crowded flag in Strike at Karkand and a crossing or vehicle queue in Gulf of Oman. Compare vehicles waiting behind troops, backing away from walls and following targets across water. In PR, repeat on a co-op layer with vehicles and let the rotation advance. If a unit gets stuck, note the mode, map, layer, flag, vehicle and direction of travel. Export game logs before the next launch.
