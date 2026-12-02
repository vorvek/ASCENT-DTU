/*
 * ASCENT: the program update (new, not in the DOS game). See update.h.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "update.h"
#include "inst.h"

// The messages: English, or the language of the program (Upd_tr). LN marks
// them for tools/lang_extract.py.
#define LN(s)	(s)
const char *(*Upd_tr)(const char *en);
static const char *TR(const char *en)
{
	return Upd_tr ? Upd_tr(en) : en;
}

// ---------------------------------------------------------------------
// Versions

int upd_version_parse(const char *s, upd_version *v)
{
	int n = 0;

	memset(v, 0, sizeof(*v));
	v->pre = 3;
	if (!s)
		return 0;
	if (*s == 'v' || *s == 'V')
		s++;
	if (!isdigit((unsigned char) *s))
		return 0;
	for (;;) {
		long x = 0;
		if (!isdigit((unsigned char) *s))
			return 0;
		while (isdigit((unsigned char) *s)) {
			x = x * 10 + (*s++ - '0');
			if (x > 1000000)
				return 0;
		}
		if (n == 4)
			return 0;
		v->num[n++] = (int) x;
		if (*s == '.' && isdigit((unsigned char) s[1])) {
			s++;
			continue;
		}
		break;
	}
	if (!*s)
		return 1;
	if (*s != '-' && *s != '.')
		return 0;
	s++;
	if (!strncmp(s, "alpha", 5)) { v->pre = 0; s += 5; }
	else if (!strncmp(s, "beta", 4)) { v->pre = 1; s += 4; }
	else if (!strncmp(s, "rc", 2)) { v->pre = 2; s += 2; }
	else
		return 0;
	if (*s == '.')
		s++;
	while (isdigit((unsigned char) *s)) {
		v->pre_num = v->pre_num * 10 + (*s++ - '0');
		if (v->pre_num > 1000000)
			return 0;
	}
	return *s == 0;
}

int upd_version_cmp(const char *a, const char *b)
{
	upd_version x, y;
	int ok_a = upd_version_parse(a, &x), ok_b = upd_version_parse(b, &y), i;

	if (!ok_a || !ok_b)
		return ok_a - ok_b;
	for (i = 0; i < 4; i++)
		if (x.num[i] != y.num[i])
			return x.num[i] < y.num[i] ? -1 : 1;
	if (x.pre != y.pre)
		return x.pre < y.pre ? -1 : 1;
	if (x.pre_num != y.pre_num)
		return x.pre_num < y.pre_num ? -1 : 1;
	return 0;
}

int upd_version_is_pre(const char *s)
{
	upd_version v;
	return upd_version_parse(s, &v) && v.pre < 3;
}

// ---------------------------------------------------------------------
// A small JSON reader: only what the releases need. The other values are
// skipped.

typedef struct {
	const char *p;
	int err;
} js;

static void js_ws(js *j)
{
	while (*j->p == ' ' || *j->p == '\t' || *j->p == '\n' || *j->p == '\r')
		j->p++;
}

static int js_hex4(const char *p)
{
	int i, v = 0;
	for (i = 0; i < 4; i++) {
		int c = p[i];
		v <<= 4;
		if (c >= '0' && c <= '9') v |= c - '0';
		else if (c >= 'a' && c <= 'f') v |= c - 'a' + 10;
		else if (c >= 'A' && c <= 'F') v |= c - 'A' + 10;
		else return -1;
	}
	return v;
}

// A string into out (UTF-8, cut at size - 1 bytes). out may be NULL.
static int js_string(js *j, char *out, int size)
{
	int n = 0;

	js_ws(j);
	if (*j->p != '"')
		return j->err = 1, 0;
	j->p++;
	for (;;) {
		unsigned c = (unsigned char) *j->p;
		char tmp[4];
		int k = 0, t;
		if (c == 0)
			return j->err = 1, 0;
		j->p++;
		if (c == '"')
			break;
		if (c == '\\') {
			c = (unsigned char) *j->p++;
			switch (c) {
			case 'n': tmp[k++] = '\n'; break;
			case 't': tmp[k++] = '\t'; break;
			case 'r': tmp[k++] = '\r'; break;
			case 'b': tmp[k++] = '\b'; break;
			case 'f': tmp[k++] = '\f'; break;
			case '"': case '\\': case '/': tmp[k++] = (char) c; break;
			case 'u': {
				int u = js_hex4(j->p);
				if (u < 0)
					return j->err = 1, 0;
				j->p += 4;
				// a surrogate pair
				if (u >= 0xD800 && u <= 0xDBFF && j->p[0] == '\\' && j->p[1] == 'u') {
					int lo = js_hex4(j->p + 2);
					if (lo >= 0xDC00 && lo <= 0xDFFF) {
						u = 0x10000 + ((u - 0xD800) << 10) + (lo - 0xDC00);
						j->p += 6;
					}
				}
				if (u < 0x80) tmp[k++] = (char) u;
				else if (u < 0x800) { tmp[k++] = (char) (0xC0 | (u >> 6)); tmp[k++] = (char) (0x80 | (u & 63)); }
				else if (u < 0x10000) { tmp[k++] = (char) (0xE0 | (u >> 12)); tmp[k++] = (char) (0x80 | ((u >> 6) & 63)); tmp[k++] = (char) (0x80 | (u & 63)); }
				else { tmp[k++] = (char) (0xF0 | (u >> 18)); tmp[k++] = (char) (0x80 | ((u >> 12) & 63)); tmp[k++] = (char) (0x80 | ((u >> 6) & 63)); tmp[k++] = (char) (0x80 | (u & 63)); }
				break;
			}
			default:
				return j->err = 1, 0;
			}
		} else
			tmp[k++] = (char) c;
		for (t = 0; t < k; t++)
			if (out && n < size - 1)
				out[n++] = tmp[t];
	}
	if (out && size > 0)
		out[n] = 0;
	return 1;
}

static int js_skip(js *j);

static int js_skip_container(js *j, char open, char close)
{
	j->p++;		// open
	js_ws(j);
	if (*j->p == close) {
		j->p++;
		return 1;
	}
	for (;;) {
		if (open == '{') {
			if (!js_string(j, NULL, 0))
				return 0;
			js_ws(j);
			if (*j->p++ != ':')
				return j->err = 1, 0;
		}
		if (!js_skip(j))
			return 0;
		js_ws(j);
		if (*j->p == ',') {
			j->p++;
			continue;
		}
		if (*j->p == close) {
			j->p++;
			return 1;
		}
		return j->err = 1, 0;
	}
}

// A number, true, false or null: the text of it into out.
static int js_scalar(js *j, char *out, int size)
{
	int n = 0;
	js_ws(j);
	if (!strchr("-0123456789tfn", *j->p) || !*j->p)
		return j->err = 1, 0;
	while (*j->p && (isalnum((unsigned char) *j->p) || *j->p == '-' || *j->p == '+' || *j->p == '.')) {
		if (out && n < size - 1)
			out[n++] = *j->p;
		j->p++;
	}
	if (out && size > 0)
		out[n] = 0;
	return 1;
}

static int js_skip(js *j)
{
	js_ws(j);
	if (*j->p == '{')
		return js_skip_container(j, '{', '}');
	if (*j->p == '[')
		return js_skip_container(j, '[', ']');
	if (*j->p == '"')
		return js_string(j, NULL, 0);
	return js_scalar(j, NULL, 0);
}

// Calls field(key) for each member of an object; field reads the value
// (or skips it).
typedef int (*js_field)(js *j, const char *key, void *arg);

static int js_object(js *j, js_field field, void *arg)
{
	js_ws(j);
	if (*j->p != '{')
		return j->err = 1, 0;
	j->p++;
	js_ws(j);
	if (*j->p == '}') {
		j->p++;
		return 1;
	}
	for (;;) {
		char key[64];
		if (!js_string(j, key, sizeof(key)))
			return 0;
		js_ws(j);
		if (*j->p++ != ':')
			return j->err = 1, 0;
		if (!field(j, key, arg))
			return 0;
		js_ws(j);
		if (*j->p == ',') {
			j->p++;
			continue;
		}
		if (*j->p == '}') {
			j->p++;
			return 1;
		}
		return j->err = 1, 0;
	}
}

// A string value, or null (then "").
static int js_string_or_null(js *j, char *out, int size)
{
	js_ws(j);
	if (*j->p == '"')
		return js_string(j, out, size);
	out[0] = 0;
	return js_scalar(j, NULL, 0);
}

static int asset_field(js *j, const char *key, void *arg)
{
	upd_asset *a = arg;
	char tmp[128];

	if (!strcmp(key, "name"))
		return js_string_or_null(j, a->name, sizeof(a->name));
	if (!strcmp(key, "browser_download_url"))
		return js_string_or_null(j, a->url, sizeof(a->url));
	if (!strcmp(key, "size")) {
		if (!js_scalar(j, tmp, sizeof(tmp)))
			return 0;
		a->size = strtoll(tmp, NULL, 10);
		return 1;
	}
	if (!strcmp(key, "digest")) {
		int i;
		if (!js_string_or_null(j, tmp, sizeof(tmp)))
			return 0;
		a->sha256[0] = 0;
		if (!strncmp(tmp, "sha256:", 7) && strlen(tmp + 7) == 64) {
			for (i = 0; i < 64; i++) {
				char c = (char) tolower((unsigned char) tmp[7 + i]);
				if (!isxdigit((unsigned char) c))
					break;
				a->sha256[i] = c;
			}
			a->sha256[i == 64 ? 64 : 0] = 0;
		}
		return 1;
	}
	return js_skip(j);
}

static int release_field(js *j, const char *key, void *arg)
{
	upd_release *r = arg;
	char tmp[16];

	if (!strcmp(key, "tag_name")) {
		if (!js_string_or_null(j, r->tag, sizeof(r->tag)))
			return 0;
		snprintf(r->version, sizeof(r->version), "%s", r->tag + (r->tag[0] == 'v' || r->tag[0] == 'V'));
		return 1;
	}
	if (!strcmp(key, "html_url"))
		return js_string_or_null(j, r->page, sizeof(r->page));
	if (!strcmp(key, "published_at"))
		return js_string_or_null(j, r->published, sizeof(r->published));
	if (!strcmp(key, "draft") || !strcmp(key, "prerelease")) {
		if (!js_scalar(j, tmp, sizeof(tmp)))
			return 0;
		*(key[0] == 'd' ? &r->draft : &r->prerelease) = !strcmp(tmp, "true");
		return 1;
	}
	if (!strcmp(key, "assets")) {
		js_ws(j);
		if (*j->p != '[')
			return js_skip(j);
		j->p++;
		js_ws(j);
		if (*j->p == ']') {
			j->p++;
			return 1;
		}
		for (;;) {
			upd_asset a;
			memset(&a, 0, sizeof(a));
			if (!js_object(j, asset_field, &a))
				return 0;
			if (r->n_assets < UPD_MAX_ASSETS)
				r->assets[r->n_assets++] = a;
			js_ws(j);
			if (*j->p == ',') {
				j->p++;
				continue;
			}
			if (*j->p == ']') {
				j->p++;
				return 1;
			}
			return j->err = 1, 0;
		}
	}
	return js_skip(j);
}

int upd_parse_releases(const char *json, upd_release *out, int max)
{
	js j;
	int n = 0;

	j.p = json;
	j.err = 0;
	if (!json)
		return -1;
	js_ws(&j);
	if (*j.p != '[')
		return -1;
	j.p++;
	js_ws(&j);
	if (*j.p == ']')
		return 0;
	for (;;) {
		upd_release r;
		memset(&r, 0, sizeof(r));
		if (!js_object(&j, release_field, &r))
			return -1;
		if (n < max)
			out[n++] = r;
		js_ws(&j);
		if (*j.p == ',') {
			j.p++;
			continue;
		}
		if (*j.p == ']')
			break;
		return -1;
	}
	return n;
}

// ---------------------------------------------------------------------
// The choice of the release

const upd_asset *upd_asset_for(const upd_release *r, int platform)
{
	char want[160];
	int i;

	if (platform == UPD_WINDOWS)
		snprintf(want, sizeof(want), "ascent-dtu-setup-%s.exe", r->version);
	else
		snprintf(want, sizeof(want), "ascent-dtu-%s-linux-x86_64.tar.gz", r->version);
	for (i = 0; i < r->n_assets; i++)
		if (!strcmp(r->assets[i].name, want))
			return &r->assets[i];
	return NULL;
}

const upd_release *upd_pick(const upd_release *r, int n, const char *installed, int platform, int pre,
	const char *want)
{
	const upd_release *best = NULL;
	int i;

	for (i = 0; i < n; i++) {
		const upd_release *x = &r[i];
		upd_version v;
		if (x->draft || !upd_version_parse(x->version, &v) || !upd_asset_for(x, platform))
			continue;
		if (want) {
			if (upd_version_cmp(x->version, want) == 0)
				return x;
			continue;
		}
		if (!pre && (x->prerelease || v.pre < 3))
			continue;
		if (upd_version_cmp(x->version, installed) <= 0)
			continue;
		if (!best || upd_version_cmp(x->version, best->version) > 0)
			best = x;
	}
	return best;
}

int upd_update_all_packs(int n, const char *const *installed, const char *const *available, const int *has_sha,
	const int *listed, int *out)
{
	int i, k = 0;

	for (i = 0; i < n; i++)
		if (listed[i] && has_sha[i] && installed[i] && installed[i][0] && available[i] && available[i][0]
				&& strcmp(installed[i], available[i]))
			out[k++] = i;
	return k;
}

int upd_url_ok(const char *url)
{
	if (!url)
		return 0;
	if (!strncmp(url, "https://", 8))
		return url[8] != 0;
	return !strncmp(url, "http://127.0.0.1:", 17) || !strncmp(url, "http://127.0.0.1/", 17)
		|| !strncmp(url, "http://localhost:", 17) || !strncmp(url, "http://localhost/", 17);
}

// ---------------------------------------------------------------------
// The flow

int upd_check(const upd_io *io, const char *releases_url, const char *installed, int platform, int pre,
	const char *want, upd_result *res)
{
	upd_release *list;
	const upd_release *r;
	char *text = NULL;
	size_t len = 0;
	int n;

	memset(res, 0, sizeof(*res));
	if (!upd_url_ok(releases_url)) {
		snprintf(res->error, sizeof(res->error), TR(LN("The address of the releases is not https: %s")), releases_url ? releases_url : "");
		return 2;
	}
	if (!io->fetch_mem(io->ctx, releases_url, &text, &len)) {
		free(text);
		snprintf(res->error, sizeof(res->error), TR(LN("The list of the releases cannot be read (%s).")), releases_url);
		return 2;
	}
	list = calloc(UPD_MAX_RELEASES, sizeof(*list));
	if (!list) {
		free(text);
		snprintf(res->error, sizeof(res->error), TR(LN("Out of memory.")));
		return 2;
	}
	n = upd_parse_releases(text, list, UPD_MAX_RELEASES);
	free(text);
	if (n < 0) {
		free(list);
		snprintf(res->error, sizeof(res->error), TR(LN("The list of the releases is not valid.")));
		return 2;
	}
	r = upd_pick(list, n, installed, platform, pre, want);
	if (r) {
		res->release = *r;
		res->asset = *upd_asset_for(r, platform);
		res->found = 1;
	}
	free(list);
	return 0;
}

int upd_install(const upd_io *io, const upd_result *res, const char *path, const char *args,
	char *err, int err_size)
{
	char part[INST_PATH + 8], hex[65];
	int64_t size;

	err[0] = 0;
	if (!res->found)
		return snprintf(err, err_size, TR(LN("No release."))), 2;
	if (strlen(res->asset.sha256) != 64)
		return snprintf(err, err_size, TR(LN("The release %s has no SHA-256 for %s: it cannot be checked, so it is not installed.")),
			res->release.version, res->asset.name), 3;
	if (!upd_url_ok(res->asset.url))
		return snprintf(err, err_size, TR(LN("The address of %s is not https.")), res->asset.name), 3;
	snprintf(part, sizeof(part), "%s.part", path);
	remove(part);
	if (!io->fetch_file(io->ctx, res->asset.url, part)) {
		remove(part);
		return snprintf(err, err_size, TR(LN("Cannot download %s.")), res->asset.url), 2;
	}
	// The check of the file on the disk, right before it runs
	size = inst_file_size(part);
	if (!inst_sha256_file(part, hex))
		snprintf(hex, sizeof(hex), "-");
	if (size != res->asset.size || strcmp(hex, res->asset.sha256)) {
		remove(part);
		return snprintf(err, err_size, TR(LN("The download of %s is damaged or not the file of the release "
			"(size %lld, SHA-256 %s; the release has size %lld, SHA-256 %s): it was deleted and not run.")),
			res->asset.name, (long long) size, hex, (long long) res->asset.size, res->asset.sha256), 4;
	}
	remove(path);
	if (rename(part, path) != 0) {
		remove(part);
		return snprintf(err, err_size, TR(LN("Cannot write %s.")), path), 2;
	}
	// The name changed, the content did not: check it once more (another
	// program could have written the folder between the two).
	if (!inst_sha256_file(path, hex) || strcmp(hex, res->asset.sha256)) {
		remove(path);
		return snprintf(err, err_size, TR(LN("The file %s changed after the check: it was deleted and not run.")), path), 4;
	}
	if (!io->run(io->ctx, path, args))
		return snprintf(err, err_size, TR(LN("Cannot start %s.")), path), 5;
	return 0;
}

// ---------------------------------------------------------------------
// The state of the check

void upd_state_read(const char *path, upd_state *s)
{
	FILE *f;
	char line[700];

	memset(s, 0, sizeof(*s));
	s->check = 1;
	if (!(f = fopen(path, "r")))
		return;
	while (fgets(line, sizeof(line), f)) {
		char *v = strchr(line, '=');
		if (!v)
			continue;
		*v++ = 0;
		v[strcspn(v, "\r\n")] = 0;
		if (!strcmp(line, "CheckUpdates")) s->check = atoi(v) != 0;
		else if (!strcmp(line, "LastCheck")) s->last = strtoll(v, NULL, 10);
		else if (!strcmp(line, "Latest")) snprintf(s->latest, sizeof(s->latest), "%s", v);
		else if (!strcmp(line, "LatestPage")) snprintf(s->page, sizeof(s->page), "%s", v);
	}
	fclose(f);
}

int upd_state_write(const char *path, const upd_state *s)
{
	FILE *f = fopen(path, "w");
	if (!f)
		return 0;
	fprintf(f, "CheckUpdates=%d\nLastCheck=%lld\nLatest=%s\nLatestPage=%s\n", s->check, (long long) s->last, s->latest, s->page);
	return fclose(f) == 0;
}

int upd_check_due(const upd_state *s, int64_t now)
{
	return s->check && (now - s->last >= 24 * 60 * 60 || s->last > now);
}
