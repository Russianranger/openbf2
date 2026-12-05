#!/usr/bin/env python3
"""Focused native port regressions, without a game process or GPU.

Compile Thread.cpp in full and instrument the production release bodies with ASan.
The two release fixtures model only the owner fields and the deleting callback;
they do not substitute for linked-image constructor/destructor or ARM64 tests.
Negative controls restore the old return-after-free to prove ASan detects it.
"""
import argparse
import os
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]


def function(path, signature):
    text = (ROOT / path).read_text()
    start = text.index(signature)
    brace = text.index("{", start)
    depth = 1
    end = brace + 1
    while depth:
        depth += (text[end] == "{") - (text[end] == "}")
        end += 1
    return text[start:end]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cxx", default=os.environ.get("CXX", "g++"))
    parser.add_argument("--out", type=Path)
    args = parser.parse_args()
    out = args.out or Path(tempfile.mkdtemp(prefix="bf2-port-lifetime-"))
    out.mkdir(parents=True, exist_ok=True)
    prefix = r'''
#include <cassert>
#include <cstdio>
#include <new>
#include <thread>
#include <atomic>
#include "Code/BF2/Core/Thread.h"
// Test-owned deletion seam. The release bodies below are copied verbatim at test time.
struct StaticMesh { void** m_vptr; int m_refCount; int release(); };
struct ZipArchiveHandler { int m_refCount; int release(); };
static int deleted;
static void destroyMesh(void* p, int flags) {
    assert(flags == 1); ++deleted; ::operator delete(p);
}
'''
    bodies = function("Code/BF2/Geom/StaticMesh.cpp", "int StaticMesh::release()") + "\n"
    bodies += function("Code/BF2/IO/File/ZipArchiveHandler.cpp", "int ZipArchiveHandler::release()")
    suffix = r'''
struct Worker : dice::hfe::Thread {
    std::atomic<int> runs{0};
    void run() override { ++runs; }
};
int main(int argc, char** argv) {
    void* slots[14] = {};
    slots[13] = reinterpret_cast<void*>(&destroyMesh);
    const int mode = argc > 1 ? argv[1][0] : 'a';
    for (int i = 0; i < 64; ++i) {
        if (mode != 'z') {
            auto* m = new StaticMesh{slots, 2};
            assert(m->release() == 1); assert(m->m_refCount == 1);
            assert(m->release() == 0);
        }
        if (mode != 'm') {
            auto* z = new ZipArchiveHandler{2};
            assert(z->release() == 1); assert(z->m_refCount == 1);
            assert(z->release() == 0);
        }
    }
    if (mode == 'a') {
        assert(deleted == 64);
        Worker neverStarted;
        assert(!neverStarted.stop()); assert(!neverStarted.stop());
        for (int i = 0; i < 32; ++i) {
            Worker worker;
            assert(worker.start("port-regression", Worker::Priority_Normal));
            assert(worker.stop()); assert(worker.runs == 1);
            assert(!worker.stop());
            assert(worker.start("port-regression-repeat", Worker::Priority_Normal));
            assert(worker.stop()); assert(worker.runs == 2);
        }
    }
    std::puts("PASS: 128 owner release cycles; unstarted, joined and restarted threads");
}
'''
    common = [args.cxx, "-std=c++14", "-O1", "-g", "-pthread", "-fsanitize=address",
              "-fno-omit-frame-pointer", "-fno-pie", "-no-pie", "-DDEDICATED=0",
              "-DBF2_EDX_PARAM=", "-I" + str(ROOT), "-include",
              str(ROOT / "Code/BF2/Core/BuildConfig.h"), "-include",
              str(ROOT / "Code/BF2/Core/PlatformCompat.h")]
    # The managed executor may use ptrace; LSan cannot run there. This gate checks
    # address safety and the reported release counts, not a process-wide leak census.
    environment = dict(os.environ, ASAN_OPTIONS="detect_leaks=0:halt_on_error=1")
    for mode in ("fixed", "mesh", "zip"):
        content = bodies
        if mode != "fixed":
            signature = "int StaticMesh::release()" if mode == "mesh" else "int ZipArchiveHandler::release()"
            start = content.index(signature)
            end = content.index("\n}", start) + 2
            body = content[start:end]
            assert body.count("return remaining;") == 1
            content = content[:start] + body.replace("return remaining;", "return m_refCount;") + content[end:]
        source = out / (mode + ".cpp")
        source.write_text(prefix + content + suffix)
        executable = out / mode
        subprocess.run(common + [str(source), str(ROOT / "Code/BF2/Core/Thread.cpp"),
                                 "-o", str(executable)], check=True)
        result = subprocess.run([str(executable)] + ([] if mode == "fixed" else [mode[0]]),
                                env=environment, capture_output=True, text=True)
        (out / (mode + ".log")).write_text(result.stdout + result.stderr)
        if mode == "fixed":
            if result.returncode:
                raise RuntimeError(result.stdout + result.stderr)
            print(result.stdout.strip())
        else:
            if result.returncode == 0 or "AddressSanitizer: heap-use-after-free" not in result.stderr:
                raise RuntimeError("Negative control did not reproduce " + mode + " use-after-free")
            print("PASS: old " + mode + " release rejected by AddressSanitizer")
    print("Logs:", out)


if __name__ == "__main__":
    main()
