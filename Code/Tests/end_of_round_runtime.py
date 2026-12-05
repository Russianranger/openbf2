#!/usr/bin/env python3
"""[TEMP] Exercise production round menus and event dispatch with real headers.

Uses real headers, actual class/registry source and aborting unused collaborators.
An optional Android compiler/runner exercises the same fixture on Bionic. This is
a component test, not game startup or rendered-SWF proof.
"""
import argparse
import json
import os
from pathlib import Path
import re
import shlex
import subprocess


def run(args, **kwargs):
    result = subprocess.run(list(map(str, args)), text=True, stdout=subprocess.PIPE,
                            stderr=subprocess.STDOUT, **kwargs)
    if result.returncode:
        raise RuntimeError(' '.join(map(str, args)) + '\n' + result.stdout[-18000:])
    return result.stdout


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--output', type=Path, required=True)
    p.add_argument('--cxx', default=os.environ.get('CXX', 'g++'))
    p.add_argument('--nm', default='nm')
    p.add_argument('--runner', default='', help='Optional emulator/loader wrapper command')
    p.add_argument('--source-root', type=Path, default=Path(__file__).resolve().parents[2])
    p.add_argument('--registry-source', type=Path,
                   help='Optional prior registry source for a regression negative control')
    a = p.parse_args()
    root, out = a.source_root.resolve(), a.output.resolve()
    bf = root / 'Code/BF2'
    out.mkdir(parents=True, exist_ok=True)
    flags = ['-std=c++14', '-O0', '-g', '-fpermissive', '-fms-extensions', '-Wno-narrowing',
             '-fno-strict-aliasing', '-fwrapv', '-ffp-contract=off', '-ffunction-sections',
             '-fdata-sections', '-DBF2_EDX_PARAM=', '-DDEDICATED=0', '-DBF2_PLATFORM_POSIX',
             '-D_LINUX', '-DBF2_PLUGIN_ABI_NATIVE=1', '-include', str(bf / 'Core/BuildConfig.h'),
             '-include', str(bf / 'Core/PlatformCompat.h'), '-include', str(bf / 'Core/PortableClient.h')]
    flags += ['-I' + str(d) for d in (bf, bf / 'PortShim', bf / 'External',
              bf / 'External/zlib-1.2.3', bf / 'External/zlib-1.2.3/contrib/minizip', out)]
    headers = ['Menu/ISwiffPlayer.h', 'Menu/ISwiffHost.h', 'Menu/ISwiffRender.h',
               'Menu/IMenuTeamManager.h', 'Game/ControlSettings.h', 'IO/Input/Input.h', 'IO/Console/Console.h']
    includes = out / 'interfaces.cpp'
    includes.write_text(''.join('#include "' + str(bf / h) + '"\n' for h in headers))
    preprocessed = run([a.cxx] + flags + ['-E', '-P', includes])

    def methods(interface):
        match = re.search(r'(?:class|struct)\s+' + interface +
                          r'\s*(?::\s*public\s+(\w+)\s*)?\{(.*?)\n\};', preprocessed, re.S)
        if not match:
            raise RuntimeError('missing interface ' + interface)
        base, body = match.groups()
        return (methods(base) if base else []) + re.findall(r'virtual\s+([^;{}]+?)\s*=\s*0\s*;', body, re.S)

    fakes = []
    for interface, namespace in [('ISwiffPlayer', 'ui'), ('ISwiffHost', 'ui'), ('ISwiffRender', 'ui'),
                                 ('IMenuTeamManager', ''), ('IControlSettings', ''), ('IControlMap', 'io'),
                                 ('IControlMapManager', 'io'), ('IKeyboardDevice', 'io'),
                                 ('IAdvancedInputDevice', 'io'), ('IInputDeviceManager', 'io'), ('Console', 'io')]:
        fakes.append('namespace dice { namespace hfe { ' + ('namespace ' + namespace + ' {' if namespace else ''))
        fakes.append('struct Unused' + interface + ' : ' + interface + ' {')
        for method in methods(interface):
            declaration = ' '.join(method.split())
            fakes.append(declaration + ' override { unexpected(' + json.dumps(interface + '::' + declaration) + '); }')
        fakes.append('}; ' + ('}' if namespace else '') + '} }')
    (out / 'menu_logic_fakes.h').write_text('\n'.join(fakes))

    sources = [Path(__file__).with_suffix('.cpp').resolve()] + [bf / s for s in
               ('Menu/EndOfRoundLogic.cpp', 'Core/ModuleRegistry.cpp', 'Core/ClassManager.cpp',
                'Core/Mutex.cpp', 'Core/StringUtil.cpp')]
    if a.registry_source:
        sources[2] = a.registry_source.resolve()
        flags += ['-I' + str(bf / 'Core')]
    # Keep all BetweenRoundsLogic bodies unchanged; the keyboard translation
    # function is an observed OS boundary already supplied by this fixture.
    between = (bf / 'Menu/BetweenRoundsLogic.cpp').read_text()
    between = re.sub(r'^int menuScanCodeToChar\([^\n]*\n\{.*?^}',
                     'int menuScanCodeToChar(unsigned int, unsigned short*);', between, flags=re.M | re.S)
    between_source = out / 'between_actual.cpp'
    between_source.write_text(between)
    flags += ['-I' + str(bf / 'Menu')]
    sources.append(between_source)
    objects = []
    log = ''
    for source in sources:
        obj = out / (source.stem + '.o')
        log += run([a.cxx] + flags + ['-c', source, '-o', obj])
        objects.append(obj)

    def symbols(options):
        return {line.split()[-1] for line in run([a.nm] + options + objects).splitlines()
                if line.split() and not line.endswith(':')}

    wanted = sorted(s for s in symbols(['-u']) - symbols(['--defined-only'])
                    if s.startswith('_Z') and '4dice' in s)
    names = run(['c++filt'], input='\n'.join(wanted)).splitlines()
    stubs = ['// [TEMP] Unused production dependencies: functions abort if reached.',
             '#include <cstdio>', '#include <cstdlib>']
    for i, (symbol, name) in enumerate(zip(wanted, names)):
        if symbol.startswith(('_ZTV', '_ZTI', '_ZTS', '_ZGV')) or '(' not in name:
            stubs.append('extern "C" { alignas(16) char data%d[512] __asm__("%s") = {}; }' % (i, symbol))
        else:
            stubs.append('extern "C" void fn%d() __asm__("%s");' % (i, symbol))
            stubs.append('extern "C" void fn%d() { std::fprintf(stderr, "UNEXPECTED: %%s\\n", %s); std::abort(); }'
                         % (i, json.dumps(name)))
    stub_source, stub_object = out / 'unused.cpp', out / 'unused.o'
    stub_source.write_text('\n'.join(stubs))
    log += run([a.cxx] + flags + ['-c', stub_source, '-o', stub_object])
    exe = out / 'end-of-round-check'
    log += run([a.cxx, '-Wl,--gc-sections', '-pthread'] + objects + [stub_object, '-o', exe])
    (out / 'build.log').write_text(log)
    result = run(shlex.split(a.runner) + [exe])
    (out / 'result.txt').write_text(result)
    print(result, end='')
    dedicated = ['-DDEDICATED=1' if f == '-DDEDICATED=0' else f for f in flags]
    obj = out / 'EndOfRoundLogic-dedicated.o'
    run([a.cxx] + dedicated + ['-c', bf / 'Menu/EndOfRoundLogic.cpp', '-o', obj])
    if 'EndOfRoundLogic' in run([a.nm, '-C', obj]):
        raise RuntimeError('client menu class leaked into dedicated image')
    print('PASS dedicated object contains no end-of-round class')


if __name__ == '__main__':
    main()
