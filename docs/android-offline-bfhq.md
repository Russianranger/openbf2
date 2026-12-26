# Offline career in the original BFHQ

This Android feature is an intentional local extension, not a reconstruction of
GameSpy's account service. The original imported BF2 menu movies remain unchanged.
The launcher arms one private device career for offline co-op and the local menu;
LAN joins, LAN hosts and real online profiles exclude it.

`Game/OfflineCareer.cpp` reads the app's SQLite-backed career through SDL's current
Activity and these Java methods:

| Method | Result |
| --- | --- |
| `offlineCareerActive()` | Whether this Activity was armed for offline career use |
| `offlineCareerSnapshot()` | Validated integer snapshot described below |
| `offlineCareerPlayerName()` | Local soldier display name |
| `offlineCareerSelectUnlock(int)` | Result of the authoritative SQLite purchase transaction |

Snapshot version 1 has nine header integers: version, score, kills, deaths,
completed rounds, retail rank ID, remaining unlock credits, owned unlock count,
award count. Owned IDs follow, then `(award ID, level, earned Unix seconds)` triples.
Version 2 retains those fields and adds a row count and up to 13 groups of
`(BFHQ weapon slot, kills, deaths, whole seconds)`. The parser accepts both
versions and rejects invalid counts, duplicate unlocks, awards and weapon slots.
Java imports completed receipts before returning a snapshot. Native reads reuse
the immutable snapshot until menu cache reset, player selection, a purchase, or a
local match lifecycle refresh invalidates it. There is no per-frame database query.

BFHQ uses local profile ID 1 only inside this provider. It does not create an
`OnlineProfile`, connect GameSpy or submit scores. Selecting an actual local BF2
profile is still required; arming an Activity does not skip first-run profile
creation. The original menu's status-2 presentation gate is enabled only for that
selected local profile. Its `offlineLogin` storage callback synchronizes the
movie's cached gate, while the real online account manager remains disconnected.

The original stats, current/next rank, rank progress, awards, profile selection and
unlock callbacks read the local provider. The supported score ladder ends at
Master Gunnery Sergeant (retail ID 9); its next-rank/progress display follows that
local ladder. No promotion notification is invented. Untracked historical BFHQ
tables remain empty; old receipts do not contain weapons, playtime, victories,
teamwork details or the promotion that funded each purchase. Per-rank purchase
history therefore remains empty. Existing earned badge records appear through
the imported `awards.con` catalogue.

Local overview rows show earned score and completed rounds; combat rows show
kills, deaths and their per-round averages. These callbacks, rank names and
favourite weapons read typed local values before touching the retained
32-bit VC7.1 statistics image. That image's string and vector offsets cannot
represent the ARM64 layouts. The offline path does not allocate or convert it.

The seven base unlocks use IDs 11, 22, 33, 44, 55, 66 and 77. The menu catalogue
reads actual first-tier weapon equipment from imported kit definitions, excluding
second-tier Special Forces equipment and missing weapon metadata. The stock
`uweapons` chooser receives a template-name `id`, numeric `wid`, and localized
name. Already owned items are omitted; purchases update the Java store and clear
the menu cache. The kit page still shows ownership. Internet browser refresh,
GameSpy availability polling, remote logos and Play Now do not run under this
offline identity. The LAN browser remains available.

## Weapon records from 0.1.7

The game records the local soldier's active weapon on deployment, a weapon
switch, revive or vehicle exit. Entering a vehicle, dying and completing the
round stop the timer. A delayed kill counts for the weapon that caused it.
A death to an enemy bot counts toward the weapon held at that moment.
Scripts use the installed mod's weapon table and a small fallback for basic
badge weapons. Unknown equipment contributes no guessed weapon history.

The new Basic badges require five pistol kills, seven knife kills or five
combined C4, claymore and anti-tank mine kills in one completed round against
enemy bots. Hand grenades do not qualify for explosive ordnance.

Version 3 receipts retain the round totals and award rows. Each weapon row
contains a raw category, template name, kills, deaths and time held in
milliseconds. SQLite commits weapon rows with the round and imports each
receipt once, even after a retry. Versions 1 and 2 still import. Existing
careers keep their scores, badges, purchased weapons and credits. Weapon
records start at the upgrade.

The launcher lists individual weapons. The in-game Weapons table uses the
movie's slots. Raw knife ID 10 maps to slot 9, shock pads to slot 10, C4 and
mines to slot 11, and hand grenades to slot 12. Held times are added before
rounding to seconds. Favourite weapon uses the longest recorded category
time. A dash means accuracy or a ratio is unavailable. No shots or hits are
inferred from a kill.

## Validation

The publicly distributed BF2 1.50 update's original `mainMenu.swf` was inspected
with `Code/Tests/swiffplayer_host/asdis.py`. Its `gotoPage` checks status 2 for
profile/stats/awards; `offlineLogin` writes its own cached status. Sprite 457's
popup handler reaches the unlock chooser with positive remaining credits even
when rank notification is zero. Sprite 419 uses the `uweapons` list and sends its
numeric `wid` to `PlayerStats.unlock`. The stock `ranks.con` confirms rank IDs
7 and 9. These assets are test inputs and are not included in this repository/APK.

`Code/Tests/android_apk_runtime/offline_bfhq.py` exercises the exact supplied
ARM64 `libmain.so` in Android Bionic. It supplies a controlled SDL/JNI boundary
and imported catalogue fixture, then calls the real provider and BFHQ host. It
checks reads, cache invalidation, score/rank/progress, award dates, base unlock
ownership, purchase refresh, wrong identities, offline/online scope, and malformed
snapshots. It refuses production career/host symbol replacements in the test
executable. Example:

```sh
python3 Code/Tests/android_apk_runtime/offline_bfhq.py \
  --source "$PWD" --ndk "$ANDROID_NDK_HOME" \
  --library /path/to/extracted/libmain.so --out /tmp/bfhq-check \
  --runner /path/to/android-bionic-runner
```

Add `--stock-mod /path/to/mods/bf2` to validate the actual `menu_server.zip` and
`objects_server.zip` kit/weapon metadata. These private test inputs are extracted
under the output directory. The real MenuTeamManager, XML parser and BFHQ catalogue
then resolve all seven first-tier weapons and check the missing-description case.
The 0.1.6 validation with BF2 1.50 data passed 91 native checks including this optional path.

This boundary test does not claim an Android Activity, real SQLite transaction,
rendered retail menu, or hardware touch interaction. Those require their separate
Java, ActionScript and device checks.

`Code/Tests/android_apk_runtime/offline_swiff.py` adds an actual registered
ActionScript callback exercise through the supplied `libSwiffPlayer.so` and
renderer. It checks the list/purchase flow and re-reads the provider after stats
tables and purchase, detecting the former packed-record heap corruption. Its
scope and invocation are documented in `android-native-release-validation.md`.
