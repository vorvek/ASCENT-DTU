# ASCENT-DTU

ASCENT-DTU is a source port of Descent to Undermountain (Interplay, 1997).

The original game runs on DOS and uses a modified Descent engine. It had a troubled development, not helped by using an engine meant for spaceships flying mining tunnels instead of
dungeon crawling humanoids. Version 1.3 of the game still has many defects.

ASCENT-DTU aims to make the game playable on modern Windows and Linux, alongside bugfixes and optional improvements.
On Windows, run the setup program; on Linux, unpack the release tarball and run `./setup.sh` (see [docs/install.md](docs/install.md)).

<p align="center">
  <a href="docs/screenshots/drow.png"><img src="docs/screenshots/thumbs/drow.jpg" width="32%" alt="A drow priestess in the Yawning Portal"></a>
  <a href="docs/screenshots/skeletons.png"><img src="docs/screenshots/thumbs/skeletons.jpg" width="32%" alt="A mage fights skeletons with a wand of magic missiles"></a>
  <a href="docs/screenshots/orc.png"><img src="docs/screenshots/thumbs/orc.jpg" width="32%" alt="An orc, a goblin and giant rats attack the player"></a>
</p>

## New features

* Gamepad support for gameplay, menus and inventory
* Quicksave and quickload
* A new 32-bit color GPU based renderer allowing for higher resolutions, alongside a depth buffer (no more enemies clipping through walls!).
* Upscaled textures and movies.
* Content-id-safe streaming and gameplay recordings. Originally, the Yawning Portal uses "Return From The Hunt" as a theme. It's been replaced with the "Seedy Tavern" theme by Jeremy Soule, from Neverwinter Nights.
* Improved physics, untied to the framerate. No more floating corpses or cursed ladders. Jumping no longer pulls you back down in a microsecond.
* Animation interpolation.
* Target hint: the cursor turns a little red when your attack would reach an enemy.
* Full screen shaders.
* Optional ambient occlusion.
* Improved lighting: the lights of warps, rest places, spells and explosions change smoothly, not in steps.
* Spanish, German, French and Italian translations, with subtitles and translated interface art.

<p align="center">
  <a href="docs/screenshots/improvements.png"><img src="docs/screenshots/thumbs/improvements.jpg" width="32%" alt="The Improvements menu"></a>
  <a href="docs/screenshots/graphics.png"><img src="docs/screenshots/thumbs/graphics.jpg" width="32%" alt="The Graphics menu"></a>
  <a href="docs/screenshots/khelben_es.png"><img src="docs/screenshots/thumbs/khelben_es.jpg" width="32%" alt="Khelben's first speech in Spanish"></a>
</p>

## Quicksave and gamepad controls

In the dungeon, **F6** overwrites a dedicated quicksave and **F9** loads it immediately.
The ten manual slots stay separate. You can also use Quicksave and Quickload in the
pause menu (**Esc** or **Start**), or choose the quicksave under Load Game after restarting.

* **Menus** - Move with the D-pad or left stick. A confirms, B goes back and X toggles options. Use the keyboard to enter names.
* **Inventory** - Open with D-pad Up by default. Move with the D-pad or left stick. A equips, removes or readies the selection, X inspects it and Y uses an item. RB cycles spell lists, LB returns to items and B closes the inventory.
* **Inventory pointer** - Move with the right stick. Hold RT to drag an item and release to drop it. LT inspects what's under the pointer.
* **Shops and other pointer screens** - Move with either stick or the D-pad. A or RT clicks, X or LT inspects, LB and RB scroll, and B goes back.

## Rules & game fixes

**Combat and armor**

* Bracers of Defense count as armor, so a Ring or Cloak of Protection works with them.
* Only the highest magic protection bonus counts: armor magic, a ring, a cloak or an amulet. Shields always add in full.
* Dexterity adds to the attack roll of arrows, bolts, thrown weapons and spells that need an attack roll (Magic Stone, Melf's Minute Meteors...).
* Thrown weapons add Strength to hit, as well as to damage, and no longer get the bonus of the bow or crossbow you wear.
* One hit roll per swing, whatever the frame rate.
* Bows and crossbows wait between shots, and the Short Bow of Speed and the Short Sword of Quickness really are twice as fast.
* Backstab works from behind the target, and only someone who can see you stops it.

**Spells and saving throws**

* Rings, cloaks and amulets of protection add to saving throws. The statistics screen shows the five saves.
* Dwarves and halflings get the Constitution bonus to saves against rods, staves, wands and spells. 
* Wisdom adjusts saves against mind-affecting spells.
* Magic Missile has no saving throw.
* Magical Stone and Melf's Minute Meteors use an attack roll instead of a saving throw.
* Melf's Acid Arrow uses an attack roll and keeps burning for a few rounds.
* Stone Skin no longer ends your other spells, and a cure no longer takes away the hit points of Aid. 
* Strength and Infravision no longer end at once when cast at a high level.
* Turn Undead no longer leaves an undead that can never be turned again.
* A character learns a spell only when its classes can cast it: a mage no longer learns Protection From Fire, a priest spell, from a scroll.
* Spells and potions keep their full time after nine hours of play; in 1.3 an effect that ends past that point ends at once (a Potion of Freedom showed "Free Action expired." right away).
* Any damage wakes a sleeping character, not only a melee hit. While asleep, the view is black with "zzz" and the character cannot move, look around or act.
* Lightning Bolt goes on through each creature on its line and comes back from walls, as in AD&D 2nd edition; in 1.3 the first body ends it.
* Stone Skin uses up a hit only when the attack roll hits, and every attack on a held target hits, as in AD&D 2nd edition.
* Dispel Magic is no attack: a creature at peace stays at peace.
* A spell writes one damage line, as in the original (the port wrote a second "hit you for" line), and every missile of a Magic Missile shows its line. With the verbose combat log, a cast of several missiles shows one line with the roll of each missile and the total, an enemy caster shows the spell it casts, a save names its spell, and Dispel Magic names the effects it ends.

**Items**

* The Potions of Hill Giant Strength and Invulnerability work only for fighters.
* Picking up more than a full stack leaves the rest on the floor instead of losing it, and endless stacks stay endless.
* The Scroll of the Illithids and the Ruldegost Document are one item each, not 18 and 21 copies.
* The market uses your Charisma, not that of the last character you created (a fun bug from the original).
* The rewards of Khelben add their goods to the market even before your first visit there; a saved game gets the goods of the rewards it missed.
* Scrolls you cannot learn, and spare copies of spells you know, can be sold at the market, as in the original.
* The market list shows "*" for a good with no limit (the original writes "many"), and the names start right after the quantity, so long names fit. -origfe gives the original list.

**Quests and levels**

* The guildleader's cache in the thieves' guild opens.
* Devlin's reward for the goblins works, and scripted pauses in conversations can be skipped.
* Daland of the Temple of Myrkul talks while his curse holds him and greets you first, so his quest works without a Dispel Magic.
* The captain of the guard of Xabash says "Use the key I gave you" only after he has given you his key, and the door of Xabash opens only with that key (the Key to Xabash's Chamber), not with any Gold Key.
* Xabash attacks once he has told you that he knows who freed his hostage; in the original the talk ended there and he waited.
* Some cutting room floor items found throughout the original code; a few messages, mostly. Also, a *healing ladder*.
* The Shadow Thieves no longer attack you if you are a member of the guild.
* The lone mind flayer of the Drow Stronghold hides the Scroll of the Illithids and drops it when it dies.
* Traps run on real seconds instead of depending on the FPS, and they stop while the game is paused.
* Some triggers that never fired in seven levels work now.
* The message of a place does not show again until 30 seconds after you left it, so a fight in and out of a cell no longer repeats it, and the message of an event that is over (a trap that ran, creatures that came out) shows only while the event can happen.

**Creatures**

* Trolls need fire (or a very thorough hacking while down!) to die. Otherwise, they'll keep standing up to fight. The code was already partially in the game. Your spells hit a troll that is down: fire and acid (Fireball, Melf's Acid Arrow) end it for good.
* Creatures take fall damage, and long falls always hurt, whatever the frame rate.
* With Caster AI, the liches, illithids, drow mages, drow priestesses and clerics are dangerous: each kind has its own spells, they protect themselves the moment they notice you, they keep their distance and cast every few seconds, and they fight hand to hand when their magic runs out. They do not hit their own allies with a hold. New spells come with it: Mirror Image, Minor Globe of Invulnerability and Spiritual Hammer for you and them, Flame Strike for the high priestesses and the Mind Blast of the illithids. A hit while a caster casts ruins its spell. Spiritual Hammer puts a blue throwing hammer of force into your hand for a minute per level: your attack throws it, it never runs out, and it counts as a magic weapon.
* With Improved AI (the setting that was Improved pathfinding), creatures handle corners and ladders better, and they notice you only along an open way: a wall or a closed door hides you, and an alarm stops at a closed door. Humanoid creatures open unlocked doors, but only once they fight you. A closed door stops blows in both directions. Creatures that would attack after a talk join their friends when a fight starts in front of them.

**New gear** (the New gear setting, on by default)

* Seven new magic items (Mirror Shield, Boots of Free Action, Gloves of the Archer, Cloak of Fire Resistance, Belt of Dwarvenkind, Ring of Regeneration, Plate Mail of Fire Resistance), five new wands, the Rod of Spellbreaking (Dispel Magic for every class, charged again at each rest, in a locked cell of PRISON), and the magic items that 1.3 has rules for but never gives you, in the market of Waterdeep as the missions go on, in the dungeon and in a treasure.
* The Amulets of Protection cost more as the plus goes up: 1500, 3500, 8000, 20000 and 45000 gold (the original asks 1500 for each plus). The Cloaks of Protection cost the same as the amulet of their plus: 1500, 3500 and 8000 gold (the original asks 10000, 20000 and 30000). Bolts cost a little more than the arrows of the same plus: 2, 30 and 75 gold for a Bolt, a Bolt +1 and a Bolt +2 (the original asks 1, 300 and 300).
* Creatures leave more gold, and undead and intelligent creatures leave gems (Bloodstone, Pearl, Ruby, Diamond, Star Sapphire) that the market buys.
* Bows and arrows: the bonuses to hit of the bow and the arrow add, and for the damage the larger of the two counts. The market sells Arrows +1, +2 and +3, Fire, Acid and Dispelling Arrows as the missions go on; each tier comes in a number and the one before it then has no limit. See [docs/re/combat.md](docs/re/combat.md), "Bows and arrows of the new gear".
* Daland gives the Mace of Disruption for the altar of Kelemvor, a Flame Tongue waits in DROW2 for the troll fights, a Dagger of Venom waits behind a lock in DROW5, and the red dragon guards a treasure. See [docs/re/objects.md](docs/re/objects.md), "New gear".

**Single class mage and thief gear** (on by default)

* A character with one class gets offers that nobody else gets. No new powers, only gear, and it is not free.
* A mage: Aleena Paladinstar sells wands (one more Wand of Magic Missiles at each reward of Khelben), bundles of scrolls of spells you know, the Bracers of Defense AC2 and three Pearls of Power. A Pearl of Power gives back one spent spell slot of its level, once in each dungeon level and again after a rest.
* A thief: Nalbas Oddpepper sells a short bow with Venom Arrows and a few Potions of Invisibility. Mirt the Merchant opens his old guild things from mission 3: Leather Armor +2, Master Lockpicks, Boots of Elvenkind (Move Silently 95), Bracers of Archery (+2 to hit with arrows and bolts), the Short Sword of Quickness, a Girdle of Hill Giant Strength, Venom Arrows, and after the beholder caves the Short Bow of Lightning +3 (+3 to hit, electric damage with each arrow).
* The market of Waterdeep also gets a Wand of Paralyzation and a Wand of Lightning Bolts. The new items need the New gear setting too. See [docs/re/scripts.md](docs/re/scripts.md), "The class gear".

**The dragon Tamaramagil** (on by default)

* The red dragon of the Temple of the Drow (DROW2), which 1.3 has in its files but never places, rests in her hall and asks you for a favor. Her fire breath comes with a warning and can be dodged, her hatchlings join two at a time, and her hoard is one of the best treasures of the game. See [docs/re/dragon.md](docs/re/dragon.md).

**The phylactery of the lich** (on by default)

* Morik Stormhand, the lich of the Crypts of Clangeddin, protects himself with four spells the moment he sees you, and only a Dispel Magic takes them away. His phylactery is hidden in the crypts before his room. Break it and he fights without them; break it during the fight and they end at once. Barander and the dust of the crypts give hints. See [docs/re/lich.md](docs/re/lich.md).

**Hidden curses** (on by default)

* The scroll that Xabash gives you looks like a plain Magic Scroll, and its description tells nothing of the curse. Read it and you learn what it is: the name and the description change for good, and the message log tells what the curse did to you. The original game names it a Cursed Scroll and keeps no secret.

**The body of Asborn** (on by default)

* In the Garden of the Drow the message about the remains of Asborn also shows when you reach the Crystal Rose, not only on one tile two rooms away that you can miss, and still only once. His body lies on the floor next to the rose. See [docs/re/quests.md](docs/re/quests.md), "The body of Asborn".

**Traps in scenery** (on by default)

* The fire trap in a crate of the Yawning Portal is built into the original game, and no search for traps finds it. With this setting Find/Remove Traps (the key F) finds it like any other trap when you stand in front of the crate, and you can disable it: the crate then breaks with no fire. See [docs/re/character.md](docs/re/character.md), "Find/Remove Traps".

**Controls**

* A separate Climb Wall key, so Activate no longer tries to climb a wall when you pull a lever.
* Walking into a lever, a button or a sign no longer works it (and no longer fills the log with its message): use Activate.
* Typed names follow the keyboard layout of the system: dead keys, AltGr and accented letters work.

Each fix can be turned off with an `-orig` command line option to compare with version 1.3 (the AI changes with the Improved AI setting), and [docs/audit/defects-1.3.md](docs/audit/defects-1.3.md) has the full list.

## Game files

This repository does not contain game files.
You must own a copy of Descent to Undermountain to use this project.

## Downloads during installation

The installer and the content manager (`ascent-content`) can download the 1.3 patch, the optional upscaled textures and movies, the translations and the replacement music.
The server they download this content from uses Cloudflare.

Some internet providers block Cloudflare addresses at some times. For example, providers in Spain block them during football matches.
If a download stops with a timeout, try again later or use a VPN.
Then start "ASCENT-DTU Content" from the Start menu to download the files that are missing.

The upscaled files are not necessary to play. The 1.3 patch is also available at [The Patches Scrolls](https://www.patches-scrolls.de/patch/1215/7/41518/download).

## Troubleshooting

Each run writes a log in `%APPDATA%\ASCENT-DTU\logs` (on Linux `~/.local/share/ASCENT-DTU/logs`). If the game fails or crashes, send the newest `ascent-*.log` (and the `.dmp` file with the same name after a crash).
See [docs/debug_logs.md](docs/debug_logs.md).

## Source layout

- `engine/`: the Descent 1 source release (version 1.5) from Parallax Software. It is the base of the port.
- `tools/`: Python tools that read the original game files.
- `docs/formats/`: the file format documents.

See [docs/README.md](docs/README.md) for the documents and [CONTRIBUTING.md](CONTRIBUTING.md) to contribute.

## License

The code in `engine/` is the property of Parallax Software Corporation.
The Parallax license permits use and derivative works only for non-commercial purposes.
The full text is in `engine/readme.txt`. This project is non-commercial.

## Legal

Descent to Undermountain is a trademark of its owners.
This project has no connection with Interplay or with Wizards of the Coast.
