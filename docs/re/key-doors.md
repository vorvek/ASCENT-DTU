# Keys and doors in ASCENT-DTU 1.2

**One key per door would break two levels.** One Red Gem Key unlocks all nine
PRISON cells. One Golden Key unlocks both DROW1 doors. The prisoners also
check for their key in dialogue. Keep both keys available after the first use.

There are **44 initially locked doors operated by 27 key IDs** across 18 levels
in the data. Of these doors, 17 already take one copy and 27 leave the key in
the inventory. Six more locks use other items. One further door checks a key
but starts unlocked.

## Hub keys after 1.2

The table below records 1.2 behavior. The port now spends one Violet Gem
Key when Use unlocks its matching door in HUB2 (109, 110), HUB3 (111, 112,
116) or HUB4 (117, 118, 121). Automatic closure leaves the door unlocked.
Opening it again costs nothing. The floor triggers for 114 and 115 still
leave both keys in the inventory.

Loading an older save removes the corresponding keys from the character
only if the selected slot shows the keyed face unlocked. The reverse face
starts unlocked and cannot establish use. Missing or unreadable hub state
leaves the key alone. The next save writes the updated inventory.
`-origtrig` disables both changes.

## Keys with more than one target in the same level

| Level | Item | Doors | Supply and behavior checked in 1.2 |
|---|---|---:|---|
| PRISON | Red Gem Key 59 | 9 | Guard 67 in segment 726 carries one. The same copy opened all nine. Prisoner script 103 checks possession before thanking the player and walking away. |
| DROW1 | Golden Key 47 | 2 | Object 82 in segment 698 supplies one. Script 202 transfers that object. The same copy cleared both locks. |
| DROW4 | Violet Gem Key 71 | 2 | Object 39 in segment 125 gives one. Each lock takes one. With just the local pickup, the second stayed locked. Two copies opened both. |
| FLAME | Assembled Spider 25 | 3 | A quest item. The same copy opened all three, including the delayed door at 416.4. Other triggers and script 510 also check it. |

DROW4 is included for completeness. No normal warp in DTU.WRP leads there.
The only player teleport to it in the English scripts is in cheat script 511.
HUB1 also uses Violet Gem Key 107 for a door **and a wall**. Trigger 10 at
61.3 opens wall 40.4 and keeps the key. Trigger 9 takes it. With one copy,
doing the door first left the wall shut.

## Door table

Each row identifies one physical door by its two connected `segment.side`
addresses. The first face is the target of the unlock action. A trigger can be
on a different floor or wall. Trigger and trap numbers are zero-based. All IDs
are MISC (class 16) except the two CLAN3 weapons (class 5).

**First use** describes the inventory change. **Repeat** is the result of
using the same trigger again after a successful unlock, with another copy
supplied for the consuming rows. “Wastes one” means the trigger takes another
copy even though the trap has no charges. “Relocks” also costs a second copy.
These tests supplied a spare even where ordinary play may give only one.
A dash means no repeat cost. Source numbers with # identify level objects.
Khelben numbers refer to the mission reward cases in the engine.

### Keys

| Level | Item (ID) | Door ↔ reverse | Trigger → trap | First use | Repeat | Source |
|---|---|---|---|---|---|---|
| YPINN | Violet Gem Key (71) | 225.4 ↔ 226.5 | 11 → 4 | Keeps | – | See Violet 71 below |
| HUB1 | Violet Gem Key (71) | 204.4 ↔ 205.5 | 7 → 0 | Takes one | Wastes one | See Violet 71 below |
| HUB1 | Skull Key (38) | 58.4 ↔ 57.5 | 8 → 1 | Takes one | Wastes one | Khelben 1, MYRKUL #45 |
| HUB1 | Violet Gem Key (107) | 115.4 ↔ 114.5 | 9 → 2 | Takes one | Wastes one | Khelben 3 or 4 |
| HUB1 | Violet Gem Key (108) | 100.4 ↔ 191.5 | 11 → 4 | Takes one | Wastes one | Khelben 7 or 8 |
| BONES | Skull Key (36) | 21.4 ↔ 264.4 | 8 → 2 | Takes one | Relocks | BONES #88 |
| BONES | Cross Key (33) | 187.4 ↔ 188.5 | 9 → 1 | Takes one | Relocks | BONES #10 |
| THIEF1 | Black Gem Key (66) | 6.4 ↔ 7.5 | 1 → 0 | Keeps | – | THIEF0 #20, THIEF1 #43 |
| HUB2 | Violet Gem Key (109) | 273.5 ↔ 242.5 | 7 → 0 | Keeps | – | Khelben 10 |
| HUB2 | Violet Gem Key (110) | 248.4 ↔ 249.4 | 8 → 1 | Keeps | – | Khelben 11 |
| PRISON | Red Gem Key (59) | 565.4 ↔ 595.5 | 44 → 11 | Keeps | – | Guard #67 |
| PRISON | Red Gem Key (59) | 347.4 ↔ 589.5 | 45 → 12 | Keeps | – | Guard #67 |
| PRISON | Red Gem Key (59) | 392.4 ↔ 580.5 | 46 → 13 | Keeps | – | Guard #67 |
| PRISON | Red Gem Key (59) | 389.4 ↔ 571.5 | 47 → 14 | Keeps | – | Guard #67 |
| PRISON | Red Gem Key (59) | 558.4 ↔ 498.5 | 48 → 15 | Keeps | – | Guard #67 |
| PRISON | Red Gem Key (59) | 559.4 ↔ 479.5 | 49 → 16 | Keeps | – | Guard #67 |
| PRISON | Red Gem Key (59) | 271.4 ↔ 541.5 | 50 → 17 | Keeps | – | Guard #67 |
| PRISON | Red Gem Key (59) | 561.4 ↔ 607.5 | 51 → 18 | Keeps | – | Guard #67 |
| PRISON | Red Gem Key (59) | 564.4 ↔ 547.5 | 52 → 19 | Keeps | – | Guard #67 |
| MINE | Gold Key (27) | 205.4 ↔ 206.0 | 18 → 5 | Keeps | – | MINE #57, MULHOR2 #59, CLAN3 #7 |
| MULHOR1 | Bronze Key (51) | 523.5 ↔ 491.4 | 30 → 18 | Keeps | – | MULHOR1 #71 |
| MULHOR1 | Red Gem Key (57) | 556.4 ↔ 583.5 | 32, 33 → 19 | Keeps | – | MULHOR1 #51, DROW5 #137 |
| MULHOR2 | Gold Key (27) | 345.4 ↔ 476.5 | 28 → 11 | Takes one | Relocks | MINE #57, MULHOR2 #59, CLAN3 #7 |
| HUB3 | Violet Gem Key (112) | 74.4 ↔ 111.5 | 10 → 1 | Keeps | – | Khelben 14 |
| HUB3 | Violet Gem Key (111) | 29.4 ↔ 80.5 | 11 → 2 | Keeps | – | Khelben 12 |
| HUB3 | Violet Gem Key (116) | 177.0 ↔ 75.5 | 12 → 0 | Keeps | – | Khelben 20 or 21 |
| MYRKUL | Skull Key (38) | 50.5 ↔ 14.4 | 16 → 6 | Takes one | Relocks | Khelben 1, MYRKUL #45 |
| MYRKUL | Magic Gold Key (32) | 201.4 ↔ 205.5 | 23 → 8 | Takes one | Relocks | MYRKUL #94 |
| CLAN3 | Gold Key (27) | 170.4 ↔ 209.5 | 13 → 9 | Takes one | Relocks | MINE #57, MULHOR2 #59, CLAN3 #7 |
| DROW1 | Violet Gem Key (114) | 25.4 ↔ 23.4 | 15 → 6 | Keeps | – | Khelben 17 |
| DROW1 | Golden Key (47) | 490.4 ↔ 491.5 | 17 → 7 | Keeps | – | DROW1 #82 |
| DROW1 | Golden Key (47) | 707.4 ↔ 757.5 | 18 → 8 | Keeps | – | DROW1 #82 |
| DROW1 | Violet Gem Key (71) | 396.4 ↔ 362.5 | 22 → 5 | Takes one | Relocks | See Violet 71 below |
| DROW2 | Dragon Key (42) | 449.4 ↔ 783.5 | 27 → 13 | Takes one | Ignores | Dragon |
| DROW2 | Violet Gem Key (115) | 481.2 ↔ 483.5 | 29 → 15 | Keeps | – | Khelben 17 |
| DROW2 | Jailer's Key (43) | 481.0 ↔ 482.5 | Dragon code | Keeps | – | Cell 407 |
| DROW4 | Violet Gem Key (71) | 399.4 ↔ 451.5 | 5 → 0 | Takes one | Relocks | See Violet 71 below |
| DROW4 | Violet Gem Key (71) | 380.4 ↔ 437.4 | 9 → 1 | Takes one | Relocks | See Violet 71 below |
| HUB4 | Violet Gem Key (121) | 40.0 ↔ 61.5 | 4 → 2 | Keeps | – | Khelben 31 or 32 |
| HUB4 | Violet Gem Key (117) | 71.4 ↔ 72.5 | 5 → 0 | Keeps | – | Khelben 24 |
| HUB4 | Violet Gem Key (118) | 68.4 ↔ 69.5 | 6 → 1 | Keeps | – | Khelben 25 or 26 |
| BEHOLDER | Key to Xabash's Chamber (28) | 786.4 ↔ 787.5 | 48 → 17 | Takes one | Wastes one | Captain #109, script 255 or drop |
| DROW5 | Red Gem Key (57) | 426.4 ↔ 427.5 | 9 → 2 | Takes one | Relocks | MULHOR1 #51, DROW5 #137 |
| DROW5 | Silver Key (48) | 147.4 ↔ 148.5 | 17 → 3 | Takes one | Relocks | BEHOLDR2 #27 and #97, DROW5 #108 |

### Other items and the unlocked door

| Level | Item (ID) | Door ↔ reverse | Trigger → trap | First use | Repeat | Source |
|---|---|---|---|---|---|---|
| MULHOR1 | Ankh (14) | 637.4 ↔ 602.5 | 46 → 29 | Keeps | – | MULHOR1 #33 |
| CLAN3 | Dwarven Scimitar (73) | 404.4 ↔ 315.5 | 9 → 7 | Takes one | Relocks | CLAN1 #138 |
| CLAN3 | Dwarven Sword (72) | 263.5 ↔ 484.5 | 10 → 8 | Takes one | Relocks | CLAN2 #33, CLAN3 #60 |
| BEHOLDR2 | Silver Key (48) | 422.4 ↔ 423.5 | 8 → 1 | Already unlocked | – | BEHOLDR2 #27 and #97, DROW5 #108 |
| FLAME | Assembled Spider (25) | 416.4 ↔ 417.5 | 29 → 13 | Keeps | – | FLAME #4 |
| FLAME | Assembled Spider (25) | 291.4 ↔ 293.5 | 30 → 26 | Keeps | – | FLAME #4 |
| FLAME | Assembled Spider (25) | 292.4 ↔ 295.5 | 31 → 27 | Keeps | – | FLAME #4 |

## Which keys accumulate

- **Khelben's Violet Gem Keys** have distinct IDs. HUB1 takes 107 and 108.
  Ten retained IDs each have exactly one lock in the data. They are 109 and
  110 in HUB2, 111, 112 and 116 in HUB3, 114 in DROW1, 115 in DROW2, and
  117, 118 and 121 in HUB4. In a HUB3 test, 112 failed at 29.4 and 111 worked.
  These ten are the clearest candidates for removal on the first successful
  unlock. A character who collects all ten can retain ten separate entries.
- **No matching lock** was found for Khelben's rewards 113, 119 or 120
  (missions 16, 27 and 29). A consume-on-unlock rule would leave these in
  the inventory. Violet IDs 122 to 124 also have no lock. Script 31's cleric
  branch at label 740 contains four grants of Bronze Key 53. The Bronze Key
  door asks for 51. The scan does not establish whether that branch is reached.
- **Reused IDs across levels** include 27 (MINE, MULHOR2, CLAN3), 38 (HUB1,
  MYRKUL), 57 (MULHOR1, DROW5) and 71 (YPINN, HUB1, DROW1, DROW4).
  Silver Key 48 has a check in BEHOLDR2 and a lock in DROW5. The door in
  BEHOLDR2 opened without the key. Two copies are placed there. Violet 71
  has three located sources across the campaign files, DROW1 carrier 59,
  DROW4 pickup 39 and BEHOLDER carrier 106. Script 200 hands over the
  carrier's copy. YPINN 225.4 and HUB1 204.4 are at opposite ends of a
  warp. The return face 226.5 in YPINN still had the lock bit after 225.4
  unlocked.
- **MULHOR1** triggers 32 and 33 reach the same trap and wall pair.
  Counting them twice would give Red Gem Key 57 an extra door. The separate
  Ankh has a dialogue use in script 31, which can take it. Only object 33
  of the seven placed Ankhs is collectible.
- **Port-specific locks** include the BEHOLDER captain's key (28 replaces
  27 for the door, handover and drop) and the DROW2 Jailer's Key (43).
  The restored dragon carries 42. The alcove check in `dtudragon.c` uses
  43 and clears both faces. The adjacent door at 481.2 uses 115.

## Why Khelben gives three spare keys

The [original reward table](scripts.md) and ASCENT 1.2
give the same three items. Neither the CD nor the installed 1.3 data has
a trigger that requires their presence or absence. No mission or dialogue
tests for these IDs. Script 273 can take a random MISC ID from 0 to 127,
but never asks for a particular key. All three are plot items. The market
omits them and 1.2 refused to drop each of them.

| MISC ID | Reward | What advances the quest |
|---|---|---|
| 113 (0x71) | Mission 16, after defeating the drow outpost | Spider Piece 23. Khelben gives 114 and 115 on reaching mission 17. |
| 119 (0x77) | Mission 27, investigating sightings of Halaster | Missions 27 and 28 advance automatically during the same visit. |
| 120 (0x78) | Mission 29, Ibbalar | Destroying the Spectator Stone sets flag 19 at IBBALAR segment 0. With all seven pieces, Khelben gives 121. |

**Spider Warren.** Khelben asks the player to keep searching (FETXTE
402–403, quest 287). DROW4 contains the same Spider Piece as DROW1, but
DTU.WRP marks DROW4 as deleted. In DROW1 the sign at 396.2 marks the
warren. Scripts 200 and 202 supply Violet Gem Key **71 decimal** and
Golden Key 47. In 1.2 these unlocked 396.4 and 490.4 respectively.
The way to DROW2 at 25.4 used 114. Key 113 failed at all three doors.
The duplicate piece suggests a connection to the deleted level, but
neither version of the warren has a lock for 113.

**Madlands.** The unused briefings describe a red key to enchant for a
skull door, sightings of Halaster and a device making copies of him
(FETXTE 435, 442, 449, 455 and quests 296–299). DTU.WRP marks MADLANDS
as deleted. Handing in the Crystal Rose advances 24 → 25 → 27 → 28 → 29.
The tower awards each intermediate reward before showing only the final
briefing (461). This explains why 118, 119 and 120 arrive together.
The text does not identify which lock either spare key was meant for.

In 1.2, only 118 unlocked HUB4 68.4 on the way to IBBALAR (exit 70)
and only 121 unlocked 40.0 on the way to FLAME (exit 62) among those
four keys. Fresh profiles advanced from 16 to 17 with the piece alone
and from 29 to 31 with flag 19 and the seven pieces, without any of the
three spare keys.

**After 1.2.** [Mission rewards](../../engine/main/dtuscript.c) now skip
MISC 113, 119 and 120. The [save loader](../../engine/main/dtuchar.c)
skips the same entries. Saving again writes the cleaned inventory.
Mission transitions, gold, experience, market stock and door behavior
stay the same. `-origscript` keeps the original grants and loads those
keys if present. See the `khelben_keys` tests in `tools/questtest.py`.

## What persists

The game matches the exact item class and ID in
[`find_entry`](../../engine/main/dtuchar.c). In [`dtutrig.c`](../../engine/main/dtutrig.c)
the trigger checks the item, optionally removes one and then runs its trap.
The unlock action clears the target wall's lock flag (0x08). The Use action
also tries the door after checking the trigger, even if the item check fails.
The wall's `keys` field controls resistance to unlocking methods. It does
not select an inventory key.

**Unlocked and physically open are separate states.** [Level saves](../../engine/main/dtustate.c)
preserve wall flags. In HUB1, key 108 was consumed. After reloading, door
100.4 was closed and unlocked. A new Use failed the item check and opened
the door anyway. All the key doors except MULHOR1 556.4 have the automatic
close flag. Leaving a door physically open would also require handling
automatic closure and the closing of moving doors on a level change.

**Repeat use is an existing defect.** Of the 17 consuming key doors,
11 relocked, five wasted another copy and one ignored it. Both CLAN3 weapon
locks relocked too. The default `Dtu_fix_key_lock` prevents toggling a lock
back on only for retained items. The removal runs before the trap checks
its charges. In DROW4, stepping on the same floor twice with two copies of
71 spent both and left both doors locked.

For a future change, check for a successful locked-to-unlocked transition
before deducting a copy. Preserve the existing trigger's other actions and
avoid reapplying a completed lock. Keep shared and quest items until their
other uses have been accounted for. Any further cleanup of older saves
would need to distinguish already-used keys from unspent copies.

## Walking tests with creature AI suspended

A separate Linux build of the post-1.2 source ran 53 routes twice at
30 simulation steps per second. All 53 completed under the 1.2 key rules.
Spending one key at the first successful unlock blocked four routes
across three IDs. The character crossed all 27 retained-key doors in isolation. A single crossing missed every one of the four failures.

| Key | What changed when the character spent it |
|---|---|
| PRISON 59 | After opening 561.4, prisoner 21's script 103 took the branch for a captive. It issued neither the walk to 428 nor flag 4. The character walked back out, followed the corridor to 564.4 and could not enter cell 547. |
| DROW1 47 | After using 490.4 the character approached 707.4 from the outside and could not enter 757. On a second route through the warren the character could leave through 757.5, but 707.4 stayed locked from outside after it closed. This loses a route, not necessarily access to the Spider Piece. |
| YPINN 71 | The character walked through 225.4 and warped into HUB1 at 204. The shortcut back through 204.4 needs the same key. With current rules that end takes it and the player returns to YPINN at 225. |
| MINE 27, MULHOR1 51 and 57 | All three doors remained usable. The floors at 205.3, 562.3 and 556.3 gave false missing-key messages after unlocking. Check the lock as well as the inventory before showing messages 16, 18 and 19 respectively. Reopening 556.4 required Use after the floor stopped opening it. |
| THIEF1 66 | Crossing, saving, reloading and returning worked. Trigger 3 at 8.3 still describes the key glowing even after it has gone. This message does not check inventory. |
| DROW2 43 and 115 | Walking from 480 through 481 to 484 spent both keys in one frame. Neither door had been crossed. Both remained usable. DROW1 114 also unlocked on approach at 25.3 even when the character immediately turned back. |

### Khelben's ten reusable keys in 1.2

For each ID the character crossed the door, took the level exit, walked
back through the return warp and reached the destination again. A second
pair of runs set the quest prerequisites, invoked Khelben's reward code,
saved in the destination and reloaded before returning. All ten keys
passed both tests. The saved run restored the original level's state
from the slot. The key stayed gone and the character could still cross.

| Starting level | Key → destination |
|---|---|
| HUB2 | 109 → PRISON, 110 → HUB3 |
| HUB3 | 111 → CLAN1, 112 → DROW1, 116 → HUB4 |
| DROW1 | 114 → DROW2 |
| DROW2 | 115 → DROW3 |
| HUB4 | 117 → DROW5, 118 → IBBALAR, 121 → FLAME |

With only the eight manual hub keys changed, all 53 routes reached
the same checkpoints as before. The 24 routes that used those keys lost
only the matching key. All other inventory checks matched the baseline.
The `hub_key_` cases in [questtest.py](../../tools/questtest.py) cover
the eight doors, repeat use, floor triggers and loading an older save.

### Scope

The pilot placed a fighter once near the start of each route and supplied
keys or quest prerequisites. It aimed at connecting faces, applied forward
input and called Use. The engine handled collision, gravity, doors, floor
triggers, warps and saves. The test set `SUSP_ROBOTS` before object movement
in both runs of each comparison. The prisoner test checks the script
decision, not the NPC's movement. Some DROW1 routes removed creatures
because a frozen spider occupied the starting point. The MULHOR1 57 test
used a higher-level fighter to survive repeated crossings.

These are targeted routes, not a full campaign or a key acquisition test.
They establish route failures, not that any of them makes the game
unfinishable. Existing consuming triggers, quest items and weapons kept
their normal behavior. The experiment made no changes to the game build.

## Scope and reproduction

The 1.3 installation has 31 populated levels among 33 entries in DTU.MSN.
MADLANDS and PLAYGRND have no level files. The scan reads all 879 trigger
records and 370 traps in those 31 levels, preferring the four LV2 overrides.
Of 64 positive item checks, 51 lead to door locks. Two point at the same
door in MULHOR1. The dragon code adds one more door outside the trigger
files. The table therefore has 51 rows, including the already-unlocked
Silver Key door. The seven FLAME Spider Piece wall actions, HUB1 wall
40.4 and non-door item checks are outside the door count.

Run [`tools/key_doors.py`](../../tools/key_doors.py) against the installed
data to regenerate the CSV. It includes both wall indices and lock bits,
the trigger locations, the trap charges (−1 means unlimited), whether the
action explicitly opens the door and the number of initial locks in the
level for the item. The source and repeat columns in this document come
from separate checks.

```sh
python -I tools/key_doors.py "/path/to/ASCENT-DTU/data" > key-doors.csv
```

The cross-check used the 87 English GABE records, [mission rewards and the
captain's key](../../engine/main/dtuscript.c), [the restored dragon](../../engine/main/dtudragon.c)
and the released Linux 1.2 executable with fresh temporary profiles and
default fixes. Tests used `-chartest` to supply items and position the player,
then checked wall flags and inventory logs. The tests cover individual
doors. No full playthrough was attempted. These two examples use a fresh
profile per run. Set `DATA` to the installed data directory.

```sh
./ascent -datadir "$DATA" -userdir "$(mktemp -d)" -level DROW4 -hidden -nomovies -mute -noattack -invulnerability -fixedfps 30 -frames 115 -triglog -charlog drow4.log \
  -chartest '2:give=16.71.2,4:dump,7:goseg=399,12:wall=399.4,14:dump,18:goseg=125,83:goseg=399,88:wall=399.4,100:goseg=380,107:wall=380.4,111:dump'
./ascent -datadir "$DATA" -userdir "$(mktemp -d)" -level HUB1 -hidden -nomovies -mute -noattack -invulnerability -fixedfps 30 -frames 264 -triglog -charlog hub1.log \
  -chartest '2:give=16.108.1,5:goside=100.4,8:activate,14:wall=100.4,15:dump,20:goseg=1,170:wall=100.4,175:save=3,190:load=3,235:wall=100.4,240:goside=100.4,245:activate,260:wall=100.4,261:dump'
```
