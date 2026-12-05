#!/usr/bin/env python3
"""Compile and run the real ARM64 renderer LOD/cleanup fixture without a GPU.

Source the Android QA environment and pass --build-root <client build root>.
Requires ANDROID_NDK_HOME, BF2_QEMU, BF2_ANDROID_ROOT and BF2_GUEST_LD_PATH.
--libraries can select extracted final-APK libraries instead of build staging.
"""
import argparse
import hashlib
import os
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[2]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build-root", type=Path, required=True)
    parser.add_argument("--libraries", type=Path)
    parser.add_argument("--out", type=Path, required=True)
    args = parser.parse_args()
    args.out.mkdir(parents=True, exist_ok=True)
    libraries = (args.libraries or args.build_root / "arm64-v8a").resolve()
    dependencies = args.build_root / "renderer/deps"
    compiler = Path(os.environ["ANDROID_NDK_HOME"]) / "toolchains/llvm/prebuilt/linux-x86_64/bin/aarch64-linux-android29-clang++"
    binary = args.out.resolve() / "renderer-lod-runtime"
    command = [str(compiler), "-std=gnu++14", "-O1", "-g", "-fms-extensions",
               "-DBF2_IMAGE_RENDDX9=1", "-DBF2_PLUGIN_ABI_NATIVE=1", "-DBF2_EDX_PARAM=",
               "-DDEDICATED=0", "-D_LINUX", "-DDXVK_NATIVE"]
    for include in (dependencies / "dxvk/include/native/directx",
                    dependencies / "dxvk/include/native/windows", dependencies / "SDL/include",
                    ROOT / "Code/BF2", ROOT / "Code/BF2/PortShim"):
        command += ["-I", str(include)]
    for header in ("Core/BuildConfig.h", "Core/PlatformCompat.h", "Core/PortableClient.h", "PortShim/RendCompat.h"):
        command += ["-include", str(ROOT / "Code/BF2" / header)]
    command += [str(ROOT / "Code/Tests/android_renderer_lod_runtime.cpp"),
                "-L", str(libraries), "-Wl,--no-as-needed", "-lRendDX9", "-lmain", "-ldl", "-o", str(binary)]
    subprocess.run(command, check=True)
    library_path = str(libraries) + ":" + os.environ["BF2_GUEST_LD_PATH"]
    result = subprocess.run([os.environ["BF2_QEMU"], "-L", os.environ["BF2_ANDROID_ROOT"],
                             "-E", "LD_LIBRARY_PATH=" + library_path, str(binary)],
                            capture_output=True, text=True, timeout=30)
    (args.out / "runtime.log").write_text(result.stdout + result.stderr)
    (args.out / "libraries.sha256").write_text("".join(
        hashlib.sha256((libraries / name).read_bytes()).hexdigest() + "  " + name + "\n"
        for name in ("libmain.so", "libRendDX9.so")))
    print(result.stdout, end="")
    if result.returncode:
        raise RuntimeError(result.stderr)
    print("Logs and exact library hashes:", args.out)


if __name__ == "__main__":
    main()
