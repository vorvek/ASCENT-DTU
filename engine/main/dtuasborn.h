/*
 * ASCENT: new file. The body of Asborn Moonstar in the garden of the drow
 * (DROW5), mission 24 (the Crystal Rose). It is not in 1.3. See
 * dtuasborn.c and docs/re/quests.md, "The body of Asborn".
 *
 * In 1.3 the text "You have found the tattered remains of Asborn" (message
 * 14 of DROW5.SAY) comes from trigger 19, the floor of segment 431, two
 * segments before the rose (object 7, segment 435). The garden is open
 * there: a player who comes to the rose from another side never sees the
 * text, and no body lies in the level. With the setting:
 * - the floor of the segment of the rose fires trigger 19 too. The trigger
 *   switches itself off (disable_trigger 19), so the text shows once,
 *   at whichever of the two segments the player enters first;
 * - a dead man lies on the floor next to the rose, with the model of Durnan
 *   (durnan.pof of PORTAL.EGG, an archive that DROW5 does not load).
 *
 * All of it is behind one setting: the line "The body of Asborn" of the
 * group "Restored and new content" of the Improvements menu
 * (Dtu_asborn_body, AsbornBody of ascent.cfg), on by default. The options
 * -origobj, -noasborn and -noimprovements clear it for one run.
 */
#ifndef _DTUASBORN_H
#define _DTUASBORN_H

#include "object.h"

#define DTU_ASBORN_LEVEL		27		// DROW5 (the line of DTU.MSN)
#define DTU_ASBORN_TRIGGER	19		// the floor of segment 431, message 14
#define DTU_ASBORN_SAY		14		// "You have found the tattered remains of Asborn..."
#define DTU_ASBORN_TRIGGER_SEG	431
#define DTU_ASBORN_ROSE_SEG	435		// the Crystal Rose, object 7

extern int Dtu_asborn_body;		// the menu line (dtuopts_table.h)

// 1 if the setting is on
int dtu_asborn_on(void);

// bmread.c, at the end of the load of the tables of a level: for DROW5,
// the model durnan.pof and its textures from PORTAL.EGG and a $MONSTER line
// "asborn" after the lines of the table, read with the reader of the tables
// (parse_line). n_ais: the count of the $MONSTER_AI lines. The line is
// there with the setting off too, so that a level state with the body
// keeps a valid type.
void dtu_asborn_tables(const char *level_name, int n_ais, void (*parse_line)(char *line));

// dtu_objects_level_setup(), each load and each restore of a level: the
// body in DROW5. With the setting on it is made when the level has none (a
// new level, or the restore of a state that has none); with the setting off
// a body of a state goes away. has_state: the level has a saved state;
// restore: the state was read.
void dtu_asborn_level_setup(int has_state, int restore);

// 1 if obj is the body of Asborn
int dtu_asborn_is(object *obj);

#endif
