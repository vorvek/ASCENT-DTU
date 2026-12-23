/*
 * ASCENT: the test of the launcher without its window (launcher_core.c):
 * the settings of ascent.cfg from the one table of the settings, the text
 * catalog of the program, and content.ini.
 *
 *   test_launcher DIR      DIR: a folder for the files of the test
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "launcher_core.h"
#define LN(s)	(s)
#include "dtuopts_table.h"


static int Fails, Checks;

#define CHECK(c) do { Checks++; if (!(c)) { Fails++; printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); } } while (0)

static void write_text(const char *path, const char *text)
{
	FILE *f = fopen(path, "wb");
	if (f) {
		fputs(text, f);
		fclose(f);
	}
}

static char *read_text(const char *path)
{
	static char buf[16384];
	FILE *f = fopen(path, "r");		// text: the game and the launcher write CRLF on Windows
	size_t n = 0;
	buf[0] = 0;
	if (f) {
		n = fread(buf, 1, sizeof(buf) - 1, f);
		fclose(f);
	}
	buf[n] = 0;
	return buf;
}

static void test_table(void)
{
	int i, j, impr = 0, gfx = 0, head = 0;

	CHECK(Lc_n_opts > 30 && Lc_n_opts < LC_MAX_OPTS);
	for (i = 0; i < Lc_n_opts; i++) {
		const lc_opt *o = &Lc_opts[i];
		if (!o->key) {
			head++;
			CHECK(o->menu == DTU_MENU_IMPR && o->text[0]);
			continue;
		}
		CHECK(o->def >= o->min && o->def <= o->max);
		for (j = i + 1; j < Lc_n_opts; j++)
			CHECK(!Lc_opts[j].key || strcmp(o->key, Lc_opts[j].key));		// each key once
		if (o->menu == DTU_MENU_IMPR) {
			impr++;
			CHECK(o->min == 0 && o->max == 1 && o->labels == DTU_LBL_CHECK && o->text[0]);
		} else if (o->menu == DTU_MENU_GFX) {
			gfx++;
			CHECK(lc_n_labels(o->labels) == o->max - o->min + 1 && o->text[0]);
		}
	}
	CHECK(head == 1 && impr == 20 && gfx == 13);
	CHECK(lc_opt_index("ImprovedPhysics") == 0);
	CHECK(lc_opt_index("Nothing") == -1);
	CHECK(!strcmp(lc_label(DTU_LBL_SCALE, 0), "x1/2") && !strcmp(lc_label(DTU_LBL_SHADER, 2), "VGA"));
}

static void test_settings(const char *dir)
{
	char user[INST_PATH], inst[INST_PATH], *text;
	lc_settings s;
	int phys = lc_opt_index("ImprovedPhysics"), ai = lc_opt_index("ImprovedAI"), scale = lc_opt_index("RenderScale");
	int music = lc_opt_index("SafeMusic"), shader = lc_opt_index("Shader"), i;

	inst_join(user, sizeof(user), dir, "ascent.cfg");
	inst_join(inst, sizeof(inst), dir, "default.cfg");
	remove(user);
	remove(inst);
	// no files: the defaults of the table
	lc_settings_load(&s, inst, user);
	CHECK(s.value[phys] == 1 && s.value[music] == 0 && s.value[scale] == 3 && s.lang == LC_LANG_EN);
	// default.cfg of the installation, then ascent.cfg of the user, which wins
	write_text(inst, "Language=es\r\nSafeMusic=1\r\n");
	lc_settings_load(&s, inst, user);
	CHECK(s.lang == LC_LANG_ES && s.value[music] == 1);
	write_text(user, "ImprovedPhysics=0\nKeyConfig0=1a2b3c\nLanguage=en\nRenderScale=9\nImprovedPathfinding=0\n"
		"SomethingNew=5\nShader=2\n");
	lc_settings_load(&s, inst, user);
	CHECK(s.lang == LC_LANG_EN && s.value[music] == 1 && s.value[phys] == 0);
	CHECK(s.value[scale] == 6);			// clamped to the range
	CHECK(s.value[ai] == 0);			// the old key of "Improved AI"
	CHECK(s.value[shader] == 2);
	// the write keeps the other lines and their order, and adds the rest
	s.value[phys] = 1;
	s.lang = LC_LANG_ES;
	CHECK(lc_settings_save(&s, user));
	text = read_text(user);
	{
		static const char head[] = "ImprovedPhysics=1\nKeyConfig0=1a2b3c\nLanguage=es\nRenderScale=6\nSomethingNew=5\nShader=2\n";
		CHECK(!strncmp(text, head, strlen(head)));
	}
	CHECK(strstr(text, "ImprovedPathfinding") == NULL);
	CHECK(strstr(text, "\nImprovedAI=0\n") != NULL);
	CHECK(strstr(text, "\nSafeMusic=1\n") != NULL);		// the value of default.cfg, now the player's own
	CHECK(strstr(text, "\nKillXpMessage=1\n") != NULL);	// a setting without a menu
	lc_settings_load(&s, NULL, user);
	CHECK(s.lang == LC_LANG_ES && s.value[phys] == 1 && s.value[ai] == 0 && s.value[music] == 1);
	// a new file has each setting and the language
	remove(user);
	lc_settings_load(&s, NULL, user);
	CHECK(lc_settings_save(&s, user));
	text = read_text(user);
	CHECK(!strncmp(text, "ImprovedPhysics=1\n", 18) && strstr(text, "\nLanguage=en\n"));
	remove(user);
	// each language: its code, its name and its line of the file
	for (i = 0; i < LC_LANG_COUNT; i++) {
		CHECK(lc_lang_from_code(lc_lang_code(i)) == i);
		CHECK(lc_lang_label(i)[0] != 0);
		s.lang = i;
		CHECK(lc_settings_save(&s, user));
		CHECK(lc_ui_lang(NULL, user) == i);
	}
	CHECK(lc_lang_from_code("xx") == -1 && !strcmp(lc_lang_code(LC_LANG_COUNT), "en"));
	remove(user);
	// the language of the launcher and of the content window: the language
	// of the setup program until a Language= line exists
	write_text(inst, "SetupLanguage=es\n");
	CHECK(lc_ui_lang(inst, user) == LC_LANG_ES);
	lc_settings_load(&s, inst, user);
	CHECK(s.lang == LC_LANG_ES);
	write_text(inst, "SetupLanguage=en\nLanguage=es\n");
	CHECK(lc_ui_lang(inst, user) == LC_LANG_ES);
	write_text(user, "Language=en\n");
	CHECK(lc_ui_lang(inst, user) == LC_LANG_EN);
	CHECK(lc_ui_lang(NULL, NULL) == LC_LANG_EN);
	remove(user);
	remove(inst);
}

static void test_catalog(const char *dir)
{
	char ini[INST_PATH], v[200];
	int l;

	lc_catalogs_load();
	CHECK(!strcmp(lc_tr(LC_LANG_EN, "Improved physics"), "Improved physics"));
	CHECK(!strcmp(lc_tr(LC_LANG_ES, "Improved physics"), "F\xC3\xADsica mejorada"));	// UTF-8
	CHECK(!strcmp(lc_tr(LC_LANG_ES, "No such text in the catalog"), "No such text in the catalog"));
	// the texts of the launcher have a translation
	CHECK(strcmp(lc_tr(LC_LANG_ES, "Check for updates at start (once a day)"), "Check for updates at start (once a day)"));
	CHECK(strcmp(lc_tr(LC_LANG_ES, "A new release of ASCENT-DTU is available: %s (installed: %s)."),
		"A new release of ASCENT-DTU is available: %s (installed: %s)."));
	for (l = LC_LANG_EN + 1; l < LC_LANG_COUNT; l++) {
		CHECK(strcmp(lc_tr(l, "Improved physics"), "Improved physics"));
		CHECK(lc_has_tr(l, "Improved physics") && !lc_has_tr(l, "No such text in the catalog"));
	}
	CHECK(strcmp(lc_tr(LC_LANG_DE, "Improved physics"), lc_tr(LC_LANG_FR, "Improved physics")));
	CHECK(!strcmp(lc_tr(LC_LANG_COUNT, "Improved physics"), "Improved physics"));
	// escapes
	lc_catalog_load(LC_LANG_ES, "id: a\nen: One\\nTwo\ntr: Uno\\nDos\\x20\n\nid: b\nen: x\ntr: \\xF1\n");
	CHECK(!strcmp(lc_tr(LC_LANG_ES, "One\nTwo"), "Uno\nDos "));
	CHECK(!strcmp(lc_tr(LC_LANG_ES, "x"), "\xC3\xB1"));

	inst_join(ini, sizeof(ini), dir, "content.ini");
	write_text(ini, "; comment\r\n[content]\r\nbase_url=https://a/\r\n\r\n[update]\r\nreleases_url = https://b/r?per_page=20\r\n");
	CHECK(lc_ini_get(ini, "update", "releases_url", v, sizeof(v)) && !strcmp(v, "https://b/r?per_page=20"));
	CHECK(lc_ini_get(ini, "content", "base_url", v, sizeof(v)) && !strcmp(v, "https://a/"));
	CHECK(!lc_ini_get(ini, "update", "base_url", v, sizeof(v)));
	remove(ini);
}

// Every text of the launcher, of the content window and of the update
// messages (the strings in LN("...") of these files) has a translation in
// each catalog of the program. A text without a letter needs none.
static const char *const Ui_files[] = {
	"installer/src/ascent_launcher.c",
	"installer/src/ascent_content.c",
	"installer/src/update.c",
	"engine/main/dtuopts_table.h",
};

// Reads the C string literals at p (one or more, joined) into out. Returns
// the end, or NULL.
static const char *c_literal(const char *p, char *out, int size)
{
	int n = 0;

	for (;;) {
		while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')
			p++;
		if (*p != '"')
			break;
		for (p++; *p && *p != '"'; p++) {
			char c = *p;
			if (c == '\\') {
				p++;
				c = *p == 'n' ? '\n' : *p == 't' ? '\t' : *p;
			}
			if (n < size - 1)
				out[n++] = c;
		}
		if (!*p)
			return NULL;
		p++;
	}
	out[n] = 0;
	return n ? p : NULL;
}

static void test_window_texts(void)
{
	int f, l, texts = 0;

	lc_catalogs_load();
	for (f = 0; f < (int) (sizeof(Ui_files) / sizeof(Ui_files[0])); f++) {
		char path[INST_PATH], text[1200];
		const char *p;
		FILE *fp;
		char *src;
		long len;

		inst_join(path, sizeof(path), ASCENT_SOURCE_DIR, Ui_files[f]);
		fp = fopen(path, "rb");
		CHECK(fp != NULL);
		if (!fp)
			continue;
		fseek(fp, 0, SEEK_END);
		len = ftell(fp);
		fseek(fp, 0, SEEK_SET);
		src = malloc(len + 1);
		len = (long) fread(src, 1, len, fp);
		src[len] = 0;
		fclose(fp);
		for (p = strstr(src, "LN("); p; p = strstr(p + 3, "LN(")) {
			const char *e = c_literal(p + 3, text, sizeof(text)), *q;
			int letter = 0;
			if (!e)
				continue;
			for (q = text; *q; q++)
				if ((*q >= 'A' && *q <= 'Z') || (*q >= 'a' && *q <= 'z'))
					letter = 1;
			if (!letter)
				continue;
			texts++;
			for (l = LC_LANG_EN + 1; l < LC_LANG_COUNT; l++) {
				if (!lc_has_tr(l, text)) {
					Fails++;
					printf("FAIL: no %s text for \"%s\" (%s)\n", lc_lang_code(l), text, Ui_files[f]);
				}
				Checks++;
			}
		}
		free(src);
	}
	CHECK(texts > 150);
}

int main(int argc, char **argv)
{
	const char *dir = argc > 1 ? argv[1] : ".";

	inst_mkdirs(dir);
	test_table();
	test_settings(dir);
	test_catalog(dir);
	test_window_texts();
	printf("test_launcher: %d checks, %d failed\n", Checks, Fails);
	return Fails ? 1 : 0;
}
