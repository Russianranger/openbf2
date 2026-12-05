#!/usr/bin/env python3
"""[TEMP] Compile the unchanged production Python-host method with bounded observers."""
import argparse
import os
import shlex
from pathlib import Path
import subprocess


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--output', type=Path, required=True)
    p.add_argument('--source', type=Path, default=Path(__file__).resolve().parents[1] / 'BF2/Game/Python/PythonHost.cpp')
    p.add_argument('--cxx', default=os.environ.get('CXX', 'g++'))
    p.add_argument('--runner', default='', help='Optional emulator/loader wrapper command')
    a = p.parse_args()
    source = a.source.read_text()
    start = source.index('PyObject* gl_sendEndOfRoundData(PyObject*, PyObject* args)\n{')
    end = source.index('\n}', start) + 2
    out = a.output.resolve()
    out.mkdir(parents=True, exist_ok=True)
    (out / 'hosted_eor_actual.inc').write_text(source[start:end] + '\n')
    for image in (0, 1):
        exe = out / ('check-' + str(image))
        subprocess.run([a.cxx, '-std=c++14', '-DDEDICATED=' + str(image), '-I' + str(out),
                        '-include', str(Path(__file__).resolve().parents[1] / 'BF2/Core/BuildConfig.h'),
                        str(Path(__file__).with_suffix('.cpp')), '-o', str(exe)], check=True)
        result = subprocess.run(shlex.split(a.runner) + [str(exe)], capture_output=True, text=True)
        (out / ('result-' + str(image) + '.txt')).write_text(result.stdout + result.stderr)
        print(result.stdout + result.stderr, end='')
        result.check_returncode()


if __name__ == '__main__':
    main()
