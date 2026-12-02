/*
 * ASCENT: new file. The invisibility rules of the port (dtuinvis.h). They
 * are not in 1.3.
 */
#include <stdio.h>
#include <string.h>

#include "inferno.h"
#include "types.h"
#include "fix.h"
#include "object.h"
#include "game.h"
#include "gauges.h"
#include "bm.h"
#include "digi.h"
#include "args.h"
#include "dtuobj.h"
#include "dtuchar.h"
#include "dtuspell.h"
#include "dtuthief.h"
#include "dtulang.h"
#include "dtuopts.h"
#include "dtuinvis.h"

#define CLOAK_CHAMELEON		44		// armor 44: Improved Invisibility while worn
#define CLOAK_INVISIBILITY	46		// armor 46: Invisibility while worn
#define FX_BOTH				(DTU_FX_IMP_INVIS|DTU_FX_INVISIBLE)

// The end of the minute after the last hostile action (GameTime)
static fix Exposed_until;
static int Exposed;
// The seconds left of a loaded save, for the level start
static int Load_left;
// -originvis, -origcombat, -noimprovements: -1 before the first test
static int Rules_arg = -1;

int dtu_invis_rules(void)
{
	if (Rules_arg < 0)
		Rules_arg = !FindArg("-originvis") && !FindArg("-origcombat") && !FindArg("-noimprovements");
	return Dtu_invis_rules && Rules_arg;
}

static object *player(void)
{
	object *p = ConsoleObject;

	return (p && p->type == OBJ_PLAYER) ? p : NULL;
}

static int exposed(void)
{
	return Exposed && !dtu_time_past(Exposed_until);
}

int dtu_invis_player_hidden(void)
{
	object *p = player();

	if (!p || !(p->dtu.m_88 & FX_BOTH))
		return 0;
	return !(dtu_invis_rules() && exposed());
}

int dtu_invis_player_weak(void)
{
	object *p = player();

	return p && (p->dtu.m_88 & DTU_FX_IMP_INVIS) && dtu_invis_rules() && exposed();
}

int dtu_invis_weak_vs(object *creature)
{
	return creature && creature->type == OBJ_ROBOT && dtu_invis_player_weak() && !dtu_thief_sees_invisible(creature);
}

// The name of the source of an invisibility: the worn cloak, else the
// spell, in the language
static const char *armor_name(int id)
{
	if (id < 0 || id >= N_armor_types)
		return "?";
	return dtu_tr_name(dtu_item_shown_name(OBJ_ARMOR, id, Armor_info[id].name));
}

static const char *source_name(int improved)
{
	int cloak = dtu_char_cloak_id();

	if (improved)
		return cloak == CLOAK_CHAMELEON ? armor_name(CLOAK_CHAMELEON) : dtu_spell_name(24);
	return cloak == CLOAK_INVISIBILITY ? armor_name(CLOAK_INVISIBILITY) : dtu_spell_name(26);
}

void dtu_invis_hostile(const char *what)
{
	object *p = player();
	int was, bits, cloak;

	if (!p || !dtu_invis_rules())
		return;
	bits = p->dtu.m_88 & FX_BOTH;
	if (!bits)
		return;
	was = exposed();
	cloak = dtu_char_cloak_id();

	// Invisibility of a spell or a potion ends. The bit of the Cloak of
	// Invisibility stays: the cloak only waits.
	if ((bits & DTU_FX_INVISIBLE) && cloak != CLOAK_INVISIBILITY) {
		p->dtu.m_88 &= ~DTU_FX_INVISIBLE;
		if (!(bits & DTU_FX_IMP_INVIS))
			p->dtu.m_c8[0] = 0;		// the shared timer +0xC8; Improved Invisibility keeps it
		bits &= ~DTU_FX_INVISIBLE;
		digi_play_sample(161, F1_0);		// the end sound of the invisibilities (0x9002C)
		if (!bits) {
			Exposed = 0;
			HUD_init_message(LN("%s: hostile action! Invisibility lost."), dtu_spell_name(26));
			dtu_char_log("invisibility rules: %s ends Invisibility", what);
			dtu_char_update();
			return;
		}
	}

	Exposed_until = GameTime + i2f(DTU_INVIS_EXPOSE_SECONDS);
	Exposed = 1;
	if (!was) {
		if (bits & DTU_FX_IMP_INVIS)
			HUD_init_message(LN("%s: hostile action! Weak invisibility (-4 AC, +4 to saves) for one minute."), source_name(1));
		else
			HUD_init_message(LN("%s: hostile action! Invisibility lost for one minute."), source_name(0));
	}
	dtu_char_log("invisibility rules: %s, %s for %d seconds%s", what, (bits & DTU_FX_IMP_INVIS) ? "weak invisibility" : "visible",
		DTU_INVIS_EXPOSE_SECONDS, was ? " (again)" : "");
}

void dtu_invis_renew(void)
{
	if (!dtu_invis_rules())
		return;
	if (Exposed)
		dtu_char_log("invisibility rules: a new invisibility ends the minute");
	Exposed = 0;
	Load_left = 0;
}

void dtu_invis_cloak_on(int armor_id)
{
	if (!dtu_invis_rules() || exposed())
		return;
	if (armor_id == CLOAK_CHAMELEON || armor_id == CLOAK_INVISIBILITY) {
		HUD_init_message(LN("%s: invisible."), armor_name(armor_id));
		dtu_char_log("invisibility rules: armor %d put on, invisible", armor_id);
	}
}

void dtu_invis_frame(void)
{
	object *p = player();

	if (!Exposed || !dtu_time_past(Exposed_until))
		return;
	Exposed = 0;
	if (!p || !dtu_invis_rules())
		return;
	if (p->dtu.m_88 & FX_BOTH) {
		HUD_init_message(LN("%s: invisible."), source_name((p->dtu.m_88 & DTU_FX_IMP_INVIS) != 0));
		dtu_char_log("invisibility rules: the minute ends, invisible again");
	}
}

int dtu_invis_record_seconds(void)
{
	fix left;

	if (Load_left)
		return Load_left;
	if (!exposed())
		return 0;
	left = dtu_time_left(Exposed_until);
	return left > 0 ? f2i(left + F1_0 - 1) : 0;		// whole seconds, up
}

void dtu_invis_from_record(int seconds)
{
	Exposed = 0;
	// 1.3 writes an end time or 0x3FFFFFFF here (0x43A5A): only 1 to 60
	Load_left = (seconds > 0 && seconds <= DTU_INVIS_EXPOSE_SECONDS) ? seconds : 0;
}

void dtu_invis_level_start(void)
{
	if (!Load_left)
		return;
	Exposed_until = GameTime + i2f(Load_left);
	Exposed = 1;
	dtu_char_log("level start: invisibility rules, %d seconds left from the save", Load_left);
	Load_left = 0;
}

void dtu_invis_reset(void)
{
	Exposed = 0;
	Load_left = 0;
}
