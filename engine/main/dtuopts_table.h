/*
 * ASCENT: the table of the settings of ascent.cfg (dtuopts.h). It is not in
 * the executable.
 *
 * This is the one list of the settings. It feeds:
 * - dtuopts.c: the keys of ascent.cfg, the ranges and the defaults (read,
 *   write, session log),
 * - dtufe.c: the Improvements menu and the Graphics menu (the order of the
 *   lines, the groups, the texts and the value names),
 * - installer/src/ascent_launcher.c: the settings of the launcher, which
 *   reads and writes the same keys of ascent.cfg without the game code.
 *
 * DTU_OPT_TABLE(X, H) calls, in the order of the menus:
 *   X(key, var, def, min, max, menu, labels, text)  for each setting
 *   H(menu, text)                                    for the heading of a group
 * key: the name in ascent.cfg. var: the int variable of the game (declared
 * below). def: the default, which dtu_opts_load sets before it reads the
 * files. menu: DTU_MENU_IMPR (a check box line of Improvements),
 * DTU_MENU_GFX (a choice of Graphics) or DTU_MENU_NONE (only in ascent.cfg).
 * labels: the value names of a choice (DTU_LBL_*). text: the line of the
 * menu (English; the catalogs translate it, LN in dtulang.h).
 *
 * A heading starts a group: the menus show an empty line above it.
 * tools/lang_extract.py reads the texts of this file.
 */
#ifndef _DTUOPTS_TABLE_H
#define _DTUOPTS_TABLE_H

#define DTU_MENU_NONE	0
#define DTU_MENU_IMPR	1
#define DTU_MENU_GFX	2

// The value names of the choices of the Graphics menu
#define DTU_LBL_CHECK		0		// a check box (Improvements)
#define DTU_LBL_ONOFF		1
#define DTU_LBL_RENDERER	2
#define DTU_LBL_SHADER		3
#define DTU_LBL_SCALE		4
#define DTU_LBL_COUNT		5

// The lines of Graphics from this one on (the index in the menu, "Improved
// occlusion") need the GPU renderer: with the software renderer they are dark
#define DTU_OPT_GFX_FIRST_GPU	4

#define DTU_OPT_LABELS_ONOFF	LN("Off"), LN("On")
#define DTU_OPT_LABELS_RENDERER	LN("Software"), LN("GPU")
#define DTU_OPT_LABELS_SHADER	LN("Off"), LN("Subtle"), LN("VGA")
// the internal resolution, from x1/2 (0, dtuopts.h) to x6
#define DTU_OPT_LABELS_SCALE	"x1/2", "x1", "x2", "x3", "x4", "x5", "x6"

#define DTU_OPT_TABLE(X, H) \
	/* Improvements */ \
	X("ImprovedPhysics",     Dtu_improved_physics,     1, 0, 1, DTU_MENU_IMPR, DTU_LBL_CHECK, LN("Improved physics")) \
	X("ImprovedJump",        Dtu_improved_jump,        1, 0, 1, DTU_MENU_IMPR, DTU_LBL_CHECK, LN("Improved jump controls")) \
	X("Crouch",              Dtu_crouch,               1, 0, 1, DTU_MENU_IMPR, DTU_LBL_CHECK, LN("Crouch")) \
	X("ImprovedAI",          Dtu_improved_ai,          1, 0, 1, DTU_MENU_IMPR, DTU_LBL_CHECK, LN("Improved AI")) \
	X("CasterAI",            Dtu_caster_ai,            1, 0, 1, DTU_MENU_IMPR, DTU_LBL_CHECK, LN("Caster AI")) \
	X("ImprovedBody",        Dtu_improved_body,        1, 0, 1, DTU_MENU_IMPR, DTU_LBL_CHECK, LN("Improved 3D body")) \
	X("TargetHint",          Dtu_target_hint,          1, 0, 1, DTU_MENU_IMPR, DTU_LBL_CHECK, LN("Target hint")) \
	X("SafeMusic",           Dtu_safe_music,           0, 0, 1, DTU_MENU_IMPR, DTU_LBL_CHECK, LN("Streaming safe music")) \
	X("MissSound",           Dtu_miss_sound,           1, 0, 1, DTU_MENU_IMPR, DTU_LBL_CHECK, LN("Miss sound")) \
	X("RulebookItems",       Dtu_rulebook_items,       0, 0, 1, DTU_MENU_IMPR, DTU_LBL_CHECK, LN("Rulebook items")) \
	X("MaxHpOnLevelUp",      Dtu_max_hp_level_up,      0, 0, 1, DTU_MENU_IMPR, DTU_LBL_CHECK, LN("Maximum HP on level up")) \
	X("InvisibilityRules",   Dtu_invis_rules,          1, 0, 1, DTU_MENU_IMPR, DTU_LBL_CHECK, LN("Invisibility rules")) \
	X("VerboseCombatLog",    Dtu_verbose_combat,       0, 0, 1, DTU_MENU_IMPR, DTU_LBL_CHECK, LN("Verbose combat log")) \
	H(DTU_MENU_IMPR, LN("Restored and new content")) \
	X("RestoredDragon",      Dtu_restored_dragon,      1, 0, 1, DTU_MENU_IMPR, DTU_LBL_CHECK, LN("The dragon Tamaramagil")) \
	X("NewGear",             Dtu_new_gear,             1, 0, 1, DTU_MENU_IMPR, DTU_LBL_CHECK, LN("New gear")) \
	X("LichPhylactery",      Dtu_lich_phylactery,      1, 0, 1, DTU_MENU_IMPR, DTU_LBL_CHECK, LN("The phylactery of the lich")) \
	X("ClassGear",           Dtu_class_gear,           1, 0, 1, DTU_MENU_IMPR, DTU_LBL_CHECK, LN("Single class mage and thief gear")) \
	X("HiddenCurses",        Dtu_hidden_curses,        1, 0, 1, DTU_MENU_IMPR, DTU_LBL_CHECK, LN("Hidden curses")) \
	X("AsbornBody",          Dtu_asborn_body,          1, 0, 1, DTU_MENU_IMPR, DTU_LBL_CHECK, LN("The body of Asborn")) \
	X("SceneryTraps",        Dtu_scenery_traps,        1, 0, 1, DTU_MENU_IMPR, DTU_LBL_CHECK, LN("Traps in scenery")) \
	/* Graphics: from "Improved occlusion" on, the GPU renderer only (GFX_FIRST_GPU of dtufe.c) */ \
	X("GpuRenderer",         Dtu_gpu_renderer,         1, 0, 1, DTU_MENU_GFX, DTU_LBL_RENDERER, LN("Renderer")) \
	X("AnimInterpolation",   Dtu_anim_interp,          1, 0, 1, DTU_MENU_GFX, DTU_LBL_ONOFF, LN("Animation interpolation")) \
	X("Lowres43",            Dtu_fix_lowres_aspect,    0, 0, 1, DTU_MENU_GFX, DTU_LBL_ONOFF, LN("4:3 screen")) \
	X("ImprovedLighting",    Dtu_improved_lighting,    1, 0, 1, DTU_MENU_GFX, DTU_LBL_ONOFF, LN("Improved lighting")) \
	X("ImprovedOcclusion",   Dtu_improved_occlusion,   1, 0, 1, DTU_MENU_GFX, DTU_LBL_ONOFF, LN("Improved occlusion")) \
	X("RenderScale",         Dtu_render_scale,         3, DTU_RENDER_SCALE_MIN, DTU_RENDER_SCALE_MAX, DTU_MENU_GFX, DTU_LBL_SCALE, LN("Internal resolution")) \
	X("UpscaledTextures",    Dtu_upscaled_textures,    1, 0, 1, DTU_MENU_GFX, DTU_LBL_ONOFF, LN("Upscaled textures")) \
	X("UpscaledMovies",      Dtu_upscaled_movies,      1, 0, 1, DTU_MENU_GFX, DTU_LBL_ONOFF, LN("Upscaled movies")) \
	X("ImprovedModels",      Dtu_improved_models,      1, 0, 1, DTU_MENU_GFX, DTU_LBL_ONOFF, LN("Improved models")) \
	X("Anisotropic",         Dtu_anisotropic,          1, 0, 1, DTU_MENU_GFX, DTU_LBL_ONOFF, LN("Anisotropic filtering")) \
	X("AmbientOcclusion",    Dtu_ambient_occlusion,    0, 0, 1, DTU_MENU_GFX, DTU_LBL_ONOFF, LN("Ambient occlusion")) \
	X("Shader",              Dtu_shader,               DTU_SHADER_SUBTLE, DTU_SHADER_OFF, DTU_SHADER_VGA, DTU_MENU_GFX, DTU_LBL_SHADER, LN("Shader")) \
	X("ImprovedInfravision", Dtu_improved_infravision, 1, 0, 1, DTU_MENU_GFX, DTU_LBL_ONOFF, LN("Improved infravision")) \
	/* only in ascent.cfg (the options -killxpmessage and -nokillxpmessage) */ \
	X("KillXpMessage",       Dtu_kill_xp_message,      1, 0, 1, DTU_MENU_NONE, DTU_LBL_CHECK, "")

// The ranges of dtuopts.h (the launcher does not include it)
#ifndef DTU_RENDER_SCALE_MIN
#define DTU_RENDER_SCALE_MIN	0
#define DTU_RENDER_SCALE_MAX	6
#endif
#ifndef DTU_SHADER_OFF
#define DTU_SHADER_OFF		0
#define DTU_SHADER_SUBTLE	1
#define DTU_SHADER_VGA		2
#endif

// The variables of the game (the headers of the systems declare them too)
#define DTU_OPT_EXTERN(key, var, def, min, max, menu, labels, text)	extern int var;
#define DTU_OPT_NO_HEADING(menu, text)
DTU_OPT_TABLE(DTU_OPT_EXTERN, DTU_OPT_NO_HEADING)
#undef DTU_OPT_EXTERN

#endif
