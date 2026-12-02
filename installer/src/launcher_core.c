/*
 * ASCENT: the part of the launcher without a window. See launcher_core.h.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "launcher_core.h"

#define LN(s)	(s)
#include "dtuopts_table.h"

// ---------------------------------------------------------------------
// The table (the same lines as the menus of the game)

#define LC_ROW(key, var, def, min, max, menu, labels, text)	{ key, def, min, max, menu, labels, text },
#define LC_HEAD(menu, text)	{ NULL, 0, 0, 0, menu, 0, text },
const lc_opt Lc_opts[] = {
	DTU_OPT_TABLE(LC_ROW, LC_HEAD)
};
#undef LC_ROW
#undef LC_HEAD
const int Lc_n_opts = (int) (sizeof(Lc_opts) / sizeof(Lc_opts[0]));

static const char *Lbl_onoff[] = { DTU_OPT_LABELS_ONOFF };
static const char *Lbl_renderer[] = { DTU_OPT_LABELS_RENDERER };
static const char *Lbl_shader[] = { DTU_OPT_LABELS_SHADER };
static const char *Lbl_scale[] = { DTU_OPT_LABELS_SCALE };
static const char **Lbl[DTU_LBL_COUNT] = { NULL, Lbl_onoff, Lbl_renderer, Lbl_shader, Lbl_scale };
#define N_OF(a)	((int) (sizeof(a) / sizeof(a[0])))
static const int N_lbl[DTU_LBL_COUNT] = { 0, N_OF(Lbl_onoff), N_OF(Lbl_renderer), N_OF(Lbl_shader), N_OF(Lbl_scale) };

const char *lc_label(int labels, int i)
{
	if (labels <= 0 || labels >= DTU_LBL_COUNT || i < 0 || i >= N_lbl[labels])
		return "";
	return Lbl[labels][i];
}

int lc_n_labels(int labels)
{
	return labels > 0 && labels < DTU_LBL_COUNT ? N_lbl[labels] : 0;
}

int lc_opt_index(const char *key)
{
	int i;
	for (i = 0; i < Lc_n_opts; i++)
		if (Lc_opts[i].key && !strcmp(Lc_opts[i].key, key))
			return i;
	return -1;
}

const char *lc_lang_code(int lang)
{
	return lang == LC_LANG_ES ? "es" : "en";
}

int lc_lang_from_code(const char *code)
{
	if (!strcmp(code, "en")) return LC_LANG_EN;
	if (!strcmp(code, "es")) return LC_LANG_ES;
	return -1;
}

// ---------------------------------------------------------------------
// ascent.cfg

static void read_cfg(lc_settings *s, const char *path)
{
	FILE *f;
	char line[300];

	if (!path || !(f = fopen(path, "r")))
		return;
	while (fgets(line, sizeof(line), f)) {
		char *v = strchr(line, '=');
		int i;
		if (!v)
			continue;
		*v++ = 0;
		v[strcspn(v, "\r\n")] = 0;
		if (!strcmp(line, "Language")) {
			int l = lc_lang_from_code(v);
			if (l >= 0)
				s->lang = l;
			continue;
		}
		// dtuopts.c: the key of "Improved AI" until 2026-11-27
		if (!strcmp(line, "ImprovedPathfinding") && (i = lc_opt_index("ImprovedAI")) >= 0) {
			s->value[i] = atoi(v) != 0;
			continue;
		}
		if ((i = lc_opt_index(line)) >= 0) {
			int x = atoi(v);
			if (x < Lc_opts[i].min) x = Lc_opts[i].min;
			if (x > Lc_opts[i].max) x = Lc_opts[i].max;
			s->value[i] = x;
		}
	}
	fclose(f);
}

// The value of key in a settings file (the last line wins); -1 if the file
// has no valid language there
static int cfg_lang(const char *path, const char *key)
{
	FILE *f;
	char line[300];
	int l = -1, n = (int) strlen(key);

	if (!path || !(f = fopen(path, "r")))
		return -1;
	while (fgets(line, sizeof(line), f)) {
		line[strcspn(line, "\r\n")] = 0;
		if (!strncmp(line, key, n) && line[n] == '=') {
			int x = lc_lang_from_code(line + n + 1);
			if (x >= 0)
				l = x;
		}
	}
	fclose(f);
	return l;
}

int lc_ui_lang(const char *install_cfg, const char *user_cfg)
{
	int l;

	if ((l = cfg_lang(user_cfg, "Language")) >= 0) return l;
	if ((l = cfg_lang(install_cfg, "Language")) >= 0) return l;
	if ((l = cfg_lang(install_cfg, "SetupLanguage")) >= 0) return l;
	return LC_LANG_EN;
}

void lc_settings_load(lc_settings *s, const char *install_cfg, const char *user_cfg)
{
	int i;

	memset(s, 0, sizeof(*s));
	for (i = 0; i < Lc_n_opts && i < LC_MAX_OPTS; i++)
		s->value[i] = Lc_opts[i].def;
	read_cfg(s, install_cfg);
	read_cfg(s, user_cfg);
	s->lang = lc_ui_lang(install_cfg, user_cfg);
}

int lc_settings_save(const lc_settings *s, const char *user_cfg)
{
	FILE *f;
	char **lines = NULL, line[300], tmp[INST_PATH + 8];
	int n = 0, max = 0, i, ok;
	char done[LC_MAX_OPTS + 1];

	memset(done, 0, sizeof(done));
	if ((f = fopen(user_cfg, "r")) != NULL) {
		while (fgets(line, sizeof(line), f)) {
			line[strcspn(line, "\r\n")] = 0;
			if (n == max) {
				char **m = realloc(lines, (max = max ? max * 2 : 64) * sizeof(*lines));
				if (!m)
					break;
				lines = m;
			}
			lines[n++] = strdup(line);
		}
		fclose(f);
	}
	snprintf(tmp, sizeof(tmp), "%s.new", user_cfg);
	if (!(f = fopen(tmp, "w"))) {
		for (i = 0; i < n; i++)
			free(lines[i]);
		free(lines);
		return 0;
	}
	for (i = 0; i < n; i++) {
		char key[100], *eq = strchr(lines[i], '=');
		int k;
		if (eq && eq - lines[i] < (int) sizeof(key)) {
			memcpy(key, lines[i], eq - lines[i]);
			key[eq - lines[i]] = 0;
			if (!strcmp(key, "ImprovedPathfinding"))
				continue;		// ImprovedAI below holds it
			if (!strcmp(key, "Language")) {
				if (!done[LC_MAX_OPTS])
					fprintf(f, "Language=%s\n", lc_lang_code(s->lang));
				done[LC_MAX_OPTS] = 1;
				continue;
			}
			if ((k = lc_opt_index(key)) >= 0) {
				if (!done[k])
					fprintf(f, "%s=%d\n", key, s->value[k]);
				done[k] = 1;
				continue;
			}
		}
		fprintf(f, "%s\n", lines[i]);
	}
	for (i = 0; i < Lc_n_opts && i < LC_MAX_OPTS; i++)
		if (Lc_opts[i].key && !done[i])
			fprintf(f, "%s=%d\n", Lc_opts[i].key, s->value[i]);
	if (!done[LC_MAX_OPTS])
		fprintf(f, "Language=%s\n", lc_lang_code(s->lang));
	ok = fclose(f) == 0;
	for (i = 0; i < n; i++)
		free(lines[i]);
	free(lines);
	if (!ok) {
		remove(tmp);
		return 0;
	}
	remove(user_cfg);
	if (rename(tmp, user_cfg) != 0) {
		remove(tmp);
		return 0;
	}
	return 1;
}

// ---------------------------------------------------------------------
// The catalog

typedef struct { char *en, *tr; } lc_entry;
static lc_entry *Cat;
static int N_cat, Max_cat;
static char *Cat_text;

// The escapes of docs/formats/lang.md in place: \n, \t, \\, and \xNN (a
// Latin-1 byte, as UTF-8).
static void unescape(char *s)
{
	char *o = s;
	while (*s) {
		if (s[0] == '\\' && s[1]) {
			if (s[1] == 'n') { *o++ = '\n'; s += 2; continue; }
			if (s[1] == 't') { *o++ = '\t'; s += 2; continue; }
			if (s[1] == '\\') { *o++ = '\\'; s += 2; continue; }
			if (s[1] == 'x' && s[2] && s[3]) {
				char h[3] = { s[2], s[3], 0 };
				unsigned c = (unsigned) strtoul(h, NULL, 16);
				if (c < 0x80)
					*o++ = (char) c;
				else if (o + 2 <= s + 4) {
					*o++ = (char) (0xC0 | (c >> 6));
					*o++ = (char) (0x80 | (c & 63));
				}
				s += 4;
				continue;
			}
		}
		*o++ = *s++;
	}
	*o = 0;
}

static void cat_add(char *en, char *tr)
{
	if (!en || !tr || !*tr)
		return;
	if (N_cat == Max_cat) {
		lc_entry *m = realloc(Cat, (Max_cat = Max_cat ? Max_cat * 2 : 1024) * sizeof(*Cat));
		if (!m)
			return;
		Cat = m;
	}
	unescape(en);
	unescape(tr);
	Cat[N_cat].en = en;
	Cat[N_cat].tr = tr;
	N_cat++;
}

void lc_catalog_load(const char *text)
{
	char *line, *next, *en = NULL, *tr = NULL;

	free(Cat_text);
	free(Cat);
	Cat = NULL;
	N_cat = Max_cat = 0;
	if (!text || !(Cat_text = strdup(text)))
		return;
	for (line = Cat_text; line && *line; line = next) {
		next = strchr(line, '\n');
		if (next)
			*next++ = 0;
		line[strcspn(line, "\r")] = 0;
		if (line[0] == '#')
			continue;
		if (!line[0] || !strncmp(line, "id:", 3)) {
			cat_add(en, tr);
			en = tr = NULL;
			continue;
		}
		if (!strncmp(line, "en:", 3))
			en = line + 3 + (line[3] == ' ');
		else if (!strncmp(line, "tr:", 3))
			tr = line + 3 + (line[3] == ' ');
	}
	cat_add(en, tr);
}

int lc_has_tr(const char *en)
{
	int i;
	for (i = 0; en && i < N_cat; i++)
		if (!strcmp(Cat[i].en, en))
			return 1;
	return 0;
}

const char *lc_tr(int lang, const char *en)
{
	int i;

	if (lang != LC_LANG_ES || !en || !*en)
		return en;
	for (i = 0; i < N_cat; i++)
		if (!strcmp(Cat[i].en, en))
			return Cat[i].tr;
	return en;
}

// ---------------------------------------------------------------------
// content.ini

int lc_ini_get(const char *path, const char *section, const char *key, char *out, int size)
{
	FILE *f = fopen(path, "r");
	char line[1200], cur[64] = "";
	int found = 0;

	if (!f)
		return 0;
	while (!found && fgets(line, sizeof(line), f)) {
		char *s = line, *e, *eq;
		line[strcspn(line, "\r\n")] = 0;
		while (*s == ' ' || *s == '\t')
			s++;
		if (*s == ';' || *s == '#' || !*s)
			continue;
		if (*s == '[') {
			e = strchr(s, ']');
			if (e) {
				*e = 0;
				snprintf(cur, sizeof(cur), "%s", s + 1);
			}
			continue;
		}
		if (strcmp(cur, section) || !(eq = strchr(s, '=')))
			continue;
		*eq = 0;
		e = eq;
		while (e > s && (e[-1] == ' ' || e[-1] == '\t'))
			*--e = 0;
		if (!strcmp(s, key)) {
			char *v = eq + 1;
			while (*v == ' ' || *v == '\t')
				v++;
			snprintf(out, size, "%s", v);
			found = 1;
		}
	}
	fclose(f);
	return found;
}
