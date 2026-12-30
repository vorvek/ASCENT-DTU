#!/usr/bin/env python3
"""Write a CSV of item-operated doors for ASCENT-DTU 1.2 with default settings.

    python -I tools/key_doors.py PATH/TO/data

One row per physical door and item. See docs/re/key-doors.md for sources,
script checks and the separate wall puzzles.
"""
import argparse
import csv
import os
import re
import sys
from collections import Counter

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.dont_write_bytecode = True
import egg
import lvl
import sidefiles
from lang_extract import Data, mission_levels

MISC, WEAPON = 16, 5
DOOR, LOCKED, AUTO = 2, 8, 16
OPEN_DOOR, TOGGLE_LOCK = 1, 8

# Name changes in dtutblfix, dtuitemfix, dtuscript and dtudragon.
NAMES = {(WEAPON, 73): "Dwarven Scimitar", (MISC, 66): "Black Gem Key",
         (MISC, 28): "Key to Xabash's Chamber", (MISC, 43): "Jailer's Key"}


def item_names(raw):
    text = egg.decode_bin(raw)[1].decode("latin-1")
    names = {}
    for kind, tag in ((MISC, 'OBJECT'), (WEAPON, 'WEAPON')):
        lines = re.findall(r'(?im)^\s*@?\$' + tag + r'\b[^\n]*', text)
        for i, line in enumerate(lines):
            values = re.findall(r'\b(?:name|weapon_name)\s*=\s*("[^"]*"|\S+)', line.split(';')[0])
            if values:
                names[kind, i] = values[-1].strip('"')
    names.update(NAMES)
    return names


def faces(level, seg, side):
    front = level.segments[seg]
    other = front['children'][side]
    if other < 0:
        raise ValueError(f"{level.name} {seg}.{side} has no other side")
    back = level.segments[other]
    rev = back['children'].index(seg)
    a = front['sides'][side]['wall_num']
    b = back['sides'][rev]['wall_num']
    if min(a, b) < 0 or any(level.walls[i]['type'] != DOOR for i in (a, b)):
        raise ValueError(f"{level.name} {seg}.{side} is not a paired door")
    return a, b, other, rev


def locks(triggers, traps):
    for i, t in enumerate(triggers):
        if t['need_item_class'] < 0:
            continue
        j = t['first_trap']
        seen = set()
        while j != -1 and j not in seen:
            seen.add(j)
            trap = traps[j]
            if trap['flags'] & TOGGLE_LOCK:
                yield i, t, j, trap
            j = trap['next_trap']


def doors(data, name):
    level = lvl.Level(data.load(name + '.LV2') or data.load(name + '.LVL'), name)
    names = item_names(data.load(name + '.BIN'))
    triggers = sidefiles.parse_tig(data.load(name + '.TIG'))[2]
    traps = sidefiles.parse_tap(data.load(name + '.TAP'))[1]
    result = {}

    def add(kind, item, seg, side, source, trap, take, opens, dragon=False):
        a, b, other, rev = faces(level, seg, side)
        key = (kind, item, min(a, b), max(a, b))
        flags = level.walls[a]['flags']
        row = dict(level=name, item_class=kind, item_id=item, item=names[kind, item],
                   target=f"{seg}.{side}", reverse=f"{other}.{rev}", wall=a, reverse_wall=b,
                   locked=bool(flags & LOCKED) or dragon,
                   reverse_locked=bool(level.walls[b]['flags'] & LOCKED) or dragon,
                   auto_close=bool(flags & AUTO), consumed=bool(take), action_opens=opens,
                   triggers=source, trap=trap, charges='' if dragon else traps[trap]['charges'])
        if key in result:
            old = result[key]
            if any(row[k] != old[k] for k in row if k != 'triggers'):
                raise ValueError(f"Different actions on {name} {seg}.{side}")
            old['triggers'] += ' / ' + source
        else:
            result[key] = row

    for i, t, j, p in locks(triggers, traps):
        kind, item = t['need_item_class'], t['need_item_id']
        if name == 'BEHOLDER' and (t['seg'], t['side'], kind, item) == (786, 4, MISC, 27):
            item = 28
        add(kind, item, p['seg'], p['side'], f"{i} at {t['seg']}.{t['side']}", j,
            t['take_item'], bool(p['flags'] & OPEN_DOOR))
    if name == 'DROW2':
        add(MISC, 43, 481, 0, 'dtudragon at 481', '', False, True, dragon=True)
    return result.values()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("data")
    args = parser.parse_args()
    data = Data([args.data])
    levels = mission_levels(data)
    if not levels:
        parser.error("Missing or empty DTU.MSN")
    rows = [r for n in levels if n not in ('MADLANDS', 'PLAYGRND') for r in doors(data, n)]
    if not rows:
        parser.error("No item-operated doors found")
    counts = Counter((r['level'], r['item_class'], r['item_id']) for r in rows if r['locked'])
    for r in rows:
        r['locks_in_level_for_item'] = counts[r['level'], r['item_class'], r['item_id']]
    writer = csv.DictWriter(sys.stdout, fieldnames=list(rows[0]), lineterminator='\n')
    writer.writeheader()
    writer.writerows(rows)


if __name__ == '__main__':
    main()
