/*
 * ASCENT: new file. The invisibility rules of the port: a decision of the
 * user of 2026-12-02, after the rules of Baldur's Gate. They are not in 1.3.
 * See dtuinvis.c and docs/re/combat.md, "Invisibility rules".
 *
 * 1.3 (0x44300, 0x56FF6, 0x9002C, 0xAFB55): a weapon attack or a spell
 * missile ends Invisibility (effect bit 17), and Improved Invisibility (bit
 * 16) never ends by an attack. A worn cloak sets its effect again on the
 * next frame: the Elven Cloak (armor 46, Invisibility) and the Chameleon
 * Cloak (armor 44, Improved Invisibility) keep the wearer invisible in a
 * fight.
 *
 * The rules of the port, for the player:
 * - A hostile action: a weapon attack, a spell missile, Burning Hands, a
 *   spell on a creature that makes it hostile.
 * - Invisibility (the spell, the Potion of Invisibility): a hostile action
 *   ends it.
 * - The Cloak of Invisibility: a hostile action makes the wearer visible
 *   for one minute; then the cloak makes the wearer invisible again.
 * - Improved Invisibility and the Chameleon Cloak: a hostile action makes
 *   the invisibility weak for one minute. The creatures see the player, but
 *   one that does not see invisible creatures has -4 to hit the player
 *   (armor class 4 better) and the player has +4 to the saving throws
 *   against it.
 * - One timer for all of them: each hostile action starts the minute
 *   again. A change of the cloak or a new cloak does not end it. A new cast
 *   of Invisibility or Improved Invisibility and a Potion of Invisibility
 *   end it (the invisibility is full again).
 * - The timer is in the player record of a save (the seconds left at record
 *   offset 0x47; 1.3 writes the end time of a spell in the hand there and
 *   never reads it).
 * - The creatures keep the rules of 1.3.
 *
 * The setting: the line "Invisibility rules" of the Improvements menu
 * (Dtu_invis_rules, dtuopts.h), on by default. The options -originvis,
 * -origcombat and -noimprovements clear it for one run.
 */
#ifndef _DTUINVIS_H
#define _DTUINVIS_H

#include "object.h"

#define DTU_INVIS_EXPOSE_SECONDS	60		// one minute
#define DTU_INVIS_WEAK_BONUS		4		// armor class and saving throws

// The record offset of the seconds left (int, 0: none)
#define DTU_P_INVIS_EXPOSED		0x0047

// 1 if the rules of the port are on
int dtu_invis_rules(void);

// The player is invisible to the creatures (effect bit 16 or 17, and with
// the rules no hostile action in the last minute)
int dtu_invis_player_hidden(void);

// The weak invisibility of Improved Invisibility and the Chameleon Cloak
// after a hostile action
int dtu_invis_player_weak(void);

// The weak invisibility of the player counts against this creature: it
// does not see invisible creatures (dtu_thief_sees_invisible)
int dtu_invis_weak_vs(object *creature);

// A hostile action of the player. what: for the session log.
void dtu_invis_hostile(const char *what);

// A cast of Invisibility or Improved Invisibility, or a Potion of
// Invisibility: the invisibility is full again
void dtu_invis_renew(void);

// dtuchar.c, worn_effects: a worn cloak (armor id) has just set its effect
void dtu_invis_cloak_on(int armor_id);

// Each frame (dtuchar.c): the end of the minute
void dtu_invis_frame(void);

// The player record: the seconds left in a save, and the value of a loaded
// save (made an end time at the level start)
int dtu_invis_record_seconds(void);
void dtu_invis_from_record(int seconds);
void dtu_invis_level_start(void);
void dtu_invis_reset(void);

#endif
