"""Production career hook fixture; compatible with embedded Python 2.3 and 3.x.
Usage: python android_offline_career.py EMPTY_DIRECTORY ASSET_DIRECTORY
The host double models actual event signatures, local kit objects and ledger reads.
"""
import posix
import sys


class Obj:
    def __init__(self, name):
        self.templateName = name


class Player:
    def __init__(self, index):
        self.index = index


class Host:
    def __init__(self):
        self.handlers = {}
        self.awards = []
        self.applied = []
        self.prior = []
        self.enabled = True
        self.clock = 0.0

    def registerGameStatusHandler(self, callback):
        self.callback = callback

    def unregisterGameStatusHandler(self, callback):
        assert callback == self.callback
        self.callback = None

    def registerHandler(self, name, callback, always):
        assert always == 1
        self.handlers[name] = callback

    def pmgr_getPlayers(self):
        return list(self.players.keys())

    def pmgr_p_get(self, key, player, slot=None):
        if key == 'weapon':
            assert slot == 0
            return self.players[player].get(key)
        return self.players[player][key]

    def pmgr_getScore(self, player, key):
        return self.players[player][key]

    def offline_careerState(self):
        if self.enabled:
            return (500, 2, self.prior)
        return None

    def offline_applyCareer(self, player):
        if self.enabled:
            self.applied.append(player)
            self.players[player]['rank'] = 2
            self.players[player]['unlock_tiers'] = [0, 1, 0, 0, 0, 0, 0]
            return 1
        return 0

    def sgl_sendMedalEvent(self, player, award, level):
        assert player == 2 and level == 1
        self.awards.append((award, level))

    def timer_getWallTime(self):
        self.clock += 2.0
        return self.clock


def save(path, data):
    stream = open(path, 'w')
    stream.write(data)
    stream.close()


def read_receipts():
    result = []
    for item in posix.listdir(receipts):
        assert item.endswith('.round') and len(item) == 38
        data = open(receipts + '/' + item, 'r')
        try:
            result.append(data.read().strip())
        finally:
            data.close()
    result.sort()
    return result


def kill(victim=0, attacker=2):
    host.handlers['PlayerKilled'](Player(victim), Player(attacker), Obj('weapon'), [], None)


def begin():
    host.callback(3)
    host.callback(1)


store = sys.argv[1]
receipts = store + '/receipts'
posix.mkdir(receipts)
host = Host()
host.players = {
    0: {'ai': 1, 'remote': 1, 'team': 1, 'score': 500, 'kills': 60, 'deaths': 0},
    2: {'ai': 0, 'remote': 0, 'team': 2, 'score': -3, 'kills': 1, 'deaths': 4,
        'kit': Obj('US_Assault')},
}
sys.modules['host'] = host
sys.path.insert(0, sys.argv[2])
import bf2_offline_career as career
career.CAREER_HOME = store
save(store + '/active', 'first')
career.init()
assert open(store + '/registered', 'r').read().strip() == 'first'
# Career is delivered before first deploy, then again on spawn/team change/restart.
for event in ('PlayerConnect', 'PlayerSpawn', 'PlayerChangeTeams'):
    host.handlers[event](Player(2), None)
assert host.applied == [2, 2, 2]
assert host.players[2]['rank'] == 2
assert host.players[2]['unlock_tiers'] == [0, 1, 0, 0, 0, 0, 0]

# Verify all seven rules independently, case-insensitive stock kit attribution,
# exact threshold, same-round duplicate suppression and completed receipt rows.
begin()
# Once delivered, idle updates and bot-only events must do no session-file reads
# or repeat setter calls. This models a large bot roster producing many events.
original_active = career._active_session
def forbidden_active():
    raise AssertionError('unexpected session-file read')
career._active_session = forbidden_active
before_apply = len(host.applied)
for i in range(300):
    career.update()
    host.handlers['PlayerSpawn'](Player(0), None)
    kill(0, 0)
assert len(host.applied) == before_apply
career._active_session = original_active
for kit in ('at', 'assault', 'engineer', 'medic', 'specops', 'support', 'sniper'):
    award, threshold = career._BADGES[kit]
    host.players[2]['kit'] = Obj('Us_' + kit)
    n = len(host.awards)
    for i in range(threshold - 1):
        kill()
    assert len(host.awards) == n
    kill()
    assert host.awards[-1] == (award, 1)
    kill()
    assert len(host.awards) == n + 1
assert len(host.awards) == 7
host.callback(1)  # Duplicate Playing must not reset counters/round ID.
host.callback(2)
host.callback(2)
rows = read_receipts()
assert len(rows) == 1 and rows[0].split('\n')[0] == '3 -3 1 4'
assert len(rows[0].split('\n')) == 8
for row in rows[0].split('\n')[1:]:
    fields = row.split(' ')
    assert fields[0] == 'A' and int(fields[1]) in career._prior_awards
    assert fields[2] == '1' and int(fields[3]) > 0

# Previous-round awards (even pending Java import) never notify again.
begin()
host.players[2]['kit'] = Obj('US_Assault')
for i in range(8):
    kill()
assert len(host.awards) == 7
host.callback(5)
host.callback(2)
assert len(read_receipts()) == 1

# A fresh prior-award view plus rejection of suicides, team kills, other players,
# unrecognized custom templates, missing kit, and stale deploy selections.
career._prior_awards = {}
begin()
for i in range(10):
    kill(2, 2)
    kill(0, 0)
host.players[0]['team'] = 2
for i in range(10):
    kill()
host.players[0]['team'] = 1
for name in ('custom_US_Assault', 'US_Assault_Mod', ''):
    host.players[2]['kit'] = Obj(name)
    for i in range(10):
        kill()
host.players[2]['kit'] = None
kill()
assert len(host.awards) == 7
host.players[2]['kit'] = Obj('CH_Assault')
for i in range(4):
    kill()
host.players[2]['kit'] = Obj('MEC_Medic')
kill()
assert len(host.awards) == 7
host.players[2]['kit'] = Obj('CH_Assault')
kill()
assert host.awards[-1] == (1031119, 1) and len(host.awards) == 8
host.callback(5)  # In-round toast is discarded if the round is interrupted.
host.callback(2)
assert len(read_receipts()) == 1 and 1031119 not in career._prior_awards

# No credit for zero bots, spectator, remote human, two local humans or disabled scope.
for case in ('no_ai', 'spectator', 'remote', 'two_local', 'disabled'):
    backup = dict(host.players)
    host.players[2] = dict(host.players[2])
    if case == 'no_ai':
        del host.players[0]
    elif case == 'spectator':
        host.players[2]['team'] = 0
    elif case == 'remote':
        host.players[2]['remote'] = 1
    elif case == 'two_local':
        host.players[3] = dict(host.players[2])
    else:
        host.enabled = False
    begin()
    host.callback(2)
    assert len(read_receipts()) == 1
    host.players = backup
    host.enabled = True

# The store can temporarily fail during Playing; a bounded retry reads it again
# and delivers rank/unlocks once it recovers, without waiting for another round.
host.enabled = False
begin()
assert not career._ready
host.enabled = True
career.update()
assert career._ready and career._retry_left == 0
host.callback(5)

# Final write failure retries same round+award exactly once, even after new round begins.
host.players[2].update({'team': 2, 'score': 162, 'kills': 8, 'deaths': 1, 'kit': Obj('US_Assault')})
begin()
for i in range(5):
    kill()
posix.rename(receipts, receipts + '.offline')
host.callback(2)
assert len(career._pending) == 1
pending_key = list(career._pending.keys())[0]
posix.rename(receipts + '.offline', receipts)
career.update()
career.update()
assert not career._pending and len(read_receipts()) == 2
assert pending_key + '.round' in posix.listdir(receipts)

# A cancelled/replaced session cannot finish another session's round.
begin()
save(store + '/active', 'second')
host.callback(2)
assert len(read_receipts()) == 2
career.shutdown()
assert host.callback is None
# A new interpreter/module lifecycle loads prior awards from authoritative storage.
save(store + '/active', 'third')
host.prior = [(1031119, 1)]
career._prior_awards = {}
career.init()
begin()
count = len(host.awards)
for i in range(6):
    kill()
assert len(host.awards) == count
career.shutdown()
sys.stdout.write('OK: 7 real kit badge thresholds; HUD events; prior/duplicate/abort; local bot scope; atomic retry; deploy and restart grants\n')

# The module uses the imported mod's categories, preserving exact template names.
host.prior = [(1031119, 1)]
career.init()
career._weapon_types['test_rifle'] = 0
career._weapon_types['test_grenade'] = 13
host.players[2]['weapon'] = Obj('Test_Rifle')
host.players[2]['kit'] = Obj('US_Assault')
begin()
before = len(host.awards)
switch = host.handlers['PlayerChangeWeapon']
assert career._equipped is career._weapons['test_rifle']
host.handlers['EnterVehicle'](Player(2), None)
assert career._equipped is None
host.handlers['ExitVehicle'](Player(2), None)
assert career._equipped is career._weapons['test_rifle']
del host.players[2]['weapon']
switch(Player(2), None, Obj('Test_Rifle'))
switch(Player(0), None, Obj('KNI_KNIFE'))
assert career._equipped is career._weapons['test_rifle']
host.handlers['PlayerKilled'](Player(2), Player(0), Obj('uspis_92fs'), [], None)
assert career._equipped is None
switch(Player(2), None, Obj('KNI_KNIFE'))
for name, needed, award in [('uspis_92fs', 5, 1031619), ('kni_knife', 7, 1031406)]:
    for i in range(needed - 1):
        career._on_killed(Player(0), Player(2), Obj(name), [], None)
    assert award not in career._awarded
    career._on_killed(Player(0), Player(2), Obj(name), [], None)
    assert host.awards[-1] == (award, 1)
for i in range(5):
    career._on_killed(Player(0), Player(2), Obj('test_grenade'), [], None)
assert 1032415 not in career._awarded
for name in ('usmin_claymore', 'at_mine', 'c4_explosives', 'at_mine', 'c4_explosives'):
    career._on_killed(Player(0), Player(2), Obj(name), [], None)
assert host.awards[-1] == (1032415, 1)
assert len(host.awards) == before + 3
assert career._weapons['kni_knife'][1] == 7
assert career._weapons['test_rifle'][2] == 1
assert career._weapons['test_rifle'][3] > 0
host.players[0]['team'] = 2
career._on_killed(Player(0), Player(2), Obj('kni_knife'), [], None)
host.players[0]['team'] = 1
career._on_killed(Player(0), Player(2), None, [], None)
assert career._weapons['kni_knife'][1] == 7
host.callback(2)
rows = read_receipts()
assert len(rows) == 3
data = [item for item in rows if 'W 5 uspis_92fs ' in item][0]
assert 'W 5 uspis_92fs 5 0 0' in data and 'W 10 kni_knife 7 0 ' in data
assert 'W 0 test_rifle 0 1 ' in data and 'W 11 c4_explosives 2 0 0' in data
begin()
assert not career._weapons and career._equipped is None
switch(Player(2), None, Obj('test_rifle'))
host.callback(3)
host.callback(2)
assert read_receipts() == rows
career.shutdown()
sys.stdout.write('OK: selection timing, deaths, delayed kills, 3 weapon badges, abort and team exclusions\n')
