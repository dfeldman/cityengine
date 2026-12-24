#!/usr/bin/env python3
"""tools/check-rooms.py — does any window show a room that skips the shared glass? (shaders/traced.gdshaderinc, "rooms behind glass")
A room's light comes from tr_room()/tr_sheet(), it goes to the screen by tr_window()/tr_behind(). Exit 1 and the lines where a building's shader
  - calls tr_pane() itself, or
  - gives something x tr_unexpose or tr_show() in a file that draws rooms, or
  - calls a room function (shop*, gw_room, lmRoom, roomMap) but nowhere tr_window or tr_behind.
Lamps, neon and signs that shine by themselves are right to use tr_unexpose: put  glass-ok  in a remark on the line.
In the game: shader.traced.TR_ROOM_DEBUG = 1 in tune/shaders.conf paints all that passes the shared glass magenta."""
import glob, os, re, sys
D = os.path.join(os.path.dirname(os.path.abspath(__file__)), '../shaders'); bad = []
NOT = {'traced', 'car-real', 'van', 'city-bike', 'moto', 'boat'}   # the shared code itself; vehicles have their own glass
ROOM = re.compile(r'\b(shop(Interior|Told|Hall|Upper|Numbered|RoomRayN?)|gw_room|lmRoom|roomMap)\s*\(')
SKIP_LIB = {'shop-interiors'}   # only defines rooms
for f in sorted(glob.glob(D + '/*.gdshaderinc')):
    name = os.path.basename(f).split('.')[0]; s = open(f).read()
    if name in NOT: continue
    rooms = bool(ROOM.search(s))
    if rooms and name not in SKIP_LIB and not re.search(r'\btr_(window|behind)\s*\(', s): bad.append((name, 0, 'draws rooms, never calls tr_window or tr_behind'))
    for i, l in enumerate(s.split('\n'), 1):
        code = l.split('//')[0]
        if 'glass-ok' in l: continue
        if re.search(r'\btr_pane\s*\(', code): bad.append((name, i, 'tr_pane: use tr_window'))
        if rooms and re.search(r'\btr_unexpose\b|\btr_show\s*\(', code): bad.append((name, i, 'x tr_unexpose: use tr_room, or mark it glass-ok'))
for b in bad: print('%s:%d  %s' % b)
print('rooms and glass:', 'all through the shared glass' if not bad else f'{len(bad)} to cure'); sys.exit(bool(bad))
