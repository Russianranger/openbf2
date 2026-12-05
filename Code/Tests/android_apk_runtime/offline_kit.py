#!/usr/bin/env python3
"""Verify stock Assault metadata, then run real ARM64 unlock/HUD/kit bodies.

The native fixture explicitly supplies post-init object ownership and Java ledger
responses. It does not run the full .con loader, a soldier spawn, or GPU drawing.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess
import zipfile

parser = argparse.ArgumentParser(description=__doc__)
for name in ("source", "ndk", "library", "objects", "out", "runner"):
    parser.add_argument("--" + name, type=Path, required=True)
parser.add_argument("--before-purchase", type=Path)
parser.add_argument("--after-purchase", type=Path)
parser.add_argument("--badge-id", type=int)
args = parser.parse_args()
for key, value in vars(args).copy().items():
    if isinstance(value,Path):setattr(args, key, value.resolve())
if any((args.before_purchase,args.after_purchase,args.badge_id)):
    assert all((args.before_purchase,args.after_purchase,args.badge_id)), "Supply both snapshot files and expected badge ID"
args.out.mkdir(parents=True, exist_ok=True)
records = {}
with zipfile.ZipFile(args.objects) as archive:
    names = {name.lower(): name for name in archive.namelist()}

    def load(name):
        original = names[name.lower()]
        data = archive.read(original)  # ZipFile checks the member CRC.
        records[original] = hashlib.sha256(data).hexdigest()
        return data.decode("latin-1").lower()

    for faction, rifle, grenade in (("us", "usrif_m203", "usrgl_m203"),
                                    ("mec", "rurif_gp30", "rurgl_gp30")):
        source = load("kits/" + faction + "/" + faction + "_assault.con")
        assert re.search(r"objecttemplate\.unlockindex\s+1\b", source)
        match = re.search(r"objecttemplate\.create\s+itemcontainer\s+unlock" + faction +
                          r"assault\s*\n(.*?)(?=objecttemplate\.create|\Z)", source, re.S)
        assert match, "Missing base Assault unlock container"
        block = match.group(1)
        for command, name in (("addtemplate", "usrif_g3a3"), ("addtemplate", "ushgr_m67"),
                              ("replaceitem", rifle), ("replaceitem", grenade), ("unlocklevel", "1")):
            assert re.search(r"objecttemplate\." + command + r"\s+" + name + r"\b", block)
    for weapon, index in (("usrif_g3a3", 3), ("usrif_m203", 3), ("rurif_gp30", 3),
                          ("ushgr_m67", 4), ("usrgl_m203", 4), ("rurgl_gp30", 4)):
        source = load("weapons/handheld/" + weapon + "/" + weapon + ".tweak")
        assert re.search(r"objecttemplate\.itemindex\s+" + str(index) + r"\b", source)
(args.out / "stock-metadata.json").write_text(json.dumps(records, indent=2) + "\n")
print("PASS: actual stock US/MEC Assault containers, replacements and six item indices", flush=True)

bf = args.source / "Code/BF2"
tools = args.ndk / "toolchains/llvm/prebuilt/linux-x86_64/bin"
exe = args.out / "packaged-offline-kit"
flags = ["-std=c++14", "-O1", "-g", "-fPIC", "-fvisibility-inlines-hidden",
         "-DDEDICATED=0", "-D_LINUX", "-DBF2_PLUGIN_ABI_NATIVE=1", "-DBF2_EDX_PARAM=",
         "-D_ITERATOR_DEBUG_LEVEL=0", "-fms-extensions", "-fno-strict-aliasing", "-fwrapv"]
for include in (bf, bf / "PortShim", bf / "PortShim/android"):
    flags += ["-I" + str(include)]
for include in ("Core/BuildConfig.h", "Core/PlatformCompat.h", "Core/PortableClient.h"):
    flags += ["-include", str(bf / include)]
subprocess.run([str(tools / "aarch64-linux-android29-clang++"), *flags,
    str(args.source / "Code/Tests/android_apk_runtime/offline_kit.cpp"), str(args.library),
    "-nostdlib++", "-L" + str(args.library.parent), "-lc++_shared", "-ldice_py",
    "-Wl,-rpath-link," + str(args.library.parent), "-Wl,--export-dynamic", "-ldl", "-o", str(exe)], check=True)
symbols = subprocess.check_output([str(tools / "llvm-nm"), "-D", "--defined-only", str(exe)], text=True)
assert not any(name in symbols for name in ("13offlineCareer", "15ServerGameLogic", "15HudKitSelection", "18updateUnlockStatus")), symbols
(args.out / "dynamic-symbols.txt").write_text(symbols)
before = hashlib.sha256(args.library.read_bytes()).hexdigest()
(args.out / "library.sha256").write_text(before + "  libmain.so\n")
env = os.environ.copy()
env["BFU_LIBS"] = str(args.library.parent)
command=[str(args.runner),str(exe),str(args.library)]
if args.before_purchase:
    command += [str(args.before_purchase),str(args.after_purchase),str(args.badge_id)]
result = subprocess.run(command, env=env,
                        capture_output=True, text=True, timeout=30)
(args.out / "runtime.log").write_text(result.stdout + result.stderr)
print(result.stdout, end="")
assert before == hashlib.sha256(args.library.read_bytes()).hexdigest(), "Library changed during QA"
if result.returncode:
    raise RuntimeError(result.stderr)
