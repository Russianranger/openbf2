#!/usr/bin/env python3
"""Run the real packaged JNI career bridge/BFHQ host against controlled Java responses."""
import argparse
import hashlib
import os
from pathlib import Path
import subprocess
import zipfile

parser = argparse.ArgumentParser(description=__doc__)
for name in ("source", "ndk", "library", "out", "runner"):
    parser.add_argument("--" + name, type=Path, required=True)
parser.add_argument("--stock-mod", type=Path, help="Optional owned/official BF2 mod directory containing menu_server.zip and objects_server.zip")
args = parser.parse_args()
for key, value in vars(args).copy().items():
    if value is not None:
        setattr(args, key, value.resolve())
args.out.mkdir(parents=True, exist_ok=True)
assert args.library.name == "libmain.so"
bf = args.source / "Code/BF2"
tools = args.ndk / "toolchains/llvm/prebuilt/linux-x86_64/bin"
compiler = tools / "aarch64-linux-android29-clang++"
exe = args.out / "packaged-offline-bfhq"
flags = ["-std=c++14", "-O1", "-g", "-fPIC", "-fvisibility-inlines-hidden",
         "-DDEDICATED=0", "-D_LINUX", "-DBF2_PLUGIN_ABI_NATIVE=1", "-DBF2_EDX_PARAM=",
         "-D_ITERATOR_DEBUG_LEVEL=0", "-fms-extensions", "-fno-strict-aliasing", "-fwrapv"]
for include in (bf, bf / "PortShim", bf / "PortShim/android"):
    flags += ["-I" + str(include)]
for include in ("Core/BuildConfig.h", "Core/PlatformCompat.h", "Core/PortableClient.h"):
    flags += ["-include", str(bf / include)]
subprocess.run([str(compiler), *flags,
    str(args.source / "Code/Tests/android_apk_runtime/offline_bfhq.cpp"),
    str(args.library), "-nostdlib++", "-L" + str(args.library.parent), "-lc++_shared",
    "-Wl,-rpath-link," + str(args.library.parent), "-Wl,--export-dynamic", "-ldl", "-o", str(exe)], check=True)
symbols = subprocess.check_output([str(tools / "llvm-nm"), "-D", "--defined-only", str(exe)], text=True)
assert not any(name in symbols for name in ("13offlineCareer", "9SwiffHost")), symbols
(args.out / "dynamic-symbols.txt").write_text(symbols)
before = hashlib.sha256(args.library.read_bytes()).hexdigest()
print("Exact libmain.so SHA256 " + before, flush=True)
env = os.environ.copy()
env["BFU_LIBS"] = str(args.library.parent)
command = [str(args.runner), str(exe)]
if args.stock_mod:
    stock = args.out / "stock-catalogue"
    stock.mkdir(exist_ok=True)
    for archive, prefix in (("menu_server.zip", "menu/"), ("objects_server.zip", "objects/")):
        with zipfile.ZipFile(args.stock_mod / archive) as source:
            for item in source.infolist():
                name = item.filename.replace("\\", "/").lower()
                selected = name.endswith("menuteams.con") if prefix == "menu/" else (
                    name.startswith("kits/") and name.endswith(".con") or
                    name.startswith("weapons/handheld/") and name.endswith((".tweak", "weapon.desc")))
                if not selected or item.is_dir():
                    continue
                target = (stock / (prefix + name)).resolve()
                assert target.is_relative_to(stock.resolve())
                target.parent.mkdir(parents=True, exist_ok=True)
                target.write_bytes(source.read(item))
    missing = stock / "fixture/missing.con"
    missing.parent.mkdir(exist_ok=True)
    missing.write_text("ObjectTemplate.create Kit Missing\nObjectTemplate.addTemplate fixture_absent_weapon\nObjectTemplate.unlockLevel 1\n")
    command.append(str(stock))
result = subprocess.run(command, env=env)
assert before == hashlib.sha256(args.library.read_bytes()).hexdigest()
raise SystemExit(result.returncode)
