#!/usr/bin/env python3
"""effectcheck.py: list every effect reference of the levels that does not
resolve, the static part of the red X (bitmap 0) of the port.

For each level of the unpacked game data (NAME.LVL or NAME.LV2 with the
table NAME.BIN) the script reads the table text, the EGG archive that the
table names, the traps (NAME.TAP) and the triggers (NAME.TIG) and checks:

  - each $VCLIP: the frames NAME#0, NAME#1, ... of its animation are in the
    archive of the level or of the player;
  - each vclip number of a table line (weapon_vclip and the vclips of
    vclip_range, monster_hit_vclip, wall_hit_vclip, flash_vclip, vclip,
    break_vclip, ...): a $VCLIP with that number and with frames;
  - each bitmap (.bbm), animation (.abm) and model (.pof) of a $WEAPON,
    $DRESSING, $SPELL, $OBJECT or $ARMOR line: in the archive;
  - each trap: weapon_type is a $WEAPON line and that line resolves (see
    above), spawn_object and the side textures tex_enabled and tex_disabled
    are numbers of the texture name table of the level;
  - each trigger: the side textures tex_on and tex_off;
  - each object of the level file with render type 2 or 7 (a vclip): the
    vclip resolves.

What the script cannot see: a vclip number that the code of the game picks
(the spell effects, the splash, the blood), and a frame number that the
port computes wrong at run time (the GameTime frames of a missile after the
wrap of GameTime, docs/re/bugs.md P15). The session log of the port has a
line "Render: ... (the red X)" for each object that draws bitmap 0.

Usage:
    python -I tools/effectcheck.py [--unpacked DIR] [--cd DIR] [--player NAME ...]
        [--verbose] [LEVEL ...]

  --unpacked  the unpacked LVL, BIN and EGG files (default: gamedata/unpacked
              of the main checkout)
  --cd        the TAP and TIG files of the disc (default: gamedata/cd/DTU)
  --player    the player tables whose vclips and archives count too
              (default: all player tables of three letters in --unpacked)
  LEVEL       level names (default: all levels with a table)

The exit status is 0 if every reference resolves.
"""

import argparse
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import egg as eggmod  # noqa: E402
import lvl as lvlmod  # noqa: E402
import sidefiles  # noqa: E402


def default_gamedata():
    root = os.path.abspath(os.path.join(HERE, ".."))
    g = os.path.join(root, "gamedata")
    if os.path.isdir(g):
        return g
    # a worktree: .claude/worktrees/NAME -> the main checkout
    parts = root.replace("\\", "/").split("/")
    if ".claude" in parts:
        main = "/".join(parts[:parts.index(".claude")])
        return os.path.join(main, "gamedata")
    return g


def find_file(d, name):
    """The file NAME in D, any case, or None."""
    if not d or not os.path.isdir(d):
        return None
    low = name.lower()
    for n in os.listdir(d):
        if n.lower() == low:
            return os.path.join(d, n)
    return None


# ------------------------------------------------------------------ tables

VCLIP_KEY = re.compile(r"\b(\w*vclip\w*)=(-?\d+)")
FILE_WORD = re.compile(r"(?<![=\w%])([\w~$%-]+\.(?:bbm|abm|pof))\b", re.I)
# keys that hold a vclip number, but are not one: the range, the size, and
# vclip_trail (a word that the port and 1.3 do not read, see the load log)
NOT_A_VCLIP = {"vclip_range", "weapon_vclip_size", "vclip_trail"}


class Table:
    """The sections of a BIN table that hold effect references."""

    def __init__(self, path):
        with open(path, "rb") as f:
            self.egg_name, text = eggmod.decode_bin(f.read())
        self.lines = text.decode("latin-1").split("\n")
        self.vclips = {}        # number -> (abm name, line number)
        self.weapons = []       # (line number, text)
        self.refs = []          # (section, index, line number, text)
        self.parse()

    def parse(self):
        lines = self.lines
        counts = {}
        i = 0
        while i < len(lines):
            raw = lines[i]
            line = raw.split(";")[0].strip()
            i += 1
            if not line.startswith("$"):
                continue
            sect = line.split()[0].upper()
            if sect == "$VCLIP":
                m = re.search(r"clip_num=(\d+)", line)
                name = None
                f = FILE_WORD.search(line[len(sect):])
                if f:
                    name = f.group(1)
                elif i < len(lines):
                    nxt = lines[i].split(";")[0].strip()
                    f = FILE_WORD.match(nxt)
                    if f:
                        name = f.group(1)
                        i += 1
                if m:
                    self.vclips[int(m.group(1))] = (name, i)
                continue
            if sect in ("$WEAPON", "$DRESSING", "$SPELL", "$OBJECT", "$ARMOR", "$MONSTER", "$ROBOT"):
                n = counts.get(sect, 0)
                counts[sect] = n + 1
                self.refs.append((sect, n, i, line))
                if sect == "$WEAPON":
                    self.weapons.append((i, line))


def egg_names(path):
    """The bitmap names (with #frame) and the model names of an archive."""
    e = eggmod.Egg(path)
    bm = {b.full_name.lower() for b in e.bitmaps}
    models = {m.name.lower() for m in e.models}
    return bm, models


def base(name):
    return os.path.splitext(name)[0].lower()


class Context:
    """The vclips and archive names that a level sees: its own table and
    archive, then the player tables."""

    def __init__(self, table, bitmaps, models, players):
        self.table = table
        self.bitmaps = set(bitmaps)
        self.models = set(models)
        self.vclips = dict(table.vclips)
        for t, b, m in players:
            self.bitmaps |= b
            self.models |= m
            for k, v in t.vclips.items():
                self.vclips.setdefault(k, v)

    def has_bitmap(self, name):
        return base(name) in self.bitmaps

    def has_anim(self, name):
        return base(name) + "#0" in self.bitmaps

    def has_model(self, name):
        n = name.lower()
        return n in self.models or base(name) in {base(m) for m in self.models}

    def vclip_problem(self, num):
        """None if vclip NUM draws frames, else why not."""
        if num < 0:
            return None
        if num not in self.vclips:
            return "vclip %d is not in the table" % num
        name, line = self.vclips[num]
        if not name:
            return "vclip %d (table line %d) names no animation" % (num, line)
        if not self.has_anim(name):
            return "vclip %d (table line %d) '%s' has no frames in the archives" % (num, line, name)
        return None

    def line_problems(self, line):
        out = []
        keys = dict((k.lower(), int(v)) for k, v in VCLIP_KEY.findall(line))
        for k, v in keys.items():
            if k in NOT_A_VCLIP:
                continue
            nums = [v]
            if k == "weapon_vclip" and keys.get("vclip_range", 0) > 1:
                nums = list(range(v, v + keys["vclip_range"]))
            for n in nums:
                p = self.vclip_problem(n)
                if p:
                    out.append("%s=%d: %s" % (k, v, p) if n == v else "%s=%d + vclip_range: %s" % (k, v, p))
        for f in FILE_WORD.findall(line):
            low = f.lower()
            if low.endswith(".pof"):
                if not self.has_model(f):
                    out.append("model '%s' is not in the archives" % f)
            elif low.endswith(".abm"):
                if not self.has_anim(f):
                    out.append("animation '%s' is not in the archives" % f)
            elif not self.has_bitmap(f) and not self.has_anim(f):
                out.append("bitmap '%s' is not in the archives" % f)
        return out


# ------------------------------------------------------------------ levels

def level_names(unpacked):
    names = {}
    for n in sorted(os.listdir(unpacked)):
        b, ext = os.path.splitext(n.upper())
        if ext in (".LVL", ".LV2"):
            if ext == ".LV2" or b not in names:
                names[b] = os.path.join(unpacked, n)
    return names


def check_level(name, lvl_path, args, players, cache, notes):
    probs = []
    bin_path = find_file(args.unpacked, name + ".BIN")
    if not bin_path:
        return None, ["no table %s.BIN (the level is not checked)" % name]
    table = Table(bin_path)
    egg_path = find_file(args.unpacked, table.egg_name)
    if not egg_path:
        return None, ["the archive '%s' of the table is not in %s" % (table.egg_name, args.unpacked)]
    if egg_path not in cache:
        cache[egg_path] = egg_names(egg_path)
    bitmaps, models = cache[egg_path]
    ctx = Context(table, bitmaps, models, players)

    # the vclips of the table
    for num, (anim, line) in sorted(table.vclips.items()):
        p = ctx.vclip_problem(num)
        if p:
            probs.append("table: " + p)
    # the level file: texture names and vclip objects
    with open(lvl_path, "rb") as f:
        lv = lvlmod.Level(f.read(), name)
    used_dressing = {ob["id"] for ob in lv.objects if ob.get("type") == 18}

    # the lines with effect references. A $DRESSING line that no object of
    # the level uses (the code of the game and of the port makes no
    # scenery but the phylactery of CLAN3, a model) and a bitmap word of a
    # $DRESSING line with a model (pof=, the model is drawn) are notes.
    bad_weapons = {}
    for sect, idx, line_no, text in table.refs:
        for p in ctx.line_problems(text):
            msg = "table line %d (%s %d): %s" % (line_no, sect, idx, p)
            if sect == "$DRESSING" and idx not in used_dressing:
                notes.append(msg + " (no object of the level uses the line)")
            elif sect == "$DRESSING" and "pof=" in text and p.startswith("bitmap "):
                notes.append(msg + " (the line has a model, which is drawn)")
            else:
                probs.append(msg)
            if sect == "$WEAPON":
                bad_weapons.setdefault(idx, []).append(p)
    ntex = len(lv.textures)
    for i, ob in enumerate(lv.objects):
        if ob.get("render_type") in (2, 7) and "vclip" in ob:
            p = ctx.vclip_problem(ob["vclip"][0])
            if p:
                probs.append("object %d (type %d id %d, render type %d): %s"
                             % (i, ob["type"], ob["id"], ob["render_type"], p))

    def tex_problem(what, v):
        if v in (-1, 0):
            return None
        t = v & 0x3FFF
        if t >= ntex:
            return "%s %d: texture %d is not in the %d texture names of the level" % (what, v, t, ntex)
        tn = lv.textures[t]
        nm = tn.split("#")[0]
        if not (ctx.has_bitmap(nm) or ctx.has_anim(nm) or tn.lower() in ctx.bitmaps):
            return "%s %d: texture %d '%s' is not in the archives" % (what, v, t, tn)
        return None

    # the traps
    tap = find_file(args.cd, name + ".TAP")
    traps = []
    if tap:
        try:
            with open(tap, "rb") as f:
                _, traps = sidefiles.parse_tap(f.read())
        except sidefiles.FormatError as e:
            probs.append("%s: %s" % (os.path.basename(tap), e))
        for i, t in enumerate(traps):
            w = t["weapon_type?"]
            if w >= 0:
                if w >= len(table.weapons):
                    probs.append("trap %d: weapon_type %d is not a $WEAPON line (%d lines)" % (i, w, len(table.weapons)))
                for p in bad_weapons.get(w, []):
                    probs.append("trap %d: weapon %d: %s" % (i, w, p))
            for k in ("tex_enabled", "tex_disabled"):
                p = tex_problem(k, t[k])
                if p:
                    probs.append("trap %d: %s" % (i, p))
    # the triggers
    tig = find_file(args.cd, name + ".TIG")
    trigs = []
    if tig:
        try:
            with open(tig, "rb") as f:
                _, _, trigs = sidefiles.parse_tig(f.read())
        except sidefiles.FormatError as e:
            # an empty TIG (count 0): the game loads no triggers
            if "count 0" not in str(e):
                probs.append("%s: %s" % (os.path.basename(tig), e))
        for i, t in enumerate(trigs):
            for k in ("tex_on", "tex_off"):
                p = tex_problem(k, t[k])
                if p:
                    probs.append("trigger %d: %s" % (i, p))
    info = "%d vclips, %d weapons, %d traps, %d triggers" % (
        len(table.vclips), len(table.weapons), len(traps), len(trigs))
    return info, probs


def main(argv=None):
    gd = default_gamedata()
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--unpacked", default=os.path.join(gd, "unpacked"))
    ap.add_argument("--cd", default=os.path.join(gd, "cd", "DTU"))
    ap.add_argument("--player", action="append", default=None)
    ap.add_argument("--verbose", action="store_true")
    ap.add_argument("level", nargs="*")
    args = ap.parse_args(argv)

    levels = level_names(args.unpacked)
    names = [n.upper() for n in args.level] or sorted(levels)

    # the player tables (three letters, with an archive)
    pnames = [p.upper() for p in args.player] if args.player else sorted(
        os.path.splitext(n)[0].upper() for n in os.listdir(args.unpacked)
        if re.match(r"^[A-Za-z]{3}\.BIN$", n))
    players = []
    cache = {}
    for p in pnames:
        bp = find_file(args.unpacked, p + ".BIN")
        if not bp:
            continue
        t = Table(bp)
        ep = find_file(args.unpacked, t.egg_name)
        if not ep:
            continue
        if ep not in cache:
            cache[ep] = egg_names(ep)
        players.append((t, cache[ep][0], cache[ep][1]))

    total = total_notes = 0
    for n in names:
        if n not in levels:
            print("%s: no level file" % n)
            total += 1
            continue
        notes = []
        info, probs = check_level(n, levels[n], args, players, cache, notes)
        total_notes += len(notes)
        total += len(probs) if info else 0
        if info is None:
            print("%s: %s" % (n, probs[0]))
            continue
        if args.verbose or probs:
            print("%s: %s, %d problems, %d notes" % (n, info, len(probs), len(notes)))
        for p in probs:
            print("  " + p)
        if args.verbose:
            for p in notes:
                print("  note: " + p)
    print("%d levels, %d references that do not resolve, %d notes (--verbose lists them)" % (len(names), total, total_notes))
    return 0 if total == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
