# Thor AI checks

Run these commands from the root of the Android wrapper with NDK r28c available.
The targets produce Android ARM64 executables for a device or Bionic runner.

```sh
git submodule update --init -- ports/android-engine
make -f android/aidll/Makefile -f android/aidll/aim_probe.mk \
  SOURCE_ROOT="$PWD/ports/android-engine" TEST_ROOT="$PWD" \
  OUT="$PWD/out/ai" nav-recycling-check cluster-check aim-probe
```

The first two checks exercise the production navigation code. The fixtures
cover invalid and empty islands, polygon fallback, material rejection, a
version 5 cluster graph, truncated records, corrupt counts, out-of-range
polygon references, replacement and repeated cleanup.

## Routing checks for 0.4.0

After running the pinned PR build, use its work directory to link the
same synthetic test against PR's own Android AI objects. For the default
wrapper build directory, run

```sh
make -f android/aidll/Makefile PR_WORK="$PWD/out/android-thor/reality" \
  TEST_ROOT="$PWD" OUT="$PWD/out/ai" pr-nav-check
```

Run both `nav-recycling-check` and `pr-nav-check` on ARM64 Android with
the packaged C++ runtime. With no arguments each builds three small
navigation islands and exercises capture positions, range-limited movement,
driver approaches, input thresholds, traffic and vehicle team selection.
BF2 retries invalid island hints. The pinned PR engine rejects those hints.
The fixture preserves and tests the distinction.

To check the routing gate, start both executables in fresh processes for
each row. Supply only the variables listed, with the expected mode as
the single argument. An assertion failure indicates a mismatch.

| Environment | Argument |
| --- | --- |
| `THOR_BOT_ROUTING=1` | `original` |
| `THOR_BOT_ROUTING=0 BF2_PORT_LOCAL_COOP=1` | `original` |
| `THOR_BOT_ROUTING=1 BF2_PORT_LOCAL_COOP=1` | `assisted` |
| `THOR_BOT_ROUTING=0 THOR_PR_MAP_COUNT=2` | `original` |
| `THOR_BOT_ROUTING=1 THOR_PR_MAP_COUNT=2` | `assisted` |

## Experimental precision

The separate comparison used [kr4uzi #112](https://github.com/kr4uzi/OpenBF2/pull/112)
at `599e4acd` with the four explicit coordinate casts from `77f13154` needed
by Android Clang. Include `Platform/X87Transcendental.cpp` in the experimental
source manifest and build the same aim-probe target with that checkout as
SOURCE_ROOT and a separate OUT. Keep those objects outside the shipping build.

The probe exercises the production average pitch calculation over 1,024 steps
with a fixed input sequence. It discards a warm-up and reports the median of
seven runs. Timings below are nanoseconds per group of calls under ARM64
emulation on Android Bionic. The reported sums matched to six decimal places.

| Calls per step | Thor | Experimental |
| ---: | ---: | ---: |
| 15 | 1,893 | 36,787 |
| 31 | 3,686 | 76,795 |
| 63 | 7,553 | 142,137 |

These timings cover one function. They cannot predict match performance,
aim quality, battery use or device thermals. The APK retains the Thor math
path pending a physical device comparison.
