#!/usr/bin/env python3
"""Check of the walk through the narrow passage of YPINN (docs/re/physics.md 13.3).

Segment 192 of YPINN narrows to the opening into 191, a ramp that is 10.0
wide (segments 191 to 187 lead up to the door of 184). The walls of 192 come
to 4.85 of the axis at the opening. With the radius of 1.3 the body of a
half-elf female thief (archive hft, model 16 hftw_p.pof, walls at 4.97)
stops in front of the opening and cannot go up, while it can come down
(Dtu_fix_body_radius corrects it). With Improved physics the lift of the
capsule onto the ramp beyond the wall took all tries of the move, so the
player also stopped there with a human body (dtu_capsule_step).

Each case walks the player for 4 seconds and reads the end of the walk from
-movelog. The cases:

- hft up from the place of a saved game of a user (off the axis), Improved
  physics on, off, and turned off and on during the game (the test command
  improved=PJ, as the menu sets it): the player reaches segment 190. The
  turned setting ends the walk where the setting from the start ends it
  (within 1.0, the same segment).
- hft up with -origphys (the rules of 1.3): the player stops in 192.
- hmc (human male cleric, walls 4.59) up with -origphys and with Improved
  physics on: the player reaches segment 190 (1.3 lets a human pass).
- hft down from 190 into 192, Improved physics on and off.
- hmc and hft up with Boots of Speed (the saved game has them), Improved
  physics on, and hmc with -origphys: the player reaches segment 190.

    python -I tools/check_passage.py --exe build/engine/main/ascent.exe \\
        --datadir E:/UNDAMONTAN/DTU --datadir D:/dev/ASCENT/gamedata/cd/DTU \\
        --datadir D:/dev/ASCENT/gamedata/unpacked [--fps 30,60]

The archive hft is in gamedata/unpacked. A run without it is a failure (the
hand model of -bodylog must be of the archive of the case).
"""
import argparse
import os
import re
import shutil
import subprocess
import sys
import tempfile

# The place and the heading of the saved game of the user (YPINN segment
# 192, the view along -x and a little +z); the height comes from the floor.
SAVE_POS = "-59.43,-42,-94.33,273.87"
CENTER_UP = "-62,-42,-95,270"
DOWN = "-125,-22,-95,90"
BOOTS_POS = "-59.43,-42,-95.5,270"
BOOTS = "2:give=15.37.1,3:equip=15.37"      # Boots of Speed (armor 37)

MOVE = re.compile(r"^MOVE (\d+) t \S+ pos (\S+) (\S+) (\S+) seg (\d+)")
BODY = re.compile(r"^BODY \d+ .* hand \d+ (\S+) ")


def up(x, seg):
    return x < -115.0          # segment 190 spans x -135 to -115


def down(x, seg):
    return x > -75.0 and seg in (192, 193)


def stays(x, seg):
    return x > -75.0 and seg == 192


# (name, archive, place, options, chartest, test of the end)
CASES = [
    ("hft up, Improved physics on", "hft", SAVE_POS, ["-improved", "11"], None, up),
    ("hft up, Improved physics off", "hft", SAVE_POS, ["-improved", "01"], None, up),
    ("hft up, turned off in the game", "hft", SAVE_POS, ["-improved", "11"], "10:improved=1", up),
    ("hft up, turned on in the game", "hft", SAVE_POS, ["-improved", "01"], "10:improved=11", up),
    ("hft up, -origphys (1.3)", "hft", SAVE_POS, ["-origphys"], None, stays),
    ("hmc up, -origphys (1.3)", "hmc", CENTER_UP, ["-origphys"], None, up),
    ("hmc up, Improved physics on", "hmc", CENTER_UP, ["-improved", "11"], None, up),
    ("hmc up off the axis, Improved physics on", "hmc", SAVE_POS, ["-improved", "11"], None, up),
    ("hft down, Improved physics on", "hft", DOWN, ["-improved", "11"], None, down),
    ("hft down, Improved physics off", "hft", DOWN, ["-improved", "01"], None, down),
    # Boots of Speed (Haste, two times the thrust, as in the saved game):
    # the query of the move ends on the ramp, and before the correction of
    # dtu_capsule_step the lift onto it took each try (stopped at 30 frames
    # for each second)
    ("hmc up with Boots of Speed, -origphys (1.3)", "hmc", BOOTS_POS, ["-origphys"], BOOTS, up),
    ("hmc up with Boots of Speed, Improved physics on", "hmc", BOOTS_POS, ["-improved", "11"], BOOTS, up),
    ("hft up with Boots of Speed, Improved physics on", "hft", BOOTS_POS, ["-improved", "11"], BOOTS, up),
]
# The turned setting must give the moves of the setting from the start
SAME = [(2, 1), (3, 0)]


def run(args, d, fps, archive, pos, opts, chartest):
    user = os.path.join(d, "user")
    os.makedirs(user, exist_ok=True)
    mlog, blog = os.path.join(d, "move.log"), os.path.join(d, "body.log")
    cmd = [os.path.abspath(args.exe)]
    for dd in args.datadir:
        cmd += ["-datadir", dd]
    cmd += ["-nomovies", "-mute", "-hidden", "-nolog", "-userdir", user, "-level", "YPINN",
            "-archive", archive, "-fixedfps", str(fps), "-frames", str(fps * 5),
            "-testpos", pos, "-testmove", "wait:%d,forward:%d" % (fps // 2, fps * 4),
            "-movelog", mlog, "-bodylog", blog] + opts
    if chartest:
        cmd += ["-chartest", chartest]
    subprocess.run(cmd, capture_output=True, timeout=args.timeout, cwd=d)
    moves, hand = [], None
    try:
        with open(mlog, encoding="latin-1") as f:
            for ln in f:
                m = MOVE.match(ln)
                if m:
                    moves.append((int(m.group(1)), float(m.group(2)), float(m.group(3)), float(m.group(4)),
                                  int(m.group(5))))
        with open(blog, encoding="latin-1") as f:
            for ln in f:
                m = BODY.match(ln)
                if m:
                    hand = m.group(1)
    except OSError:
        pass
    return moves, hand


def main(argv=None):
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--exe", required=True)
    p.add_argument("--datadir", action="append", default=[])
    p.add_argument("--fps", default="30,60", help="frame rates, comma separated")
    p.add_argument("--keep", action="store_true")
    p.add_argument("--timeout", type=int, default=120)
    args = p.parse_args(argv)
    tmp = tempfile.mkdtemp(prefix="ascent_passage_")
    fails = 0
    try:
        for fps in [int(x) for x in args.fps.split(",")]:
            got = []
            for i, (name, archive, pos, opts, chartest, ok) in enumerate(CASES):
                moves, hand = run(args, os.path.join(tmp, "%d_%d" % (fps, i)), fps, archive, pos, opts, chartest)
                got.append(moves)
                if not moves:
                    print("FAIL %d fps, %s: no -movelog lines" % (fps, name))
                    fails += 1
                    continue
                if not hand or not hand.lower().startswith(archive):
                    print("FAIL %d fps, %s: the hand model is %s, not of the archive %s (is gamedata/unpacked "
                          "a data folder?)" % (fps, name, hand, archive))
                    fails += 1
                    continue
                n, x, y, z, seg = moves[-1]
                good = ok(x, seg)
                print("%s %d fps, %s: end %.2f %.2f %.2f segment %d" % ("ok  " if good else "FAIL", fps, name,
                                                                      x, y, z, seg))
                fails += not good
            for a, b in SAME:
                # The moves after the change of the setting. The body of 1.3
                # does not come to rest on the floor (it goes up and down by
                # less than 0.1, the floor distance that counts as 0), so the
                # run that turns the setting off starts its walk from another
                # height than the run with the setting off from the start:
                # the end of the walk is compared, within 1.0.
                ma = [m for m in got[a] if m[0] > 12]
                mb = [m for m in got[b] if m[0] > 12]
                same = bool(ma) and ma == mb
                near = bool(ma) and bool(mb) and ma[-1][4] == mb[-1][4] and \
                    abs(ma[-1][1] - mb[-1][1]) < 1.0 and abs(ma[-1][3] - mb[-1][3]) < 1.0
                print("%s %d fps, %s gives the %s of %s" % ("ok  " if near else "FAIL", fps, CASES[a][0],
                                                           "moves" if same else "end", CASES[b][0]))
                fails += not near
    finally:
        if args.keep:
            print("kept", tmp)
        else:
            shutil.rmtree(tmp, ignore_errors=True)
    print("check_passage: %s" % ("%d failed" % fails if fails else "all passed"))
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main())
