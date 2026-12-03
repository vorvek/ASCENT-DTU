/*
 * ASCENT: new file. The body of Asborn Moonstar in DROW5. See dtuasborn.h
 * and docs/re/quests.md, "The body of Asborn". Nothing of this file is in
 * DTUGAME.EXE.
 *
 * A request of the user (2026-12-02): the text of trigger 19 at the tile of
 * the rose, and a human body on the floor there, with the look of Durnan.
 * Khelben sends the player to find Asborn (FETXTE 433), the message tells
 * that he starved to death at the very feet of the rose, and Khelben's next
 * text says "So you found poor Asborn". 1.3 has no body for it: its level fix
 * of DROW5 removes object 84 (a dead zombie, zom_n.pof, segment 432) and no
 * other object lies there.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "inferno.h"
#include "args.h"
#include "dtuobj_int.h"
#include "segment.h"
#include "gameseg.h"
#include "polyobj.h"
#include "piggy.h"
#include "dtuopts.h"
#include "dtuxp.h"
#include "dtufile.h"
#include "dtuasborn.h"

#define ASBORN_ARCHIVE	"PORTAL.EGG"
#define ASBORN_MODEL	"durnan.pof"

// The textures of durnan.pof, in the order of its $MONSTER line (YPINN.BIN
// and the other tables that have Durnan). DROW.EGG has g_a01 only.
static char *Asborn_textures[] = {
	"hum_mf01", "hum_mf02", "hum_mf06", "hum_mf07", "hum_mf08", "hum_mf10", "hum_mf11", "hum_mf12", "hum_mf13",
	"hum_mf14", "g_a01", "guant4br", "guant4ar", "guant4af", "guant4bf", "guant4e", "hum_mf03", "hum_mf04", "hum_mf05",
};
#define N_ASBORN_TEXTURES	((int) (sizeof(Asborn_textures) / sizeof(Asborn_textures[0])))

// The line of Durnan with another name, no gold, no experience, no sounds
// and no weapon: the type is only ever a body. The $MONSTER_AI line is that
// of Durnan.
static const char Asborn_line[] =
	"$MONSTER speeds=15.0 6 30.0 score_value=0 mass=40.0 drag=0.033 lighting=0.0 picture=blank.bbm attack_type=melee "
	"state_times=1.0 1.0 0.5 0.5 1.0 1.0 1.0 0.5 1.2 1.00 name=\"asborn\" thaco=9 armor_class=10 max_hit_points=20 "
	"model=" ASBORN_MODEL " hum_mf01.bbm hum_mf02.bbm hum_mf06.bbm hum_mf07.bbm hum_mf08.bbm hum_mf10.bbm hum_mf11.bbm "
	"hum_mf12.bbm hum_mf13.bbm hum_mf14.bbm g_a01.bbm guant4br.bbm guant4ar.bbm guant4af.bbm guant4bf.bbm guant4e.bbm "
	"hum_mf03.bbm hum_mf04.bbm hum_mf05.bbm dead_adjust=2 iq=130";
static const char Asborn_ai_line[] =
	"$MONSTER_AI 6 40 170 135 135 179 0.8 0.7 0.6 0.5 0.4 3.0 3.0 3.0 3.0 3.0 0 0 1 1 3 -100 -200 -300 -400 -500 0 -100 -200 -300 -400";

// Segment 435 (x -352.5 to -332.5, z 235 to 255, floor at y 0.25), the rose
// at its center (-342.5, 11.5, 245). The last frame of DIE of durnan.pof
// (frame 95) lies along the z axis of the model, from -6.1 to 9.9, and is
// -2.9 to 5.0 wide on its x axis. With heading 270 the body lies along -x
// on the side of the rose toward z 235, from x -349.9 to -333.9 and z 236.1
// to 244.0: inside the segment, off the line from segment 434 to the rose.
// corpse_on_floor() puts it on the floor.
static const vms_vector Body_pos = { -340 * F1_0, 5 * F1_0, 239 * F1_0 };
#define BODY_HEADING	0xC000

int Dtu_asborn_body = 1;			// the menu line (dtuopts_table.h)
static int Asborn_arg = -1;			// -origobj, -noasborn, -noimprovements: 0 for this run
static int Asborn_type = -1;		// the $MONSTER line of the body, -1: none

int dtu_asborn_on(void)
{
	if (Asborn_arg < 0)
		Asborn_arg = !FindArg("-origobj") && !FindArg("-noasborn") && !FindArg("-noimprovements");
	return Dtu_asborn_body && Asborn_arg;
}

static int in_level(void)
{
	return Dtu_script_level == DTU_ASBORN_LEVEL;
}

//------------------------------------------------------------------------
// The table line

void dtu_asborn_tables(const char *level_name, int n_ais, void (*parse_line)(char *line))
{
	char line[1024];
	int n = N_robot_types, added;

	Asborn_type = -1;
	if (level_name == NULL || strnicmp(level_name, "drow5", 5) || (level_name[5] != 0 && level_name[5] != '.'))
		return;
	if (n <= 0 || n >= MAX_ROBOT_TYPES || n_ais != n) {
		dtu_log("Body of Asborn: the table of %s has %d $MONSTER and %d $MONSTER_AI lines: no body\n", level_name, n, n_ais);
		return;
	}
	if (polyobj_find_model(ASBORN_MODEL) < 0 && piggy_load_egg_model(ASBORN_ARCHIVE, ASBORN_MODEL) < 0) {
		dtu_log("Body of Asborn: the model %s of %s is not there: no body\n", ASBORN_MODEL, ASBORN_ARCHIVE);
		return;
	}
	added = piggy_load_egg_bitmaps(ASBORN_ARCHIVE, Asborn_textures, N_ASBORN_TEXTURES);
	strncpy(line, Asborn_line, sizeof(line) - 1);
	line[sizeof(line) - 1] = 0;
	parse_line(line);
	if (N_robot_types != n + 1 || Robot_info[n].model_num < 0 || stricmp(Pof_names[Robot_info[n].model_num], ASBORN_MODEL)) {
		dtu_log("Body of Asborn: the line did not go in\n");
		return;
	}
	strncpy(line, Asborn_ai_line, sizeof(line) - 1);
	line[sizeof(line) - 1] = 0;
	parse_line(line);
	Asborn_type = n;
	dtu_log("Body of Asborn: $MONSTER line %d, model %d, %d textures of %s\n", n, Robot_info[n].model_num, added, ASBORN_ARCHIVE);
}

//------------------------------------------------------------------------
// The body

int dtu_asborn_is(object *obj)
{
	return obj && obj->type == OBJ_ROBOT && Asborn_type >= 0 && obj->id == Asborn_type && in_level();
}

static object *find_body(void)
{
	int i;

	for (i=1;i<=Highest_object_index;i++)
		if (dtu_asborn_is(&Objects[i]) && !(Objects[i].flags & OF_SHOULD_BE_DEAD))
			return &Objects[i];
	return NULL;
}

void dtu_asborn_level_setup(int has_state, int restore)
{
	vms_vector pos = Body_pos;
	vms_angvec a = { 0, 0, BODY_HEADING };
	vms_matrix m;
	object *obj;
	int seg, n, pass;

	if (!in_level() || Asborn_type < 0)
		return;
	obj = find_body();
	if (!dtu_asborn_on()) {
		// A body of a level state that was saved with the setting on goes away.
		if (obj) {
			dtu_obj_log("asborn: the setting is off, obj %d goes away",(int)(obj-Objects));
			dtu_creature_remove(obj,"the setting The body of Asborn is off");
		}
		return;
	}
	if (obj) {
		dtu_obj_log("asborn: the body is obj %d in segment %d at %.2f %.2f %.2f",(int)(obj-Objects),obj->segnum,
			f2fl(obj->pos.x),f2fl(obj->pos.y),f2fl(obj->pos.z));
		return;
	}
	// With a saved state the restore follows and replaces the objects; a
	// state with no body (one from before the setting) gets it at its
	// restore.
	if (has_state && !restore)
		return;
	seg = find_point_seg(&pos,-1);
	if (seg < 0) {
		dtu_obj_log("asborn: no segment at the place of the body");
		return;
	}
	vm_angles_2_matrix(&m,&a);
	n = obj_create(OBJ_ROBOT,Asborn_type,seg,&pos,&m,i2f(4),CT_AI,MT_PHYSICS,RT_POLYOBJ);
	if (n < 0)
		return;
	obj = &Objects[n];
	obj->shields = 0;			// setup_creature() makes it a body (0x4787A)
	obj->dtu.m_1b0 = 0;			// no script
	obj->contains_type = -1;
	obj->contains_count = 0;
	pass = Level_setup_pass;
	Level_setup_pass = 1;
	setup_creature(obj);
	Level_setup_pass = pass;
	dtu_obj_log("asborn: the body is obj %d (type %d) in segment %d at %.2f %.2f %.2f",n,Asborn_type,obj->segnum,
		f2fl(obj->pos.x),f2fl(obj->pos.y),f2fl(obj->pos.z));
}
