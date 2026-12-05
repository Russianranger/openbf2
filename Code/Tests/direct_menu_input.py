#!/usr/bin/env python3
"""Run the exact input-filter body with real input samples and service observers."""
import argparse
import os
from pathlib import Path
import shlex
import subprocess


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--output', type=Path, required=True)
    p.add_argument('--source', type=Path, default=Path(__file__).resolve().parents[1] / 'BF2/Game/Main/BF2Engine.cpp')
    p.add_argument('--cxx', default=os.environ.get('CXX', 'g++'))
    p.add_argument('--runner', default='')
    p.add_argument('--platform', choices=('android', 'posix'), default='android')
    a = p.parse_args()
    source = a.source.read_text()
    start = source.index('bool BF2Engine::filterGameInput(io::GameInput& input)\n{')
    end = source.index('\n}', start) + 2
    out = a.output.resolve()
    out.mkdir(parents=True, exist_ok=True)
    (out / 'direct_menu_actual.inc').write_text(source[start:end] + '\n')
    for image in (0, 1):
        exe = out / ('check-' + str(image))
        flags = ['-D__ANDROID__'] if a.platform == 'android' else []
        subprocess.run([a.cxx, '-std=c++14', '-fno-strict-aliasing', '-DDEDICATED=' + str(image),
                        '-I' + str(out)] + flags + [str(Path(__file__).with_suffix('.cpp')), '-o', str(exe)], check=True)
        result = subprocess.run(shlex.split(a.runner) + [str(exe)], capture_output=True, text=True)
        (out / ('result-' + str(image) + '.txt')).write_text(result.stdout + result.stderr)
        print(result.stdout + result.stderr, end='')
        result.check_returncode()


if __name__ == '__main__':
    main()
