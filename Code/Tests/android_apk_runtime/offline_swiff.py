#!/usr/bin/env python3
"""Run actual ARM64 Swiff callbacks with a tiny SWF and controlled JNI responses.

No production body is compiled into the fixture. The movie graph, registration,
callback dispatch, lists, provider and host methods come from supplied libraries.
This does not display the stock BFHQ movie or validate touch/GPU rendering.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import struct
import subprocess

parser = argparse.ArgumentParser(description=__doc__)
for name in ("source", "ndk", "libraries", "out", "runner"):
    parser.add_argument("--" + name, type=Path, required=True)
parser.add_argument("--regression-only", action="store_true", help="Run only the stats/purchase/cache-refresh regression")
args = parser.parse_args()
for key, value in vars(args).copy().items():
    if isinstance(value, Path):
        setattr(args, key, value.resolve())
args.out.mkdir(parents=True, exist_ok=True)
bf = args.source / "Code/BF2"
tools = args.ndk / "toolchains/llvm/prebuilt/linux-x86_64/bin"
exe = args.out / "packaged-offline-swiff"
flags = ["-std=c++14", "-O1", "-g", "-w", "-fPIC", "-fvisibility-inlines-hidden",
         "-DDEDICATED=0", "-D_LINUX", "-DBF2_IMAGE_SWIFFPLAYER=1", "-DBF2_PLUGIN_ABI_NATIVE=1", "-DBF2_EDX_PARAM=",
         "-D_ITERATOR_DEBUG_LEVEL=0", "-fms-extensions", "-fno-strict-aliasing", "-fwrapv"]
for include in (bf, bf / "PortShim", bf / "PortShim/android", bf / "External", bf / "External/gameswf"):
    flags += ["-I" + str(include)]
for include in ("Core/BuildConfig.h", "Core/PlatformCompat.h", "Core/PortableClient.h"):
    flags += ["-include", str(bf / include)]
command = [str(tools / "aarch64-linux-android29-clang++"), *flags,
    str(args.source / "Code/Tests/android_apk_runtime/offline_swiff.cpp"),
    "-L" + str(args.libraries), "-lSwiffPlayer", "-lRendDX9", "-lmain",
    "-nostdlib++", "-lc++_shared", "-Wl,-rpath-link," + str(args.libraries),
    "-Wl,--export-dynamic", "-ldl", "-o", str(exe)]
(args.out / "build-command.json").write_text(json.dumps(command, indent=2) + "\n")
subprocess.run(command, check=True)
symbols = subprocess.check_output([str(tools / "llvm-nm"), "-D", "--defined-only", str(exe)], text=True)
assert not any(name in symbols for name in ("13offlineCareer", "as_profile_", "as_playerstats_", "as_general_")), symbols
(args.out / "dynamic-symbols.txt").write_text(symbols)
# FWS v7: 100x100-pixel RECT, 24fps, one frame, ShowFrame and End. No actions/assets.
bits = "01100" + "".join(f"{v:012b}" for v in (0, 2000, 0, 2000))
bits += "0" * (-len(bits) % 8)
body = int(bits, 2).to_bytes(len(bits) // 8, "big") + struct.pack("<HHHH", 24 << 8, 1, 64, 0)
movie = args.out / "fixture.swf"
movie.write_bytes(b"FWS" + bytes([7]) + struct.pack("<I", 8 + len(body)) + body)
hashes = {name: hashlib.sha256((args.libraries / name).read_bytes()).hexdigest()
          for name in ("libmain.so", "libSwiffPlayer.so", "libRendDX9.so")}
(args.out / "libraries.sha256").write_text("".join(value + "  " + name + "\n" for name, value in hashes.items()))
env = os.environ.copy(); env["BFU_LIBS"] = str(args.libraries)
run = [str(args.runner), str(exe), str(movie), str(args.libraries / "libSwiffPlayer.so")]
if args.regression_only:
    run.append("regression")
result = subprocess.run(run,
                        env=env, capture_output=True, text=True, timeout=30)
(args.out / "runtime.log").write_text(result.stdout + result.stderr)
print(result.stdout, end="")
assert all(value == hashlib.sha256((args.libraries / name).read_bytes()).hexdigest()
           for name, value in hashes.items()), "Library changed during QA"
if result.returncode:
    raise RuntimeError(result.stderr)
