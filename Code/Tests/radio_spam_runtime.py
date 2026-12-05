#!/usr/bin/env python3
"""[TEMP] Headless native radio accounting check using verbatim production bodies.
Chosen typed lifetimes/transport/clock isolate submission, relay accounting and decay.
No startup, audio, sockets, live connections, revived-player callouts or gameplay.
"""
import argparse
import hashlib
import importlib.util
import json
from pathlib import Path
import re
from hosted_fixture_build import ROOT, BF2, compile_fixture, run, arguments, configure, source_text

def extract(relative, name):
    text=source_text(relative, name)
    match=re.search(r"^[^\n]*\b"+re.escape(name)+r"\([^;]*?\)\s*(?:const\s*)?\{",text,re.M)
    if not match: raise RuntimeError((relative,name))
    start=match.start(); pos=match.end(); depth=1
    while depth:
        depth += (text[pos]=="{")-(text[pos]=="}"); pos+=1
    return text[start:pos],dict(path=relative,sha256=hashlib.sha256(text.encode()).hexdigest())

def generate(out):
    headers=["Game/GameLogic/Player.h","Game/GameLogic/GameLogic.h","Game/GameServer/GameServer.h",
             "Game/Common/ClientConnection.h","Game/Common/ServerConnection.h","Game/GameEvents/RadioMessageEvent.h",
             "Core/EventManager.h","Core/System.h","Game/GameServer/ServerInfo.h",
             "Game/GameLogic/VoiceMessages.h","Scene/Object/PlayerManager.h",
             "Game/Objects/Fx/PersistentExplosionEffectManager.h"]
    lines=['// [TEMP] Typed observers; unrelated calls abort.','#pragma once',
           '#include <algorithm>','#include <array>','#include <bitset>','#include <cmath>',
           '#include <cstdio>','#include <cstdlib>','#include <cstring>','#include <deque>',
           '#include <functional>','#include <list>','#include <map>','#include <memory>',
           '#include <set>','#include <sstream>','#include <string>','#include <vector>',
           '#define private public','#define protected public']
    lines+=['#include "'+str(BF2/h)+'"' for h in headers]
    lines+=['#undef protected','#undef private','using namespace dice::hfe;',
            '[[noreturn]] void unexpected(const char*);','struct RadioLogic : GameLogic {']
    interface=(BF2/"Game/IGameLogic.h").read_text()
    interface=re.sub(r"//[^\n]*","",interface)
    for declaration in re.findall(r"virtual\s+([^;{}]+?)\s*=\s*0\s*;",interface):
        declaration=" ".join(declaration.split())
        implementation="return false;" if re.search(r"\bisServer\s*\(",declaration) else 'unexpected("IGameLogic");'
        lines.append(declaration+" override { "+implementation+" }")
    lines+=['};']
    (out/"radio_observers.h").write_text("\n".join(lines)+"\n")
    actual=['// [TEMP] Exact current production method definitions.','#include "radio_observers.h"',
            'namespace dice { namespace hfe {','namespace {',
            'int clientConnectionState(IClientConnection*) { unexpected("connection state"); }',
            'bool chatSenderIsDown(GameServer::IEventWrapper&, world::IPlayer*) { unexpected("chat sender"); }',
            'bool chatReceiverIsDown(world::IPlayer*) { unexpected("chat receiver"); }',
            'GameEvent* createVerifyPlayerTeamEvent(world::IPlayer*, Player*) { unexpected("team verification"); }','}']
    selected=[
        ("Game/GameServer/GameServer.cpp",["GameServer::radioMessage","GameServer::radioMessageFromPlayer",
                                          "GameServer::playerMessageEvent"]),
        ("Game/GameLogic/Player.cpp",["Player::getIsThisASpam","Player::update","Player::resetSpamFilter",
            "Player::setRadioSpamFlagCount","Player::getRadioSpamFlagCount","Player::setRadioSpamBlockedFlagCount",
            "Player::getRadioSpamBlockedFlagCount","Player::setRadioSpamFilterFlagTimer","Player::getRadioSpamFilterFlagTimer"]),
        ("Game/GameEvents/RadioMessageEvent.cpp",["createRadioMessageReceivedEvent"])]
    records=[]
    for relative,names in selected:
        for name in names:
            definition,record=extract(relative,name); actual.append(definition)
            record.update(name=name,body=definition); records.append(record)
    actual+=['} }']
    (out/"radio_actual.cpp").write_text("\n".join(actual)+"\n")
    (out/"radio_sources.json").write_text(json.dumps(records,indent=2)+"\n")

def main():
    p=argparse.ArgumentParser(description=__doc__); p.add_argument("output",type=Path); arguments(p)
    a=p.parse_args(); configure(a)
    for image in ((0,1) if a.image is None else (a.image,)):
        out=a.output.resolve()/("radio-"+str(image)); out.mkdir(parents=True,exist_ok=True); generate(out)
        exe=compile_fixture(out,[out/"radio_actual.cpp",Path(__file__).with_suffix(".cpp")],image,a.cxx,a.nm)
        output=run(([a.runner] if a.runner else [])+[exe]); (out/"result.txt").write_text(output)
        print("DEDICATED="+str(image)+": "+output.strip(),flush=True)
if __name__=="__main__": main()
