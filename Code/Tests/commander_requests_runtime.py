#!/usr/bin/env python3
"""[TEMP] Headless request routing with real headers and verbatim production bodies.

Synthetic squads, game transport and commander assets observe the selected boundary;
this does not start a client/server or validate asset creation in a loaded level.
Run on Linux: python3 -B Code/Tests/commander_requests_runtime.py OUTPUT_DIR
"""
import argparse
import importlib.util
import json
from pathlib import Path
import re
import shlex
import subprocess
import hashlib
from hosted_fixture_build import arguments, configure, source_text

ROOT = Path(__file__).resolve().parents[2]
BF2 = ROOT / 'Code/BF2'
AI = 'AI/AIDLL/AI/'
records = []
spec = importlib.util.spec_from_file_location('helpers', ROOT / 'Code/Tests/aidll/sai_deny_runtime.py')
helpers = importlib.util.module_from_spec(spec)
spec.loader.exec_module(helpers)


def body(relative, signature):
    method = signature.split('(', 1)[0].rstrip('\\').split()[-1]
    source = source_text(relative, method)
    matches = re.findall(r'^' + signature + r'[^\{]*\{.*?^}', source, re.M | re.S)
    if len(matches) != 1:
        raise RuntimeError((relative, signature, len(matches)))
    records.append(dict(path=relative, sha256=hashlib.sha256(source.encode()).hexdigest(),
                        body=matches[0]))
    return matches[0]


def generate(out):
    records.clear()
    selected = [
        ('Game/GameLogic/SquadManager/SquadManager.cpp', r'void SquadManager::issueRequest\('),
        ('Game/GameLogic/SquadManager/Squad.cpp', r'void Squad::issueRequest\('),
        ('Game/GameLogic/SquadManager/CommanderManager.cpp', r'void CommanderManager::applyForCommander\('),
        ('Game/GameLogic/SquadManager/CommanderManager.cpp', r'bool CommanderManager::setCommander\(int,'),
    ]
    includes = ['Game/GameLogic/SquadManager/SquadManager.h', 'Game/GameLogic/SquadManager/Squad.h',
                'Game/GameEvents/IssueSquadOrderEvent.h', 'Game/MapInfo.h', 'Game/IGame.h', 'Core/EventManager.h',
                'Core/SettingsRepostitory.h', 'Core/StringUtil.h', 'AI/AIInterface/AIInstance.h',
                AI + 'Main/AIEventCourier.h', AI + 'Main/AIMain.h', AI + 'Main/AIRandom.h',
                AI + 'Main/CommonSingletonServer.h', AI + 'AIStrategic/SAI.h',
                AI + 'AIBot/SquadManager.h', 'AI/AIInterface/BFKnowledge/BFTimer.h',
                'AI/AIInterface/BFKnowledge/BFCommander.h',
                'Game/GameLogic/SquadManager/Team.h', 'Game/GameLogic/Player.h',
                'Scene/Object/PlayerManager.h', 'Core/System.h', 'Game/GameEvents/CommanderEvent.h',
                'Game/Objects/Game/CommanderToolsManager.h', 'Game/Python/PythonHost.h', 'Game/Python/PyRef.h']
    header = ['// [TEMP] Real declarations and typed synthetic collaborators.', '#pragma once',
              '#include <cstdio>', '#include <cstdlib>', '#include <cstring>']
    header += ['#include "' + str(BF2 / p) + '"' for p in includes]
    header += ['using namespace dice::hfe;', 'using namespace dice::hfe::ai;',
               '[[noreturn]] void unexpected(const char* name);',
               'void broadcast(GameEvent*);', 'void remote(int, GameEvent*);',
               'SAI* activeSAI(int);', 'double now();',
               'void useAsset(int, int, int, Vec2);', 'bool artilleryAvailable();', 'void applied(int);']
    specs = [
        ('IGame', 'Game/IGame.h', 'ObservedGame', {
            'sendGameEventToAllConnected': 'broadcast(event);',
            'sendGameEventIfConnected': 'remote(playerId, event);'}),
        ('IAIMain', AI + 'Main/AIMain.h', 'ObservedMain', {'getSAI': 'return activeSAI(side);',
            'appliedForCommander': 'applied(a);'}),
        ('IBFTimer', 'AI/AIInterface/BFKnowledge/BFTimer.h', 'ObservedTimer', {'getGameTime': 'return now();'}),
        ('IBFCommander', 'AI/AIInterface/BFKnowledge/BFCommander.h', 'ObservedCommander', {
            'fireArtillery': 'useAsset(0, a, b, position); return 0;',
            'sendUav': 'useAsset(1, a, b, position);',
            'dropSupply': 'useAsset(3, a, b, position);',
            'dropVehicle': 'useAsset(2, a, b, position);',
            'gameHasArtillery': 'return artilleryAvailable();',
            'anyArtilleryPiecesLeft': 'return artilleryAvailable();'}),
    ]
    # Keep the original parameter names except the two transport declarations, whose
    # headers leave their arguments unnamed.
    signatures = {
        'sendGameEventToAllConnected': 'void sendGameEventToAllConnected(GameEvent* event)',
        'sendGameEventIfConnected': 'void sendGameEventIfConnected(unsigned int playerId, GameEvent* event)',
        'getSAI': 'SAI* getSAI(int side)',
    }
    for base, relative, name, methods in specs:
        header += ['struct ' + name + ' : ' + base + ' {']
        decls = list(helpers.methods(base, relative))
        for method, declaration in decls:
            declaration = signatures.get(method, declaration)
            implementation = methods.get(method, 'unexpected("' + base + '::' + method + '");')
            header += [declaration + ' override { ' + implementation + ' }']
        header += ['};']
    (out / 'request_observers.h').write_text('\n'.join(header) + '\n')
    actual = ['// [TEMP] Verbatim production bodies; no statement substitution.',
              '#include "request_observers.h"', 'namespace dice { namespace hfe {',
              'extern IBase* squadManager;']
    actual += [body(*s) for s in selected]
    actual += ['namespace ai {']
    for name in ['Artillery', 'Uav', 'Supply', 'VehicleDrop']:
        actual += [body(AI + 'Main/AIEventCourier.cpp',
                        r'int AIEventCourier::event_received' + name + r'Request\(')]
    for name in ['Artillery', 'Uav', 'Supply', 'VehicleDrop']:
        actual += [body(AI + 'AIStrategic/SAI.cpp', r'bool SAI::playerRequests' + name + r'\(')]
    for name in ['appliedForCommander', 'acceptedCommander', 'resignAsCommander']:
        actual += [body(AI + 'Main/AIEventCourier.cpp', r'void AIEventCourier::event_' + name + r'\(')]
    actual += [body(AI + 'AIStrategic/SAI.cpp', r'void SAI::setPlayerIsCommander\(')]
    actual += ['} } }']
    (out / 'request_actual.cpp').write_text('\n'.join(actual) + '\n')
    (out / 'request_sources.json').write_text(json.dumps(records, indent=2) + '\n')


def main():
    from hosted_fixture_build import compile_fixture, run
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('build', type=Path)
    arguments(p)
    a = p.parse_args()
    configure(a)
    build = a.build.resolve()
    for image in ((0, 1) if a.image is None else (a.image,)):
        out = build / ('commander-requests-' + str(image))
        out.mkdir(parents=True, exist_ok=True)
        generate(out)
        sources = [out / 'request_actual.cpp', ROOT / 'Code/Tests/commander_requests_runtime.cpp',
                   BF2 / 'AI/AIInterface/Main/AIEventListener.cpp', BF2 / 'Game/Common/GameEvent.cpp',
                   BF2 / 'Game/GameEvents/IssueSquadOrderEvent.cpp', BF2 / 'Game/GameEvents/UAVEvent.cpp',
                   BF2 / 'Game/GameEvents/ArtilleryEvent.cpp', BF2 / 'Game/GameEvents/SupplyDropEvent.cpp',
                   BF2 / 'Game/GameEvents/DropVehicleEvent.cpp',
                   BF2 / 'Game/GameEvents/CommanderEvent.cpp',
                   BF2 / 'Core/SettingsRepostitory.cpp', BF2 / 'Core/StringUtil.cpp',
                   BF2 / (AI + 'Main/AIRandom.cpp')]
        exe = compile_fixture(out, sources, image, a.cxx, a.nm)
        output = run(([a.runner] if a.runner else []) + [exe])
        (out / 'result.txt').write_text(output)
        print('DEDICATED=' + str(image) + ': ' + output.strip(), flush=True)

if __name__ == '__main__':
    main()
