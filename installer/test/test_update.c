/*
 * ASCENT: the test of the program update (update.c): the version order, the
 * JSON of the GitHub releases API, the choice of the release, and the flow
 * (download, check, run) with local files in place of the network. No
 * test here uses the network.
 *
 *   test_update DIR      DIR: an empty folder for the files of the test
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "update.h"
#include "inst.h"

static int Fails, Checks;

#define CHECK(c) do { Checks++; if (!(c)) { Fails++; printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); } } while (0)

// ---------------------------------------------------------------------

static void test_versions(void)
{
	// the order of the releases, oldest first
	static const char *order[] = {
		"0.9", "1.0-alpha1", "1.0-beta", "1.0-beta2", "1.0-rc1", "1.0-rc2", "1.0-rc10", "1.0", "1.0.1",
		"1.1-rc1", "1.1", "1.10", "2.0",
	};
	int i, j, n = (int) (sizeof(order) / sizeof(order[0]));
	upd_version v;

	for (i = 0; i < n; i++)
		for (j = 0; j < n; j++) {
			int c = upd_version_cmp(order[i], order[j]);
			CHECK(i < j ? c < 0 : i > j ? c > 0 : c == 0);
		}
	CHECK(upd_version_cmp("1.0", "1.0.0") == 0);
	CHECK(upd_version_cmp("v1.0-rc1", "1.0-rc1") == 0);
	CHECK(upd_version_cmp("1.0.rc2", "1.0-rc2") == 0);
	CHECK(upd_version_is_pre("1.0-rc1"));
	CHECK(!upd_version_is_pre("1.0"));
	CHECK(upd_version_parse("1.0-rc1", &v) && v.num[0] == 1 && v.num[1] == 0 && v.pre == 2 && v.pre_num == 1);
	// not versions: older than each version
	CHECK(!upd_version_parse("", &v));
	CHECK(!upd_version_parse("latest", &v));
	CHECK(!upd_version_parse("1.0-final", &v));
	CHECK(!upd_version_parse("1..0", &v));
	CHECK(!upd_version_parse("1.0-rc1x", &v));
	CHECK(!upd_version_parse("1.2.3.4.5", &v));
	CHECK(upd_version_cmp("dev", "0.1") < 0);
	CHECK(upd_version_cmp("0.1", "dev") > 0);
}

// ---------------------------------------------------------------------
// A list in the form of the API (GET /repos/OWNER/REPO/releases, checked
// against api.github.com on 2026-12-02): the fields that the code reads and
// a part of the others, with nested objects, escapes and a null digest.

static const char Releases_json[] =
"[\n"
" {\n"
"  \"url\": \"https://api.github.com/repos/o/r/releases/3\",\n"
"  \"html_url\": \"https://github.com/o/r/releases/tag/v1.0\",\n"
"  \"id\": 3,\n"
"  \"author\": { \"login\": \"o\", \"id\": 1, \"site_admin\": false, \"url\": \"https://api.github.com/users/o\" },\n"
"  \"tag_name\": \"v1.0\",\n"
"  \"name\": \"ASCENT-DTU 1.0\",\n"
"  \"draft\": false,\n"
"  \"immutable\": true,\n"
"  \"prerelease\": false,\n"
"  \"published_at\": \"2026-12-20T10:00:00Z\",\n"
"  \"assets\": [\n"
"   {\n"
"    \"url\": \"https://api.github.com/repos/o/r/releases/assets/30\", \"id\": 30,\n"
"    \"name\": \"ascent-dtu-setup-1.0.exe\", \"label\": null,\n"
"    \"uploader\": { \"login\": \"o\", \"id\": 1, \"type\": \"User\" },\n"
"    \"content_type\": \"application/x-msdownload\", \"state\": \"uploaded\",\n"
"    \"size\": 5000000,\n"
"    \"digest\": \"sha256:AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA\",\n"
"    \"download_count\": 0,\n"
"    \"browser_download_url\": \"https://github.com/o/r/releases/download/v1.0/ascent-dtu-setup-1.0.exe\"\n"
"   },\n"
"   {\n"
"    \"name\": \"ascent-dtu-1.0-linux-x86_64.tar.gz\", \"size\": 4000000,\n"
"    \"digest\": \"sha256:bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb\",\n"
"    \"browser_download_url\": \"https://github.com/o/r/releases/download/v1.0/ascent-dtu-1.0-linux-x86_64.tar.gz\"\n"
"   }\n"
"  ],\n"
"  \"tarball_url\": \"https://api.github.com/repos/o/r/tarball/v1.0\",\n"
"  \"body\": \"Notes: \\\"quoted\\\", a line\\r\\nbreak, caf\\u00e9, \\ud83d\\ude00 and [a, b] {c}\",\n"
"  \"reactions\": { \"+1\": 2, \"total_count\": 2 }\n"
" },\n"
" {\n"
"  \"html_url\": \"https://github.com/o/r/releases/tag/v1.1-rc1\",\n"
"  \"tag_name\": \"v1.1-rc1\", \"draft\": false, \"prerelease\": true,\n"
"  \"assets\": [ { \"name\": \"ascent-dtu-setup-1.1-rc1.exe\", \"size\": 1, \"digest\": \"sha256:cccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccc\",\n"
"    \"browser_download_url\": \"https://github.com/o/r/releases/download/v1.1-rc1/ascent-dtu-setup-1.1-rc1.exe\" } ]\n"
" },\n"
" {\n"
"  \"tag_name\": \"v2.0\", \"draft\": true, \"prerelease\": false,\n"
"  \"assets\": [ { \"name\": \"ascent-dtu-setup-2.0.exe\", \"size\": 1, \"digest\": null,\n"
"    \"browser_download_url\": \"https://github.com/o/r/releases/download/v2.0/ascent-dtu-setup-2.0.exe\" } ]\n"
" },\n"
" {\n"
"  \"tag_name\": \"1.0-rc1\", \"draft\": false, \"prerelease\": true,\n"
"  \"html_url\": \"https://github.com/o/r/releases/tag/1.0-rc1\",\n"
"  \"assets\": [ { \"name\": \"ascent-dtu-setup-1.0-rc1.exe\", \"size\": 2, \"digest\": null,\n"
"    \"browser_download_url\": \"https://github.com/o/r/releases/download/1.0-rc1/ascent-dtu-setup-1.0-rc1.exe\" } ]\n"
" },\n"
" {\n"
"  \"tag_name\": \"nightly\", \"draft\": false, \"prerelease\": false, \"assets\": []\n"
" }\n"
"]\n";

static void test_parse(void)
{
	static upd_release r[UPD_MAX_RELEASES];
	int n = upd_parse_releases(Releases_json, r, UPD_MAX_RELEASES);
	const upd_release *p;
	const upd_asset *a;

	CHECK(n == 5);
	if (n != 5)
		return;
	CHECK(!strcmp(r[0].tag, "v1.0") && !strcmp(r[0].version, "1.0"));
	CHECK(!strcmp(r[0].page, "https://github.com/o/r/releases/tag/v1.0"));
	CHECK(!strcmp(r[0].published, "2026-12-20T10:00:00Z"));
	CHECK(!r[0].draft && !r[0].prerelease && r[0].n_assets == 2);
	CHECK(!strcmp(r[0].assets[0].name, "ascent-dtu-setup-1.0.exe") && r[0].assets[0].size == 5000000);
	CHECK(!strcmp(r[0].assets[0].sha256, "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"));	// lower case
	CHECK(!strcmp(r[0].assets[0].url, "https://github.com/o/r/releases/download/v1.0/ascent-dtu-setup-1.0.exe"));
	CHECK(r[1].prerelease && r[2].draft);
	CHECK(r[2].assets[0].sha256[0] == 0);		// "digest": null
	CHECK(!strcmp(r[3].version, "1.0-rc1"));	// a tag without "v"

	a = upd_asset_for(&r[0], UPD_WINDOWS);
	CHECK(a && !strcmp(a->name, "ascent-dtu-setup-1.0.exe"));
	a = upd_asset_for(&r[0], UPD_LINUX);
	CHECK(a && !strcmp(a->name, "ascent-dtu-1.0-linux-x86_64.tar.gz"));
	CHECK(upd_asset_for(&r[1], UPD_LINUX) == NULL);

	// the choice
	p = upd_pick(r, n, "1.0-rc1", UPD_WINDOWS, 0, NULL);
	CHECK(p && !strcmp(p->version, "1.0"));			// rc1 -> 1.0
	p = upd_pick(r, n, "1.0-rc1", UPD_WINDOWS, 1, NULL);
	CHECK(p && !strcmp(p->version, "1.1-rc1"));		// with pre-releases; never the draft 2.0
	p = upd_pick(r, n, "1.0", UPD_WINDOWS, 0, NULL);
	CHECK(p == NULL);								// nothing newer: no downgrade
	p = upd_pick(r, n, "1.1", UPD_WINDOWS, 1, NULL);
	CHECK(p == NULL);
	p = upd_pick(r, n, "1.0", UPD_WINDOWS, 0, "1.0-rc1");
	CHECK(p && !strcmp(p->version, "1.0-rc1"));		// a downgrade that the user asked for
	p = upd_pick(r, n, "1.0", UPD_WINDOWS, 0, "2.0");
	CHECK(p == NULL);								// a draft, also when asked for
	p = upd_pick(r, n, "1.0-rc1", UPD_LINUX, 1, NULL);
	CHECK(p && !strcmp(p->version, "1.0"));			// the Linux file is only in 1.0
	p = upd_pick(r, n, "dev", UPD_WINDOWS, 0, NULL);
	CHECK(p && !strcmp(p->version, "1.0"));

	// not the JSON of the list
	CHECK(upd_parse_releases("{\"message\":\"Not Found\",\"status\":\"404\"}", r, UPD_MAX_RELEASES) == -1);
	CHECK(upd_parse_releases("[{\"tag_name\": \"v1\"", r, UPD_MAX_RELEASES) == -1);
	CHECK(upd_parse_releases("[{\"tag_name\": \"v1\", }]", r, UPD_MAX_RELEASES) == -1);
	CHECK(upd_parse_releases("", r, UPD_MAX_RELEASES) == -1);
	CHECK(upd_parse_releases(" [ ] ", r, UPD_MAX_RELEASES) == 0);	// a repository without a release (verified)
}

// "Update all": only installed, listed packs with another version on the server
static void test_update_all(void)
{
	//                               0      1      2     3     4      5      6
	static const char *inst[] =  { "2",   "",    "3",  "1",  "5",   "1",   NULL };
	static const char *avail[] = { "3",   "4",   "3",  "",   "6",   "2",   "1" };
	static const int sha[] =     { 1,     1,     1,    0,    1,     1,     1 };
	static const int listed[] =  { 1,     1,     1,    1,    0,     1,     1 };
	int out[7], n;

	n = upd_update_all_packs(7, inst, avail, sha, listed, out);
	// 0 (2 -> 3) and 5 (1 -> 2); not 1 (not installed), 2 (the same), 3 (not
	// on the server), 4 (the patch of the setup program), 6 (not installed)
	CHECK(n == 2 && out[0] == 0 && out[1] == 5);
	n = upd_update_all_packs(3, inst + 1, avail + 1, sha + 1, listed + 1, out);
	CHECK(n == 0);		// nothing to update: the button is dark
}

static void test_urls_and_state(const char *dir)
{
	upd_state s, t;
	char path[INST_PATH];

	CHECK(upd_url_ok("https://api.github.com/repos/o/r/releases"));
	CHECK(!upd_url_ok("http://api.github.com/repos/o/r/releases"));
	CHECK(!upd_url_ok("http://127.0.0.1.example.com/x"));
	CHECK(upd_url_ok("http://127.0.0.1:8000/x"));
	CHECK(!upd_url_ok("file:///c:/x"));
	CHECK(!upd_url_ok("https://"));

	inst_join(path, sizeof(path), dir, "launcher.cfg");
	remove(path);
	upd_state_read(path, &s);
	CHECK(s.check == 1 && s.last == 0 && s.latest[0] == 0);		// the defaults
	CHECK(upd_check_due(&s, 1800000000));
	s.last = 1800000000;
	CHECK(!upd_check_due(&s, 1800000000 + 3600));				// once a day
	CHECK(upd_check_due(&s, 1800000000 + 86400));
	CHECK(upd_check_due(&s, 1800000000 - 10));					// the clock went back
	s.check = 0;
	CHECK(!upd_check_due(&s, 1800000000 + 86400 * 10));		// turned off
	snprintf(s.latest, sizeof(s.latest), "1.0");
	snprintf(s.page, sizeof(s.page), "https://github.com/o/r/releases/tag/v1.0");
	CHECK(upd_state_write(path, &s));
	upd_state_read(path, &t);
	CHECK(t.check == 0 && t.last == 1800000000 && !strcmp(t.latest, "1.0") && !strcmp(t.page, s.page));
}

// ---------------------------------------------------------------------
// The flow: a "server" of local files. A URL https://test.invalid/NAME is
// the file DIR/server/NAME.

typedef struct {
	char server[INST_PATH];
	int runs;
	char ran[INST_PATH];
	int fetches;
	const char *corrupt;	// the download of this name gets a changed byte
} fake;

static int url_file(fake *f, const char *url, char *out, int size)
{
	const char *pre = "https://test.invalid/";
	if (strncmp(url, pre, strlen(pre)))
		return 0;
	inst_join(out, size, f->server, url + strlen(pre));
	return 1;
}

static int fake_mem(void *ctx, const char *url, char **out, size_t *len)
{
	fake *f = ctx;
	char path[INST_PATH];
	FILE *fp;
	long n;

	f->fetches++;
	*out = NULL;
	if (!url_file(f, url, path, sizeof(path)) || !(fp = fopen(path, "rb")))
		return 0;
	fseek(fp, 0, SEEK_END);
	n = ftell(fp);
	fseek(fp, 0, SEEK_SET);
	*out = malloc(n + 1);
	*len = fread(*out, 1, n, fp);
	(*out)[*len] = 0;
	fclose(fp);
	return 1;
}

static int fake_file(void *ctx, const char *url, const char *to)
{
	fake *f = ctx;
	char path[INST_PATH];

	f->fetches++;
	if (!url_file(f, url, path, sizeof(path)) || !inst_copy_file(path, to))
		return 0;
	if (f->corrupt && strstr(url, f->corrupt)) {
		FILE *fp = fopen(to, "r+b");
		if (fp) {
			fseek(fp, 10, SEEK_SET);
			fputc('X', fp);
			fclose(fp);
		}
	}
	return 1;
}

static int fake_run(void *ctx, const char *path, const char *args)
{
	fake *f = ctx;
	(void) args;
	f->runs++;
	snprintf(f->ran, sizeof(f->ran), "%s", path);
	return 1;
}

static void write_text(const char *path, const char *text)
{
	FILE *f = fopen(path, "wb");
	if (f) {
		fputs(text, f);
		fclose(f);
	}
}

static void test_flow(const char *dir)
{
	static char json[4096];
	fake f;
	upd_io io;
	upd_result res;
	char setup[INST_PATH], dl[INST_PATH], hex[65], err[600];
	int64_t size;
	int rc, i;
	FILE *fp;

	memset(&f, 0, sizeof(f));
	inst_join(f.server, sizeof(f.server), dir, "server");
	inst_remove_tree(f.server);
	inst_mkdirs(f.server);
	// the "setup program" of the release: 70000 bytes
	inst_join(setup, sizeof(setup), f.server, "ascent-dtu-setup-1.0.exe");
	fp = fopen(setup, "wb");
	for (i = 0; i < 70000; i++)
		fputc((i * 7) & 255, fp);
	fclose(fp);
	CHECK(inst_sha256_file(setup, hex));
	size = inst_file_size(setup);
	snprintf(json, sizeof(json),
		"[{\"tag_name\":\"v1.0\",\"draft\":false,\"prerelease\":false,\"html_url\":\"https://test.invalid/page\","
		"\"assets\":[{\"name\":\"ascent-dtu-setup-1.0.exe\",\"size\":%lld,\"digest\":\"sha256:%s\","
		"\"browser_download_url\":\"https://test.invalid/ascent-dtu-setup-1.0.exe\"}]},"
		"{\"tag_name\":\"v1.0.1\",\"draft\":false,\"prerelease\":false,"
		"\"assets\":[{\"name\":\"ascent-dtu-setup-1.0.1.exe\",\"size\":%lld,\"digest\":null,"
		"\"browser_download_url\":\"https://test.invalid/ascent-dtu-setup-1.0.exe\"}]},"
		"{\"tag_name\":\"v1.0.2\",\"draft\":false,\"prerelease\":false,"
		"\"assets\":[{\"name\":\"ascent-dtu-setup-1.0.2.exe\",\"size\":%lld,\"digest\":\"sha256:%s\","
		"\"browser_download_url\":\"http://test.invalid/ascent-dtu-setup-1.0.exe\"}]}]",
		(long long) size, hex, (long long) size, (long long) size, hex);
	{
		char p[INST_PATH];
		inst_join(p, sizeof(p), f.server, "releases.json");
		write_text(p, json);
	}
	io.ctx = &f;
	io.fetch_mem = fake_mem;
	io.fetch_file = fake_file;
	io.run = fake_run;
	inst_join(dl, sizeof(dl), dir, "ascent-dtu-setup-1.0.exe");

	// not https: no request
	rc = upd_check(&io, "http://example.com/releases.json", "1.0-rc1", UPD_WINDOWS, 0, NULL, &res);
	CHECK(rc == 2 && f.fetches == 0);
	// no server: an error, nothing found
	rc = upd_check(&io, "https://test.invalid/none.json", "1.0-rc1", UPD_WINDOWS, 0, NULL, &res);
	CHECK(rc == 2 && !res.found && res.error[0]);

	// 1.0-rc1 installed, want 1.0 exactly (1.0.1 has no digest, 1.0.2 has
	// an http address)
	rc = upd_check(&io, "https://test.invalid/releases.json", "1.0-rc1", UPD_WINDOWS, 0, "1.0", &res);
	CHECK(rc == 0 && res.found && !strcmp(res.release.version, "1.0"));
	rc = upd_install(&io, &res, dl, "/SILENT", err, sizeof(err));
	CHECK(rc == 0 && f.runs == 1 && !strcmp(f.ran, dl));
	CHECK(inst_file_size(dl) == size);

	// a damaged download: deleted, never run
	remove(dl);
	f.runs = 0;
	f.corrupt = "ascent-dtu-setup-1.0.exe";
	rc = upd_install(&io, &res, dl, "/SILENT", err, sizeof(err));
	CHECK(rc == 4 && f.runs == 0 && !inst_is_file(dl));
	{
		char part[INST_PATH + 8];
		snprintf(part, sizeof(part), "%s.part", dl);
		CHECK(!inst_is_file(part));
	}
	f.corrupt = NULL;

	// a size that differs from the release
	res.asset.size++;
	rc = upd_install(&io, &res, dl, "/SILENT", err, sizeof(err));
	CHECK(rc == 4 && f.runs == 0 && !inst_is_file(dl));
	res.asset.size--;

	// the newest is 1.0.2: its address is http, so it is not installed
	rc = upd_check(&io, "https://test.invalid/releases.json", "1.0-rc1", UPD_WINDOWS, 0, NULL, &res);
	CHECK(rc == 0 && res.found && !strcmp(res.release.version, "1.0.2"));
	rc = upd_install(&io, &res, dl, "/SILENT", err, sizeof(err));
	CHECK(rc == 3 && f.runs == 0);

	// 1.0.1 has no SHA-256: not installed
	rc = upd_check(&io, "https://test.invalid/releases.json", "1.0-rc1", UPD_WINDOWS, 0, "1.0.1", &res);
	CHECK(rc == 0 && res.found);
	rc = upd_install(&io, &res, dl, "/SILENT", err, sizeof(err));
	CHECK(rc == 3 && f.runs == 0 && !inst_is_file(dl));

	// the newest installed: nothing to do, no downgrade
	rc = upd_check(&io, "https://test.invalid/releases.json", "1.0.2", UPD_WINDOWS, 0, NULL, &res);
	CHECK(rc == 0 && !res.found);
	inst_remove_tree(f.server);
}

int main(int argc, char **argv)
{
	const char *dir = argc > 1 ? argv[1] : ".";

	inst_mkdirs(dir);
	test_versions();
	test_parse();
	test_update_all();
	test_urls_and_state(dir);
	test_flow(dir);
	printf("test_update: %d checks, %d failed\n", Checks, Fails);
	return Fails ? 1 : 0;
}
