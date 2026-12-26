#!/usr/bin/env python3
"""Run kr4uzi #93 fixtures against the packaged ARM64 game and Python runtime."""
import argparse
import os
from pathlib import Path
import subprocess

parser = argparse.ArgumentParser(description=__doc__)
for name in ("source", "ndk", "libraries", "out", "runner"):
    parser.add_argument("--" + name, type=Path, required=True)
args = parser.parse_args()
out = args.out.resolve()
out.mkdir(parents=True, exist_ok=True)
bf = args.source.resolve() / "Code/BF2"
libs = args.libraries.resolve()
compiler = args.ndk / "toolchains/llvm/prebuilt/linux-x86_64/bin/aarch64-linux-android29-clang++"
flags = ["-std=c++14", "-O1", "-g", "-w", "-fPIC", "-fvisibility-inlines-hidden",
         "-DDEDICATED=0", "-D_LINUX", "-DBF2_PLUGIN_ABI_NATIVE=1", "-DBF2_EDX_PARAM=",
         "-D_ITERATOR_DEBUG_LEVEL=0", "-fms-extensions", "-fno-strict-aliasing", "-fwrapv"]
for include in (".", "PortShim", "PortShim/android", "External/python-embedded/linux",
                "External/python-embedded/py-src-2.3.4/Include"):
    flags += ["-I" + str(bf / include)]
for include in ("Core/BuildConfig.h", "Core/PlatformCompat.h", "Core/PortableClient.h"):
    flags += ["-include", str(bf / include)]
main = out / "entry.cpp"
main.write_text('extern "C" int bf2ClientCheckMain(int, char**);\n'
                'int main(int argc, char** argv) { return bf2ClientCheckMain(argc, argv); }\n')
for name in ("heightmap_tiles", "player_actions", "weapon_change_args"):
    print("Checking " + name, flush=True)
    exe = out / name
    fixture = bf.parent / "Tests" / ("client_" + name + "_runtime.cpp")
    subprocess.run([str(compiler), *flags, str(main), str(fixture), "-L" + str(libs),
                    "-lmain", "-ldice_py", "-nostdlib++", "-lc++_shared",
                    "-Wl,-rpath-link," + str(libs), "-Wl,--export-dynamic", "-ldl", "-o", str(exe)],
                   check=True)
    subprocess.run([str(args.runner.resolve()), str(exe)], env=dict(os.environ, BFU_LIBS=str(libs)), check=True)
