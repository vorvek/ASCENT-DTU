ASCENT-DTU @VERSION@ for Linux (x86_64)
=======================================

ASCENT-DTU is a source port of Descent to Undermountain (Interplay, 1997,
version 1.3). It needs the game disc: this release has no game files.

Install
-------

    ./setup.sh

The setup asks for:

- the installation folder (default ~/.local/share/ASCENT-DTU/game; as root
  /opt/ascent-dtu, for all users),
- the game disc: a mounted CD, a copy of the disc in a folder, a disc
  image (.iso, or .cue with .bin), or a .zip archive with the disc or a
  disc image in it (for example the archive of archive.org; the setup
  reads it without unpacking it). An installed game is not enough, also
  not in a .zip archive,
- the language of the game (English, Spanish, German, French or Italian)
  and the optional downloads (upscaled textures and interface, upscaled
  movies, the text of the game in the other languages, the replacement
  music, the improved models).

It downloads the files of the 1.3 patch, makes the data folder, and makes
the command ascent-dtu (~/.local/bin) and a menu entry.

Without questions, for example:

    ./setup.sh --yes --source /media/cdrom --lang en --textures no

./setup.sh --help lists the options.

The setup needs curl or wget, unzip and sha256sum. For the icon it uses
icotool (package icoutils) or ImageMagick if one is installed.

Play
----

    ascent-dtu

Saves and settings: ~/.local/share/ASCENT-DTU. The game reads save games
of the DOS version 1.3.

Updates
-------

At start, at most once a day, ascent-dtu asks GitHub for a newer release
and shows a message when there is one. To update the program (the game
files, the downloaded packs and the settings stay):

    ascent-dtu --update

or download the Linux release from the release page, unpack it and run
./setup.sh --update in its folder. ascent-dtu --check shows the newest
release; ascent-dtu --updates off turns the check at start off.

Remove
------

    ~/.local/share/ASCENT-DTU/game/setup.sh --uninstall

It asks first. The saves and settings stay; --purge removes them too.

Licenses
--------

LICENSE-PARALLAX.txt: the Descent source code (Parallax Software license,
non-commercial use). LICENSE-SDL3.txt: SDL 3 (zlib license), linked into
the program.
