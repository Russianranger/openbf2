"""[TEMP] Linux-only test linker. Unexercised dice:: functions diagnose and abort.
Data stand-ins cover only unreachable dependencies; no production image uses this helper.
Adapts kr4uzi/OpenBF2 72fcb9be tools/macos/link_stubs.py for ELF fixtures.
"""
import json
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
BF2 = ROOT / "Code/BF2"
BASELINE_REF = None
BASELINE_FILES = set()
BASELINE_METHODS = set()

def arguments(parser):
    parser.add_argument("--cxx", default="g++")
    parser.add_argument("--nm", default="nm")
    parser.add_argument("--runner", type=Path)
    parser.add_argument("--baseline-ref")
    parser.add_argument("--baseline-file", action="append", default=[])
    parser.add_argument("--baseline-method", action="append", default=[])
    parser.add_argument("--image", type=int, choices=(0, 1))

def configure(args):
    global BASELINE_REF, BASELINE_FILES, BASELINE_METHODS
    BASELINE_REF, BASELINE_FILES = args.baseline_ref, set(args.baseline_file)
    BASELINE_METHODS = set(args.baseline_method)
    if bool(BASELINE_REF) != bool(BASELINE_FILES):
        raise ValueError("--baseline-ref and --baseline-file must be supplied together")
    if BASELINE_METHODS and not BASELINE_REF:
        raise ValueError("--baseline-method requires --baseline-ref and --baseline-file")

def source_text(relative, method=None):
    if relative in BASELINE_FILES and (not BASELINE_METHODS or method in BASELINE_METHODS):
        return run(["git", "show", BASELINE_REF+":Code/BF2/"+relative], ROOT)
    return (BF2/relative).read_text()

def run(command, cwd=None):
    result = subprocess.run(list(map(str, command)), cwd=cwd, text=True,
                            stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    if result.returncode:
        raise RuntimeError(" ".join(map(str, command)) + "\n" + result.stdout[-14000:])
    return result.stdout

def flags(image, out):
    return ["-std=c++14", "-O1", "-g", "-ffunction-sections", "-fdata-sections",
            "-fno-strict-aliasing", "-fwrapv", "-ffp-contract=off", "-fno-omit-frame-pointer",
            "-fms-extensions", "-fpermissive", "-Wno-narrowing", "-Wno-unknown-pragmas",
            "-Wno-multichar", "-Wno-deprecated-declarations", "-Wno-write-strings",
            "-Wno-return-type", "-pthread", "-DBF2_PLATFORM_POSIX=1", "-DDEDICATED="+str(image),
            "-include", str(BF2/"Core/PlatformCompat.h"), "-include", str(BF2/"Core/BuildConfig.h"),
            "-include", str(BF2/"Core/PortableClient.h"), "-I"+str(BF2), "-I"+str(BF2/"PortShim"),
            "-I"+str(BF2/"External/python-embedded/linux"),
            "-I"+str(BF2/"External/python-embedded/py-src-2.3.4/Include"),
            "-I"+str(out)]

def compile_fixture(out, sources, image, compiler="g++", nm="nm"):
    out.mkdir(parents=True, exist_ok=True)
    objects = []
    for index, source in enumerate(sources):
        obj = out / (str(index)+".o")
        output = run([compiler]+flags(image,out)+["-c",source,"-o",obj])
        (out/(str(index)+"-compile.log")).write_text(output)
        objects.append(obj)
    undefined = set()
    defined = set()
    for line in run([nm,"-g"]+objects).splitlines():
        parts=line.split()
        if len(parts)==2 and parts[0]=="U": undefined.add(parts[1])
        elif len(parts)>=3 and parts[-2] not in ("U","w","v"): defined.add(parts[-1])
    symbols=sorted(s for s in undefined-defined if s.startswith("_Z") and "4dice" in s)
    names=subprocess.run(["c++filt"],input="\n".join(symbols),
           text=True,capture_output=True,check=True).stdout.splitlines()
    lines=['// [TEMP] Unreached collaborators only. Never linked into production.',
           '#include <cstdio>','#include <cstdlib>']
    for index,(symbol,name) in enumerate(zip(symbols,names)):
        if symbol.startswith(("_ZTV","_ZTI","_ZTS","_ZGV")) or "(" not in name:
            lines.append('extern "C" { alignas(16) char data_%d[512] __asm__("%s") = {}; } // %s'
                         %(index,symbol,name))
        else:
            lines.append('extern "C" void stub_%d() __asm__("%s");'%(index,symbol))
            lines.append('extern "C" void stub_%d() { std::fprintf(stderr,"[TEMP] unexpected: %%s\\n",%s); std::fflush(stderr); std::abort(); }'
                         %(index,json.dumps(name)))
    stubs=out/"unused.cpp"
    stubs.write_text("\n".join(lines)+"\n")
    (out/"unused-symbols.json").write_text(json.dumps(dict(zip(symbols,names)),indent=2)+"\n")
    unused=out/"unused.o"
    run([compiler]+flags(image,out)+["-c",stubs,"-o",unused])
    exe=out/"check"
    run([compiler,"-pthread","-Wl,--gc-sections","-static-libstdc++","-o",exe]+objects+[unused])
    return exe
