# Android renderer and local BFHQ integration checks

These focused tests run production ARM64 libraries under Android Bionic. They
cover native ABI boundaries and component behavior; they do not establish that a
complete match or the retail menu renders correctly on Thor hardware.

## Scoped renderer and shutdown changes

The renderer changes adapt these upstream fixes to the Android engine:

| Upstream commit | Included behavior |
| --- | --- |
| `5bd8d56fed12360e40610a0fe4c260867144eded` | Registered LOD-distance console setter and skinned mesh LOD storage/access |
| `db7ffa62556d464a8dc1556654bd63197dd3e5c2` | Native-width NameTagRenderer tree sentinel cleanup |
| `1f5c9019341314a3e2d5bd95fe63aa53e9b4054e` | Static mesh texture-slot lookup through the native material holder |
| `b7c6a8f6105c3571993ac9b8bb0c7f2fd5c1c426` | Unstarted/already joined POSIX thread stop, packed terrain water-map ownership, typed static LOD cleanup |
| `302fb3b620b87d5c86dd8f8cf53e0c1150aabaa4` | Saved release counts before deleting StaticMesh and ZipArchiveHandler |

The static-mesh release path also reads the water flag from its actual typed
member. The former retail byte offset selected a different native field and could
release a CubeMap for a non-water mesh. Broad reflection, parallax, static-shadow
and other material bindings from `94024259` are deliberately excluded pending a
controlled device comparison. There is no new Flash Quit action in this change.

`Code/Tests/android_port_lifetime_runtime.py` compiles the production release
bodies and full POSIX Thread implementation with AddressSanitizer. It checks
owner release cycles and start/join/restart behavior. Its two negative controls
restore the old post-delete read and require a heap-use-after-free finding.
LeakSanitizer is disabled because this environment uses ptrace.

`Code/Tests/android_renderer_lod_runtime.py` links the supplied actual host and
renderer. It checks registered console dispatch, static/skinned LOD updates,
nested LOD cleanup, NameTagRenderer construction/destruction, deleting release,
and water/non-water CubeMap ownership. It uses an inactive renderer listener
boundary and does not initialize a GPU.

```sh
python3 Code/Tests/android_port_lifetime_runtime.py --out /tmp/lifetime-check
python3 Code/Tests/android_renderer_lod_runtime.py \
  --build-root /path/to/client-build --libraries /path/to/extracted/libs \
  --out /tmp/renderer-check
```

The second command requires the Android QA environment variables documented by
its `--help`. Both commands retain their logs; the renderer driver records exact
library hashes.

## Actual Swiff callback integration

`Code/Tests/android_apk_runtime/offline_swiff.py` generates a tiny one-frame SWF,
loads it with the supplied `libSwiffPlayer.so` and `libRendDX9.so`, and invokes the
callbacks from the resulting real `_global.dice` namespace. Each callable must
resolve to that exact plugin. The provider must resolve to the supplied
`libmain.so`. The driver rejects production career/callback definitions in the
test executable and records all three library hashes before and after execution.

The controlled boundaries are Java JNI responses, catalogue metadata,
localization, and a selected local profile. Actual registration, ActionScript
values/lists, host callbacks, career decoding/cache, PlayerAwards and purchase
refresh are exercised. Coverage includes login 0 before local profile selection,
login 2 afterward, rank, player name, tracked score/kills/deaths, empty untracked
tables, base unlock chooser IDs and pagination, owned-item omission, credit
consumption, duplicate/invalid purchase refusal, and earned Basic Assault badge
rows. Storage changes are checked both on the host and actual movie root.
The career-disabled guard is checked through the login gate and provider refusal.

This fixture found a real ARM64 defect: the offline `playerStats` list constructed
and populated a retail VC7.1 record before entering its local branch. The record's
string fields overlapped at native pointer width and corrupted the allocator; the
next purchase-driven snapshot refresh crashed. The local callbacks now avoid
that record and read typed career data directly. The fixture repeats stats-list
reads followed by cache invalidation and refresh to cover that sequence.

```sh
python3 Code/Tests/android_apk_runtime/offline_swiff.py \
  --source "$PWD" --ndk "$ANDROID_NDK_HOME" \
  --libraries /path/to/extracted/libs --out /tmp/swiff-check \
  --runner /path/to/android-bionic-runner
```

This is a runtime callback test with a synthetic movie, not a rendered retail
`mainMenu.swf` test. The retail movie's callback contracts are independently
inspected as described in `android-offline-bfhq.md`.

## Purchase to kit equipment

`Code/Tests/android_apk_runtime/offline_kit.py` first verifies original US/MEC
Assault `.con` containers and six weapon `.tweak` item indices from an imported
BF2 1.50 `objects_server.zip`; archive reads check CRC and record member hashes.
The actual host then executes Player unlock checks, HUD unlock cycling,
ServerGameLogic selection and Kit assembly. Both teams retain base equipment
without ownership, choose Assault's G3 after purchase, replace the base rifle and
launcher with `usrif_G3A3` and `ushgr_m67`, cycle back to base equipment, and retain
the choice across constructing a subsequent kit.

The fixture supplies the template registry and post-initialization part ownership.
It does not execute the entire `.con` loader, spawn a soldier, or test firing.

```sh
python3 Code/Tests/android_apk_runtime/offline_kit.py \
  --source "$PWD" --ndk "$ANDROID_NDK_HOME" \
  --library /path/to/extracted/libs/libmain.so \
  --objects /path/to/mods/bf2/objects_server.zip --out /tmp/kit-check \
  --runner /path/to/android-bionic-runner
```

For a real Java ledger round trip, add `--before-purchase pre.txt
--after-purchase post.txt --badge-id 1031119`. Each file is one ASCII line of
space-separated version-1 snapshot integers. This mode requires one available
credit and no owned item before, Assault ID 22 and zero credits afterward,
unchanged score/rank, and the expected badge retained in both snapshots. Those
exact arrays drive the provider and equipment checks.
