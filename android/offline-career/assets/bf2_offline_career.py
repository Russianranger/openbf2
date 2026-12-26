# OpenBF2 Android local career admin module. Embedded Python 2.3 compatible.
# [CHOSEN] Local weapon records and ten Basic Combat badges, completed offline bot rounds only.
# Retail award IDs / basic criteria match BF2's kit combat badge definitions.
import posix
import sys
import time
import host

_session = None
_round = None
_pending = {}
_retry_frames = 0
_player = None
_saw_bots = False
_ready = False
_prior_awards = {}
_awarded = {}
_kit_kills = {}
_next_retry = 0.0
_retry_left = 0
_applied_player = None
_invalid_round = False
# kit suffix -> (retail medal ID, enemy kills in this round)
_BADGES = {'at': (1031120, 10), 'assault': (1031119, 5),
           'engineer': (1031105, 10), 'medic': (1031113, 10),
           'specops': (1031115, 5), 'support': (1031121, 10),
           'sniper': (1031109, 10)}


# The installed mod supplies its own object -> BFHQ category table. A small
# fallback keeps the basic badges usable on installations missing stats modules.
_weapon_types = {'kni_knife': 10, 'c4_explosives': 11, 'usmin_claymore': 12,
                 'at_mine': 15, 'uspis_92fs': 5, 'rupis_baghira': 5, 'chpis_qsz92': 5,
                 'uspis_92fs_silencer': 5, 'rupis_baghira_silencer': 5, 'chpis_qsz92_silencer': 5}
# Pistol, knife, explosive ordnance. Hand grenades do not count as mines.
_WEAPON_BADGES = {5: (1031619, 5), 10: (1031406, 7), 11: (1032415, 5),
                  12: (1032415, 5), 15: (1032415, 5)}
_weapons = {}
_weapon_kills = {}
_equipped = None
_since = 0.0


def _load_types():
    try:
        from bf2.stats.constants import weaponTypeMap
        for name in weaponTypeMap:
            _weapon_types[name.lower()] = weaponTypeMap[name]
    except Exception:
        sys.stderr.write('Offline career: using basic weapon categories\n')


def _record(weapon):
    if weapon is None:
        return None
    name = getattr(weapon, 'templateName', '')
    if not name or len(name) > 64:
        return None
    name = name.lower()
    kind = _weapon_types.get(name)
    if type(kind) != int or kind < 0 or kind >= 19:
        return None
    if name not in _weapons:
        if len(_weapons) >= 128:
            return None
        for c in name:
            if c not in 'abcdefghijklmnopqrstuvwxyz0123456789_.-':
                return None
        # Keep only validated primitive values. Engine object wrappers expire.
        _weapons[name] = [kind, 0, 0, 0]  # category, kills, deaths, milliseconds
    return _weapons[name]


def _switch(weapon):
    global _equipped, _since
    if weapon is None and _equipped is None:
        return
    now = host.timer_getWallTime()
    if _equipped is not None and now > _since:
        _equipped[3] += int(1000 * min(86400.0, now - _since))
    _equipped = _record(weapon)
    _since = now


def _change_weapon(player, before, after):
    if _round and _ready and not _invalid_round and player is not None and player.index == _player:
        _switch(after)


def _holster(player, *unused):
    if _round and player is not None and player.index == _player:
        _switch(None)


def _current_weapon():
    # Selection can precede Playing, a late join or a revive. Only sample the
    # local player's primary slot on those transitions, never on every tick.
    try:
        weapon = host.pmgr_p_get('weapon', _player, 0)
    except Exception:
        weapon = None
    _switch(weapon)


def _deployed(player, *unused):
    if player is None:
        return
    previous = _player
    _on_player(player)
    if _round and previous == _player and player.index == _player and _ready and not _invalid_round:
        _current_weapon()


def _award(local, award, total, needed):
    if total >= needed and award not in _prior_awards and award not in _awarded:
        host.sgl_sendMedalEvent(local, award, 1)
        _awarded[award] = int(time.time())


def _active_session():
    try:
        reader = open(CAREER_HOME + '/active', 'r')
        try:
            return reader.readline(80).strip()
        finally:
            reader.close()
    except IOError:
        return None


def _authorized():
    return _session and _session == _active_session()


def _round_id():
    random = open('/dev/urandom', 'rb')
    try:
        raw = random.read(16)
        if len(raw) != 16:
            raise IOError('could not allocate a career round ID')
        return ''.join(['%02x' % ord(raw[i:i+1]) for i in range(16)])
    finally:
        random.close()


def _refresh():
    global _ready
    state = host.offline_careerState()
    _ready = state is not None
    if state is not None:
        for award, level in state[2]:
            if level > 0:
                _prior_awards[award] = level
    return _ready


def _local_player():
    global _saw_bots, _invalid_round
    local = []
    for player in host.pmgr_getPlayers():
        if host.pmgr_p_get('ai', player):
            if host.pmgr_p_get('team', player) in (1, 2):
                _saw_bots = True
        elif host.pmgr_p_get('remote', player):
            # A peer's presence disqualifies the round; this is a device career.
            _invalid_round = True
            return None
        elif host.pmgr_p_get('team', player) in (1, 2):
            local.append(player)
    if len(local) == 1:
        return local[0]
    return None


def _arm_retry():
    global _retry_left, _next_retry
    _retry_left = 30
    _next_retry = 0.0


def _apply(force=False):
    global _player, _applied_player, _retry_left
    if not _authorized():
        return
    player = _local_player()
    if player is not None:
        if force or player != _applied_player:
            if host.offline_applyCareer(player):
                _applied_player = player
        if _round is not None and _player is None:
            _player = player
            if _ready:
                _current_weapon()
        if _applied_player == player and _ready:
            _retry_left = 0


def _kit_type(player):
    # Query the carried kit at the kill event, not the selected deploy-screen kit.
    # Unknown/mod kits are not guessed from a substring or weapon class.
    kit = host.pmgr_p_get('kit', player)
    if kit is None:
        return None
    parts = kit.templateName.lower().split('_')
    if len(parts) == 2 and parts[0] in ('us', 'mec', 'ch', 'eu') and parts[1] in _BADGES:
        return parts[1]
    return None


def _on_killed(victim, attacker, weapon, assists, obj):
    global _player
    if not _round or not _ready or _invalid_round or victim is None:
        return
    try:
        if victim.index == _player:
            if (_equipped is not None and attacker is not None
                and host.pmgr_p_get('ai', attacker.index)
                and host.pmgr_p_get('team', attacker.index) in (1, 2)
                and host.pmgr_p_get('team', attacker.index) != host.pmgr_p_get('team', _player)):
                _equipped[2] += 1
            _switch(None)
            return
        if attacker is None:
            return
        # Almost every death in a bot match has an AI attacker. Reject it before
        # filesystem access, player enumeration, or querying a carried kit.
        if host.pmgr_p_get('ai', attacker.index) or host.pmgr_p_get('remote', attacker.index):
            return
        if _player is not None and attacker.index != _player:
            return
        if not _authorized():
            return
        local = _local_player()
        if local is None or attacker.index != local or victim.index == local:
            return
        if _player is None:
            _player = local
        if local != _player or not host.pmgr_p_get('ai', victim.index):
            return
        if (host.pmgr_p_get('team', victim.index) not in (1, 2) or
            host.pmgr_p_get('team', victim.index) == host.pmgr_p_get('team', local)):
            return
        # Delayed damage belongs to the cause of death, never a later selection.
        row = _record(weapon)
        if row is not None:
            row[1] += 1
            if row[0] in _WEAPON_BADGES:
                award, needed = _WEAPON_BADGES[row[0]]
                _weapon_kills[award] = _weapon_kills.get(award, 0) + 1
                _award(local, award, _weapon_kills[award], needed)
        kit = _kit_type(local)
        if kit is None:
            return
        _kit_kills[kit] = _kit_kills.get(kit, 0) + 1
        award, needed = _BADGES[kit]
        _award(local, award, _kit_kills[kit], needed)
    except Exception:
        sys.stderr.write('Offline career kill: %s\n' % (sys.exc_info()[1],))


def _on_player(player, *unused):
    # Connect / spawn / team changes cover first deployment and every respawn.
    global _saw_bots, _invalid_round
    try:
        if host.pmgr_p_get('ai', player.index):
            if _round and host.pmgr_p_get('team', player.index) in (1, 2):
                _saw_bots = True
            return
        if host.pmgr_p_get('remote', player.index):
            if _round:
                _invalid_round = True
            return
        _arm_retry()
        _apply(True)
    except Exception:
        sys.stderr.write('Offline career deploy: %s\n' % (sys.exc_info()[1],))


def _save_pending():
    for key in list(_pending.keys()):
        score, kills, deaths, awards, weapons = _pending[key]
        base = CAREER_HOME + '/receipts/' + key
        writer = open(base + '.tmp', 'w')
        try:
            writer.write('3 %d %d %d\n' % (score, kills, deaths))
            ids = list(awards.keys())
            ids.sort()
            for award in ids:
                writer.write('A %d 1 %d\n' % (award, awards[award]))
            names = list(weapons.keys())
            names.sort()
            for name in names:
                kind, frags, lost, millis = weapons[name]
                if frags or lost or millis:
                    writer.write('W %d %s %d %d %d\n' % (kind, name, frags, lost,
                                                       min(millis, 2147483647)))
            writer.flush()
            posix.fsync(writer.fileno())
        finally:
            writer.close()
        posix.rename(base + '.tmp', base + '.round')
        # Receipts are stable and idempotent: retries never invent another ID.
        # Retain awards in memory until Java's transactional import catches up.
        for award in awards:
            _prior_awards[award] = 1
        del _pending[key]


def _status(status):
    global _weapons, _weapon_kills, _equipped
    global _round, _player, _saw_bots, _awarded, _kit_kills, _applied_player, _invalid_round
    if not _authorized():
        return
    try:
        if status == 1 and _round is None:  # Playing
            _refresh()
            _round = _round_id()
            _player = None
            _saw_bots = False
            _invalid_round = False
            _applied_player = None
            _awarded = {}
            _kit_kills = {}
            _weapons = {}
            _weapon_kills = {}
            _equipped = None
            _arm_retry()
            _apply(True)
        elif status == 2 and _round is not None:  # EndGame
            player = _local_player()
            if _ready and _saw_bots and not _invalid_round and player is not None and player == _player:
                _switch(None)
                _pending[_round] = (host.pmgr_getScore(player, 'score'),
                    host.pmgr_getScore(player, 'kills'), host.pmgr_getScore(player, 'deaths'),
                    dict(_awarded), _weapons)
            _round = None
            _save_pending()
            _refresh()
            _apply(True)
        elif status == 3 or status == 5:  # PreGame / Restart: interrupted round discarded
            _round = None
            _player = None
            _awarded = {}
            _kit_kills = {}
            _weapons = {}
            _weapon_kills = {}
            _equipped = None
            _applied_player = None
    except Exception:
        sys.stderr.write('Offline career status: %s\n' % (sys.exc_info()[1],))


def init():
    global _session
    _session = _active_session()
    if _session:
        _load_types()
        host.registerGameStatusHandler(_status)
        host.registerHandler('PlayerKilled', _on_killed, 1)
        host.registerHandler('PlayerConnect', _on_player, 1)
        host.registerHandler('PlayerChangeWeapon', _change_weapon, 1)
        host.registerHandler('PlayerSpawn', _deployed, 1)
        host.registerHandler('PlayerRevived', _deployed, 1)
        host.registerHandler('EnterVehicle', _holster, 1)
        host.registerHandler('ExitVehicle', _deployed, 1)
        host.registerHandler('PlayerDeath', _holster, 1)
        host.registerHandler('PlayerDisconnect', _holster, 1)
        host.registerHandler('PlayerChangeTeams', _on_player, 1)
        _arm_retry()
        path = CAREER_HOME + '/registered'
        writer = open(path + '.tmp', 'w')
        try:
            writer.write(_session + '\n')
            writer.flush()
            posix.fsync(writer.fileno())
        finally:
            writer.close()
        posix.rename(path + '.tmp', path)


def update():
    global _retry_frames, _next_retry, _retry_left, _applied_player
    if _pending:
        if _retry_frames:
            _retry_frames = _retry_frames - 1
        else:
            try:
                _save_pending()
                _refresh()
            except (IOError, OSError):
                _retry_frames = 300
    # No per-frame filesystem I/O or regular setter traffic after initial apply.
    # Late local connect/spawn/team-change events start another bounded retry.
    if _retry_left:
        try:
            now = host.timer_getWallTime()
            if now >= _next_retry:
                _next_retry = now + 1.0
                _retry_left = _retry_left - 1
                if _authorized():
                    if not _ready and _refresh():
                        _applied_player = None
                    _apply()
                else:
                    _retry_left = 0
        except Exception:
            sys.stderr.write('Offline career update: %s\n' % (sys.exc_info()[1],))


def shutdown():
    global _round, _session, _retry_left
    if _session:
        host.unregisterGameStatusHandler(_status)
    _round = None
    _session = None
    _retry_left = 0
    if _pending:
        _save_pending()
