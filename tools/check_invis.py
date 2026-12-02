#!/usr/bin/env python3
"""Check the invisibility rules of the port (engine/main/dtuinvis.h) in the game.

  python -I tools/check_invis.py --exe build-rel/engine/main/ascent.exe --game E:/UNDAMONTAN/DTU [--datadir DIR]

Each case is one run on YPINN at 30 frames a second with -chartest and one
press of the attack key at frame 30 (-testmove). The
test command invis writes the state to the character log: the effect bits
16 and 17, hidden (the creatures do not see the player), weak (the weak
invisibility), the seconds left of the minute and the armor id of the cloak.
The cases:

- the Cloak of Invisibility (armor 46): visible for one minute after an
  attack, then invisible again,
- the Chameleon Cloak (armor 44): weak for one minute after an attack,
- the spell Invisibility: an attack ends it,
- the spell Improved Invisibility: weak after an attack,
- the Potion of Invisibility (misc 83): an attack ends it,
- a change of the cloak keeps the minute,
- a new cast of Invisibility ends the minute,
- a save and a load keep the seconds left of the minute,
- -originvis: the rules of 1.3 (no minute).

The test writes only in a new temporary directory. Returns 1 on an error.
"""
import argparse
import concurrent.futures
import os
import re
import shutil
import subprocess
import sys
import tempfile

FPS = 30
MINUTE = 60 * FPS
INVIS = re.compile(r"invis: bits 0x([0-9a-f]+) hidden (\d) weak (\d) exposed (\d+) cloak (-?\d+)")

WEAPON = ["4:class=2", "5:give=5.18", "6:current=5.18"]		# a fighter with a dagger in the hand
# The attack: one press of the attack key at frame 30 (-testmove, as tools/check_attack_rate.py)
ATTACK = ["-testmove", "wait:30,attack:1"]
CLOAK = ["10:give=15.46", "12:equip=15.46"]
CHAMELEON = ["10:give=15.44", "12:equip=15.44"]

# (name, commands, extra options, expected states in the order of the invis
# commands: (bits, hidden, weak, exposed) with None for any value, exposed
# "+" for more than 0)
CASES = [
    ("cloak of invisibility", CLOAK + ["20:invis", "40:invis", "%d:invis" % (30 + MINUTE + 30)], [],
     [(0x20000, 1, 0, 0), (0x20000, 0, 0, "+"), (0x20000, 1, 0, 0)]),
    ("chameleon cloak", CHAMELEON + ["20:invis", "40:invis", "%d:invis" % (30 + MINUTE + 30)], [],
     [(0x10000, 1, 0, 0), (0x10000, 0, 1, "+"), (0x10000, 1, 0, 0)]),
    ("spell invisibility", ["10:cast=26", "20:invis", "40:invis", "%d:invis" % (30 + MINUTE + 30)], [],
     [(0x20000, 1, 0, 0), (0, 0, 0, 0), (0, 0, 0, 0)]),
    ("spell improved invisibility", ["10:setlevel=7", "11:cast=24", "20:invis", "40:invis", "%d:invis" % (30 + MINUTE + 30)], [],
     [(0x10000, 1, 0, 0), (0x10000, 0, 1, "+"), (0x10000, 1, 0, 0)]),
    ("potion of invisibility", ["10:give=16.83", "12:use=16.83", "20:invis", "40:invis"], [],
     [(0x20000, 1, 0, 0), (0, 0, 0, 0)]),
    ("change of cloak", ["10:give=15.46"] + CHAMELEON + ["40:invis", "50:equip=15.46", "60:invis",
                                                        "%d:invis" % (30 + MINUTE - 60), "%d:invis" % (30 + MINUTE + 30)], [],
     [(0x10000, 0, 1, "+"), (0x20000, 0, 0, "+"), (0x20000, 0, 0, "+"), (0x20000, 1, 0, 0)]),
    ("new cast", CLOAK + ["40:invis", "50:cast=26", "60:invis"], [],
     [(0x20000, 0, 0, "+"), (0x20000, 1, 0, 0)]),
    ("save and load", CLOAK + ["330:save=3", "360:load=3", "420:invis", "%d:invis" % (30 + MINUTE + 120)], [],
     [(0x20000, 0, 0, "+"), (0x20000, 1, 0, 0)]),
    ("rules of 1.3", CLOAK + ["20:invis", "32:invis"], ["-originvis"],
     [(0x20000, 1, 0, 0), (0, 0, 0, 0)]),
]


def run(a, tmp, name, cmds, extra):
    d = os.path.join(tmp, re.sub(r"\W+", "_", name))
    os.makedirs(d, exist_ok=True)
    log = os.path.join(d, "char.log")
    cmds = sorted(cmds, key=lambda c: int(c.split(":")[0]))
    last = max(int(c.split(":")[0]) for c in cmds)
    cmd = [os.path.abspath(a.exe), "-datadir", a.game]
    for dd in a.datadir:
        if os.path.isdir(dd):
            cmd += ["-datadir", dd]
    cmd += ["-nomovies", "-mute", "-hidden", "-nolog", "-userdir", d, "-fixedfps", str(FPS), "-level", "YPINN",
            "-frames", str(last + 30), "-charlog", log, "-chartest", ",".join(cmds)] + ATTACK + extra
    try:
        subprocess.run(cmd, capture_output=True, timeout=a.timeout, cwd=d)
    except subprocess.TimeoutExpired:
        return None, "timeout"
    if not os.path.exists(log):
        return None, "no character log"
    return open(log, encoding="latin-1").read(), None


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--exe", required=True)
    ap.add_argument("--game", required=True, help="the original game directory")
    ap.add_argument("--datadir", action="append", default=[], help="another data directory")
    ap.add_argument("--timeout", type=int, default=300)
    ap.add_argument("--jobs", type=int, default=5, help="runs at the same time")
    ap.add_argument("--keep", action="store_true", help="keep the temporary directory")
    a = ap.parse_args()
    if not os.path.isdir(a.game):
        print("check_invis: no game directory %s" % a.game)
        return 1
    tmp = tempfile.mkdtemp(prefix="ascent_invis_")
    errors = 0
    try:
        # the runs at the same time, each in its own directory
        with concurrent.futures.ThreadPoolExecutor(max_workers=a.jobs) as pool:
            runs = list(pool.map(lambda c: run(a, tmp, c[0], WEAPON + c[1], c[2]), CASES))
        for (name, cmds, extra, want), (text, err) in zip(CASES, runs):
            if err:
                print("FAIL %s: %s" % (name, err))
                errors += 1
                continue
            got = [(int(m.group(1), 16), int(m.group(2)), int(m.group(3)), int(m.group(4))) for m in INVIS.finditer(text)]
            bad = len(got) != len(want)
            for g, w in zip(got, want):
                for k in range(4):
                    if w[k] is None:
                        continue
                    if w[k] == "+":
                        bad |= not g[k] > 0
                    else:
                        bad |= g[k] != w[k]
            print("%s %s: %s" % ("FAIL" if bad else "ok  ", name, got))
            if bad:
                print("     expected %s" % (want,))
                for ln in text.splitlines():
                    if "invis" in ln:
                        print("     | " + ln)
                errors += 1
    finally:
        if a.keep:
            print("kept %s" % tmp)
        else:
            shutil.rmtree(tmp, ignore_errors=True)
    print("check_invis: %d cases, %d failed" % (len(CASES), errors))
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
