/*
 * ASCENT: the part of the launcher (ascent_launcher.c) without a window:
 * the settings of ascent.cfg from the one table of the settings
 * (engine/main/dtuopts_table.h), the text catalog of the program, and
 * content.ini. New, not in the DOS game. docs/install.md, "The launcher".
 */
#ifndef LAUNCHER_CORE_H
#define LAUNCHER_CORE_H

#include "inst.h"

// ---------------------------------------------------------------------
// The settings

// One line of the table: a setting (key != NULL) or the heading of a group
typedef struct {
	const char *key;		// the name in ascent.cfg; NULL for a heading
	int def, min, max;
	int menu;				// DTU_MENU_IMPR, DTU_MENU_GFX, DTU_MENU_NONE
	int labels;				// DTU_LBL_*
	const char *text;		// English
} lc_opt;

extern const lc_opt Lc_opts[];
extern const int Lc_n_opts;
// The value names of a choice (DTU_LBL_*): n names from min
const char *lc_label(int labels, int i);
int lc_n_labels(int labels);

#define LC_MAX_OPTS	64
#define LC_LANG_EN	0
#define LC_LANG_ES	1
#define LC_LANG_DE	2
#define LC_LANG_FR	3
#define LC_LANG_IT	4
#define LC_LANG_COUNT	5		// the order of DTU_LANG_* (engine/main/dtulang.h)

typedef struct {
	int value[LC_MAX_OPTS];		// by the index in Lc_opts (a heading has none)
	int lang;					// LC_LANG_*
} lc_settings;

// The settings as the game reads them (dtuopts.c): the defaults of the
// table, then default.cfg of the installation (install_cfg, may be NULL),
// then ascent.cfg of the user. Values out of range are clamped.
void lc_settings_load(lc_settings *s, const char *install_cfg, const char *user_cfg);
// Writes ascent.cfg: each line of the file stays (the keys of the
// controls, unknown keys), the lines of the settings and Language get the
// values of s, and the settings that the file does not have are added.
// 1 if written.
int lc_settings_save(const lc_settings *s, const char *user_cfg);

// The language of the launcher and of the content window (the same rule
// for both): Language= of ascent.cfg of the player, else Language= of
// default.cfg of the installation, else SetupLanguage= of default.cfg (the
// language of the setup program, which it always writes; the game does not
// read it), else English. lc_settings_load gives s->lang by this rule.
int lc_ui_lang(const char *install_cfg, const char *user_cfg);

int lc_opt_index(const char *key);		// -1 if not in the table
const char *lc_lang_code(int lang);		// "en", "es", "de", "fr", "it"
const char *lc_lang_label(int lang);	// the name of the language in that language (UTF-8)
int lc_lang_from_code(const char *code);	// -1 if unknown

// ---------------------------------------------------------------------
// The text of the program in the other languages: the catalogs of the
// program (engine/lang/<code>_port.catalog, docs/formats/lang.md), as UTF-8.

void lc_catalogs_load(void);		// the catalogs that are part of the program
void lc_catalog_load(int lang, const char *text);	// one language: the text of its catalog
// The text in the language lang (UTF-8): the translation of en, or en.
const char *lc_tr(int lang, const char *en);
int lc_has_tr(int lang, const char *en);	// 1 if the catalog of lang has a translation of en

// ---------------------------------------------------------------------
// content.ini (the [section] key=value format). 1 if found.
int lc_ini_get(const char *path, const char *section, const char *key, char *out, int size);

#endif
