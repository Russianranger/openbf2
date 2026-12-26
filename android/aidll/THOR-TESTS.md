# Thor AI checks for 0.1.7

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
