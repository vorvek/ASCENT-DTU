/*
 * ascent-content: installs, removes, checks and repairs the downloadable
 * content of ASCENT (the upscaled textures, interface and movies, the
 * text in the other languages, the replacement music), and
 * downloads the 1.3 patch pack for the setup program.
 *
 * This file is new. The DOS game had no downloadable content.
 *
 * Without a command it opens a window ("ASCENT-DTU Content"). The commands:
 *   ascent-content [--root DIR] [--url URL] list
 *   ascent-content [--root DIR] [--url URL] download PACK FILE
 *   ascent-content [--root DIR] [--url URL] install PACK...
 *   ascent-content [--root DIR] remove PACK...
 *   ascent-content [--root DIR] verify PACK...
 *   ascent-content [--root DIR] [--url URL] repair PACK...
 * The window: --lang CODE (en, es, de, fr, it; the launcher gives its
 * language), else the
 * rule of the launcher (lc_ui_lang, launcher_core.h). The output of the
 * commands stays English: the setup program and the launcher read it.
 *   ascent-content [--root DIR] [--releases URL] update-check [--pre]
 *   ascent-content [--root DIR] [--releases URL] update-program [--pre] [--version V] [--no-launcher]
 *   ascent-content [--root DIR] [--url URL] [--releases URL] update-all [--no-launcher]
 *     (the installed packs with another version on the server, then the
 *     program when a newer release exists; the button "Update all")
 *
 * DIR is the installed game (default: the folder of this program). The
 * server address is base_url of DIR/content.ini, or URL. The server has
 * manifest.txt and the pack files (docs/install.md: the formats).
 *
 * The program update (update.h, docs/install.md "Program updates"): the
 * releases of GitHub (releases_url of the section [update] of content.ini,
 * or --releases URL). update-check prints "INSTALLED <version>" and
 * "RELEASE <version> <page> <file> <size>" or "NOUPDATE". update-program
 * downloads the setup program of the newest release (or of version V, also
 * an older one: a downgrade only when asked), checks its size and SHA-256
 * against the release, and runs it on DIR (an update in place), then ends.
 * --pre also offers pre-releases (always when the installed version is
 * one). The window has the same check and the button "Update program".
 *
 * The output lines: "PROGRESS <percent> <text>", "INFO <text>",
 * "PACK ..." (list) and "ERROR: <text>". The exit status: 0 done,
 * 1 usage, 2 download failed, 3 no such pack or no server address,
 * 4 SHA-256 mismatch, 5 write or extract error, 7 the pack is damaged.
 * update-program: 0 the setup program runs, 2 download failed or no
 * release, 3 the release has no SHA-256, 4 SHA-256 mismatch, 5 the setup
 * program cannot start.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <io.h>
#include <fcntl.h>

#include <windows.h>
#include <winhttp.h>
#include <commctrl.h>
#include <process.h>
#include <shlobj.h>

#include "inst.h"
#include "update.h"
#include "launcher_core.h"		// the language and the catalog, as the launcher

// The texts of the window: English, or another language from the catalogs
// of the program (engine/lang/<code>_port.catalog). LN marks them for
// tools/lang_extract.py and test_launcher. The console output stays English
// (the setup program reads it): Ui_lang changes only for the window.
#define LN(s)	(s)
static int Ui_lang = LC_LANG_EN;
#define T(s)	lc_tr(Ui_lang, s)

enum { EXIT_USAGE = 1, EXIT_DOWNLOAD, EXIT_NO_PACK, EXIT_HASH, EXIT_WRITE, EXIT_6, EXIT_DAMAGED };

// The version of the program (ASCENT_VERSION of the build, installer/build.sh)
#ifndef ASCENT_PROGRAM_VERSION
#define ASCENT_PROGRAM_VERSION ""
#endif
static const char *program_version(void)
{
	return ASCENT_PROGRAM_VERSION[0] ? ASCENT_PROGRAM_VERSION : "dev";
}

#define MAX_PACKS 32

typedef struct {
	char name[32], version[32], target[16], file[128], sha256[65], title[160];
	int64_t size, files;
	// the installed state
	char installed[32];		// version, or "" if not installed
	int state;				// 0 unknown, 1 good, 2 damaged
} pack;

static char Root[INST_PATH];
static char Base_url[1024];
static char Header_name[64], Header_value[256], User_agent[128];
static char Releases_url[1024], Release_page[512];
// The requests to the content server carry the client header; the
// requests to GitHub do not (they carry the Accept header of its API).
static int Http_github;
static pack Packs[MAX_PACKS];
static int N_packs;
static int Have_manifest;

static char Last_error[1024];

// The progress of the current job: the window reads it; the console
// mode prints it.
static volatile LONG Progress_percent;
static char Progress_text[256];
static int Gui;
static HWND Main_wnd;
static int Prog_lo = 0, Prog_hi = 100;	// the part of the bar of a job ("Update all": one bar for the run)
static int Pre_arg;
#define WM_APP_PROGRESS		(WM_APP + 1)
#define WM_APP_DONE			(WM_APP + 2)

static void out(const char *fmt, ...)
{
	va_list a;
	if (Gui)
		return;
	va_start(a, fmt);
	vprintf(fmt, a);
	va_end(a);
	putchar('\n');
	fflush(stdout);
}

static int fail(int code, const char *fmt, ...)
{
	va_list a;
	va_start(a, fmt);
	vsnprintf(Last_error, sizeof(Last_error), T(fmt), a);
	va_end(a);
	out("ERROR: %s", Last_error);
	return code;
}

static void progress(int percent, const char *fmt, ...)
{
	va_list a;
	char text[256];

	va_start(a, fmt);
	vsnprintf(text, sizeof(text), T(fmt), a);
	va_end(a);
	if (percent < 0) percent = 0;
	if (percent > 100) percent = 100;
	percent = Prog_lo + percent * (Prog_hi - Prog_lo) / 100;		// a part of "Update all"
	if (Gui) {
		int changed = percent != Progress_percent || strcmp(text, Progress_text);
		Progress_percent = percent;
		snprintf(Progress_text, sizeof(Progress_text), "%s", text);
		if (changed)
			PostMessageA(Main_wnd, WM_APP_PROGRESS, 0, 0);
	} else
		out("PROGRESS %d %s", percent, text);
}

// ---------------------------------------------------------------------
// The configuration

static void read_config(const char *url_arg)
{
	char ini[INST_PATH];

	inst_join(ini, sizeof(ini), Root, "content.ini");
	GetPrivateProfileStringA("content", "base_url", "", Base_url, sizeof(Base_url), ini);
	GetPrivateProfileStringA("content", "client_header", "X-Ascent-Client", Header_name, sizeof(Header_name), ini);
	GetPrivateProfileStringA("content", "client_token", "", Header_value, sizeof(Header_value), ini);
	GetPrivateProfileStringA("content", "user_agent", "ASCENT-Setup/1.0", User_agent, sizeof(User_agent), ini);
	GetPrivateProfileStringA("update", "releases_url", "", Releases_url, sizeof(Releases_url), ini);
	GetPrivateProfileStringA("update", "release_page", "", Release_page, sizeof(Release_page), ini);
	if (url_arg)
		snprintf(Base_url, sizeof(Base_url), "%s", url_arg);
	if (Base_url[0] && Base_url[strlen(Base_url) - 1] != '/')
		strncat(Base_url, "/", sizeof(Base_url) - strlen(Base_url) - 1);
}

// ---------------------------------------------------------------------
// HTTP (WinHTTP)

typedef struct {
	FILE *f;					// the output file, or
	char *mem; size_t mem_len, mem_max;	// the output in memory
	inst_sha256 sha;
	int64_t total, done;
	const char *what;
} http_sink;

static void wide(const char *s, wchar_t *w, int n)
{
	MultiByteToWideChar(CP_UTF8, 0, s, -1, w, n);
}

static int http_get(const char *url, http_sink *sink)
{
	wchar_t wurl[2048], host[256], path[2048], wua[128], hdr[512];
	URL_COMPONENTSW uc;
	HINTERNET ses = NULL, con = NULL, req = NULL;
	DWORD status = 0, len = sizeof(status), avail, got;
	int ok = 0;
	static char buf[1 << 16];

	wide(url, wurl, 2048);
	memset(&uc, 0, sizeof(uc));
	uc.dwStructSize = sizeof(uc);
	uc.lpszHostName = host; uc.dwHostNameLength = 256;
	uc.lpszUrlPath = path; uc.dwUrlPathLength = 2048;
	if (!WinHttpCrackUrl(wurl, 0, 0, &uc))
		return fail(EXIT_DOWNLOAD, LN("The address %s is not valid."), url), 0;
	wide(User_agent, wua, 128);
	ses = WinHttpOpen(wua, WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
	if (!ses)
		ses = WinHttpOpen(wua, WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
	if (!ses)
		goto done;
	WinHttpSetTimeouts(ses, 15000, 15000, 30000, 60000);
	con = WinHttpConnect(ses, host, uc.nPort, 0);
	if (!con)
		goto done;
	req = WinHttpOpenRequest(con, L"GET", path, NULL, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES,
		uc.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0);
	if (!req)
		goto done;
	hdr[0] = 0;
	if (Http_github == 1)		// the API
		wide("Accept: application/vnd.github+json\r\nX-GitHub-Api-Version: 2022-11-28", hdr, 512);
	else if (Http_github)		// a file of a release: no extra header
		;
	else if (Header_name[0] && Header_value[0]) {
		char h[400];
		snprintf(h, sizeof(h), "%s: %s", Header_name, Header_value);
		wide(h, hdr, 512);
	}
	if (!WinHttpSendRequest(req, hdr[0] ? hdr : WINHTTP_NO_ADDITIONAL_HEADERS, hdr[0] ? (DWORD) -1L : 0,
			WINHTTP_NO_REQUEST_DATA, 0, 0, 0) || !WinHttpReceiveResponse(req, NULL))
		goto done;
	WinHttpQueryHeaders(req, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX,
		&status, &len, WINHTTP_NO_HEADER_INDEX);
	if (status != 200) {
		fail(EXIT_DOWNLOAD, LN("The server answered %lu for %s."), (unsigned long) status, url);
		status = 0xFFFFFFFF;
		goto done;
	}
	{
		wchar_t cl[32];
		DWORD cll = sizeof(cl);
		if (WinHttpQueryHeaders(req, WINHTTP_QUERY_CONTENT_LENGTH, WINHTTP_HEADER_NAME_BY_INDEX, cl, &cll, WINHTTP_NO_HEADER_INDEX) && sink->total <= 0)
			sink->total = _wtoi64(cl);
	}
	for (;;) {
		avail = 0;
		if (!WinHttpQueryDataAvailable(req, &avail))
			goto done;
		if (avail == 0)
			break;
		if (avail > sizeof(buf))
			avail = sizeof(buf);
		if (!WinHttpReadData(req, buf, avail, &got))
			goto done;
		if (got == 0)
			break;
		inst_sha256_add(&sink->sha, buf, got);
		if (sink->f) {
			if (fwrite(buf, 1, got, sink->f) != got) {
				fail(EXIT_WRITE, LN("Cannot write the download of %s (disk full?)."), url);
				status = 0xFFFFFFFF;
				goto done;
			}
		} else {
			if (sink->mem_len + got + 1 > sink->mem_max) {
				size_t m = (sink->mem_max ? sink->mem_max * 2 : 65536) + got;
				char *n = realloc(sink->mem, m);
				if (!n)
					goto done;
				sink->mem = n;
				sink->mem_max = m;
			}
			memcpy(sink->mem + sink->mem_len, buf, got);
			sink->mem_len += got;
			sink->mem[sink->mem_len] = 0;
		}
		sink->done += got;
		if (sink->what && sink->total > 0)
			progress((int) (sink->done * 100 / sink->total), LN("Downloading %s: %lld of %lld MB"), sink->what,
				(long long) (sink->done >> 20), (long long) (sink->total >> 20));
	}
	ok = 1;
done:
	if (!ok && status != 0xFFFFFFFF)
		fail(EXIT_DOWNLOAD, LN("Cannot download %s (error %lu). Check the Internet connection."), url, (unsigned long) GetLastError());
	if (req) WinHttpCloseHandle(req);
	if (con) WinHttpCloseHandle(con);
	if (ses) WinHttpCloseHandle(ses);
	return ok;
}

// ---------------------------------------------------------------------
// The manifest and the installed state

static pack *find_pack(const char *name)
{
	int i;
	for (i = 0; i < N_packs; i++)
		if (!inst_stricmp(Packs[i].name, name))
			return &Packs[i];
	return NULL;
}

static pack *add_pack(const char *name)
{
	pack *p = find_pack(name);
	if (p || N_packs == MAX_PACKS)
		return p;
	p = &Packs[N_packs++];
	memset(p, 0, sizeof(*p));
	snprintf(p->name, sizeof(p->name), "%s", name);
	return p;
}

// The title of a pack in the language of the window: the packs that the
// program knows by their name (shorter than the titles of manifest.txt, which
// are English), else the title of the manifest.
static const char *pack_title(const pack *p)
{
	static const struct { const char *name, *title; } known[] = {
		{ "patch13",  LN("Files of the 1.3 patch") },
		{ "textures", LN("Upscaled textures") },
		{ "ui",       LN("Upscaled interface pictures") },
		{ "movies",   LN("Upscaled movies") },
		{ "lang_es",  LN("Spanish text and pictures") },
		{ "lang_de",  LN("German text and pictures") },
		{ "lang_fr",  LN("French text and pictures") },
		{ "lang_it",  LN("Italian text and pictures") },
		{ "music",    LN("Replacement music") },
		{ "models",   LN("Improved character and monster models") },
		// the pack of the port sounds (removed on 2026-11-23): an installation
		// of that time can still have it
		{ "sounds",   LN("Port sounds") },
	};
	int i;

	for (i = 0; i < (int) (sizeof(known) / sizeof(known[0])); i++)
		if (!inst_stricmp(p->name, known[i].name))
			return T(known[i].title);
	return p->title[0] ? p->title : p->name;
}

static void state_path(char *out, int size, const char *name)
{
	char dir[INST_PATH], file[64];
	inst_join(dir, sizeof(dir), Root, "content/installed");
	snprintf(file, sizeof(file), "%s.txt", name);
	inst_join(out, size, dir, file);
}

// The installed packs (content/installed/<name>.txt: "version=...",
// "target=...", "title=...", then the file list).
static void read_installed(void)
{
	char dir[INST_PATH];
	inst_list l;
	int i;

	for (i = 0; i < N_packs; i++)
		Packs[i].installed[0] = 0;
	inst_join(dir, sizeof(dir), Root, "content/installed");
	if (!inst_list_dir(dir, &l))
		return;
	for (i = 0; i < l.n; i++) {
		char name[64], path[INST_PATH], line[512];
		FILE *f;
		pack *p;
		if (inst_stricmp(inst_ext(l.name[i]), "txt"))
			continue;
		snprintf(name, sizeof(name), "%s", l.name[i]);
		*strrchr(name, '.') = 0;
		inst_join(path, sizeof(path), dir, l.name[i]);
		if (!(f = fopen(path, "r")) || !(p = add_pack(name))) {
			if (f) fclose(f);
			continue;
		}
		while (fgets(line, sizeof(line), f)) {
			line[strcspn(line, "\r\n")] = 0;
			if (!strncmp(line, "version=", 8)) snprintf(p->installed, sizeof(p->installed), "%s", line + 8);
			else if (!strncmp(line, "target=", 7) && !p->target[0]) snprintf(p->target, sizeof(p->target), "%s", line + 7);
			else if (!strncmp(line, "title=", 6) && !p->title[0]) snprintf(p->title, sizeof(p->title), "%s", line + 6);
			else if (line[0] != '=' && strchr(line, '=') == NULL)
				break;
		}
		fclose(f);
	}
	inst_list_free(&l);
}

// manifest.txt: comment lines with '#', then one line for each pack with
// the fields separated by tabs: name, version, target, file, size,
// sha256, files, title.
static int load_manifest(void)
{
	http_sink s;
	char url[1200], *line, *next;

	if (!Base_url[0])
		return fail(EXIT_NO_PACK, LN("No content server is set (base_url in content.ini)."));
	memset(&s, 0, sizeof(s));
	inst_sha256_init(&s.sha);
	snprintf(url, sizeof(url), "%smanifest.txt", Base_url);
	if (!http_get(url, &s)) {
		free(s.mem);
		return EXIT_DOWNLOAD;
	}
	for (line = s.mem; line && *line; line = next) {
		char *f[8];
		int n = 0;
		pack *p;
		next = strchr(line, '\n');
		if (next)
			*next++ = 0;
		line[strcspn(line, "\r")] = 0;
		if (line[0] == '#' || line[0] == 0)
			continue;
		f[n++] = line;
		while (n < 8 && strchr(f[n - 1], '\t')) {
			char *t = strchr(f[n - 1], '\t');
			*t = 0;
			f[n++] = t + 1;
		}
		if (n < 8 || strlen(f[5]) != 64 || !(p = add_pack(f[0])))
			continue;
		snprintf(p->version, sizeof(p->version), "%s", f[1]);
		snprintf(p->target, sizeof(p->target), "%s", f[2]);
		snprintf(p->file, sizeof(p->file), "%s", f[3]);
		p->size = _atoi64(f[4]);
		snprintf(p->sha256, sizeof(p->sha256), "%s", f[5]);
		p->files = _atoi64(f[6]);
		snprintf(p->title, sizeof(p->title), "%s", f[7]);
	}
	free(s.mem);
	Have_manifest = 1;
	return 0;
}

// ---------------------------------------------------------------------
// Download, install, remove, verify

static int download_pack(pack *p, const char *to)
{
	http_sink s;
	char url[1400], part[INST_PATH + 8], hex[65];
	int ok;

	if (!p->sha256[0])
		return fail(EXIT_NO_PACK, LN("The server has no pack %s."), p->name);
	snprintf(part, sizeof(part), "%s.part", to);
	memset(&s, 0, sizeof(s));
	inst_sha256_init(&s.sha);
	s.total = p->size;
	s.what = pack_title(p);
	s.f = fopen(part, "wb");
	if (!s.f)
		return fail(EXIT_WRITE, LN("Cannot write %s."), part);
	snprintf(url, sizeof(url), "%s%s", Base_url, p->file);
	ok = http_get(url, &s);
	if (fclose(s.f))
		ok = 0;
	if (!ok) {
		remove(part);
		return Last_error[0] ? EXIT_DOWNLOAD : fail(EXIT_DOWNLOAD, LN("Cannot download %s."), url);
	}
	inst_sha256_hex(&s.sha, hex);
	if (s.done != p->size || strcmp(hex, p->sha256)) {
		remove(part);
		return fail(EXIT_HASH, LN("The download of %s is damaged: SHA-256 %s, size %lld; expected %s, size %lld."),
			p->name, hex, (long long) s.done, p->sha256, (long long) p->size);
	}
	remove(to);
	if (rename(part, to) != 0) {
		remove(part);
		return fail(EXIT_WRITE, LN("Cannot write %s."), to);
	}
	out("INFO downloaded %s (%lld bytes, SHA-256 %s)", p->file, (long long) p->size, hex);
	return 0;
}

static void target_dir(const pack *p, char *out, int size)
{
	inst_join(out, size, Root, !inst_stricmp(p->target, "data") ? "data" : "hd");
}

// Remove the empty folders from dir up to (not including) stop.
static void prune_dirs(char *dir, const char *stop)
{
	while (strlen(dir) > strlen(stop) && RemoveDirectoryA(dir)) {
		char *s = strrchr(dir, '/'), *b = strrchr(dir, '\\');
		if (b > s) s = b;
		if (!s) break;
		*s = 0;
	}
}

static int remove_files(const pack *p, const char *list_path)
{
	char tdir[INST_PATH], line[1024];
	FILE *f = fopen(list_path, "r");

	if (!f)
		return 0;
	target_dir(p, tdir, sizeof(tdir));
	while (fgets(line, sizeof(line), f)) {
		char *rel, path[INST_PATH];
		line[strcspn(line, "\r\n")] = 0;
		if (strlen(line) < 68 || line[64] != ' ' || !(rel = strchr(line + 65, ' ')))
			continue;
		rel++;
		inst_join(path, sizeof(path), tdir, rel);
		SetFileAttributesA(path, FILE_ATTRIBUTE_NORMAL);
		DeleteFileA(path);
		{
			char d[INST_PATH], *s, *b;
			snprintf(d, sizeof(d), "%s", path);
			s = strrchr(d, '/'); b = strrchr(d, '\\');
			if (b > s) s = b;
			if (s) {
				*s = 0;
				prune_dirs(d, tdir);
			}
		}
	}
	fclose(f);
	return 1;
}

static int cmd_remove(pack *p)
{
	char sp[INST_PATH], tdir[INST_PATH];

	state_path(sp, sizeof(sp), p->name);
	if (!inst_is_file(sp))
		return fail(EXIT_NO_PACK, LN("The pack %s is not installed."), p->name);
	progress(0, LN("Removing %s"), pack_title(p));
	remove_files(p, sp);
	remove(sp);
	target_dir(p, tdir, sizeof(tdir));
	RemoveDirectoryA(tdir);			// only if it is empty
	p->installed[0] = 0;
	progress(100, LN("Removed %s"), pack_title(p));
	out("INFO removed %s", p->name);
	return 0;
}

static void on_extract(int64_t n, void *arg)
{
	int64_t *d = arg;
	d[0] += n;
	if (d[1] > 0 && (d[0] - n) * 100 / d[1] != d[0] * 100 / d[1])
		progress((int) (d[0] * 100 / d[1]), LN("Installing"));
}

// A hash of a file with its identity: the hard links of a pack are
// checked once.
typedef struct { DWORD vol, hi, lo; char hex[65]; } id_hash;
static id_hash *Id_cache;
static int N_id, Max_id;

static int hash_cached(const char *path, char hex[65])
{
	BY_HANDLE_FILE_INFORMATION fi;
	HANDLE h = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, 0, NULL);
	int i, ok;

	if (h == INVALID_HANDLE_VALUE)
		return 0;
	ok = GetFileInformationByHandle(h, &fi);
	CloseHandle(h);
	if (ok)
		for (i = 0; i < N_id; i++)
			if (Id_cache[i].vol == fi.dwVolumeSerialNumber && Id_cache[i].hi == fi.nFileIndexHigh && Id_cache[i].lo == fi.nFileIndexLow) {
				memcpy(hex, Id_cache[i].hex, 65);
				return 1;
			}
	if (!inst_sha256_file(path, hex))
		return 0;
	if (ok) {
		if (N_id == Max_id) {
			Max_id = Max_id ? Max_id * 2 : 4096;
			Id_cache = realloc(Id_cache, Max_id * sizeof(*Id_cache));
		}
		Id_cache[N_id].vol = fi.dwVolumeSerialNumber;
		Id_cache[N_id].hi = fi.nFileIndexHigh;
		Id_cache[N_id].lo = fi.nFileIndexLow;
		memcpy(Id_cache[N_id].hex, hex, 65);
		N_id++;
	}
	return 1;
}

// Check the files of an installed pack. Returns 0 if good, EXIT_DAMAGED.
static int cmd_verify(pack *p, int quiet)
{
	char sp[INST_PATH], tdir[INST_PATH], line[1024];
	FILE *f;
	int n = 0, bad = 0, total = 0;

	state_path(sp, sizeof(sp), p->name);
	if (!(f = fopen(sp, "r")))
		return fail(EXIT_NO_PACK, LN("The pack %s is not installed."), p->name);
	target_dir(p, tdir, sizeof(tdir));
	while (fgets(line, sizeof(line), f))
		if (strlen(line) > 68 && line[64] == ' ')
			total++;
	rewind(f);
	N_id = 0;
	while (fgets(line, sizeof(line), f)) {
		char *rel, path[INST_PATH], hex[65];
		int64_t size;
		line[strcspn(line, "\r\n")] = 0;
		if (strlen(line) < 68 || line[64] != ' ' || !(rel = strchr(line + 65, ' ')))
			continue;
		size = _atoi64(line + 65);
		rel++;
		line[64] = 0;
		inst_join(path, sizeof(path), tdir, rel);
		if (inst_file_size(path) != size || !hash_cached(path, hex) || strcmp(hex, line)) {
			if (bad < 5)
				out("INFO damaged or missing: %s", rel);
			bad++;
		}
		if (++n % 64 == 0 || n == total)
			progress(total ? n * 100 / total : 100, LN("Checking %s: %d of %d files"), p->name, n, total);
	}
	fclose(f);
	p->state = bad ? 2 : 1;
	if (bad) {
		if (!quiet)
			fail(EXIT_DAMAGED, LN("The pack %s has %d damaged or missing files of %d."), p->name, bad, n);
		return EXIT_DAMAGED;
	}
	out("INFO %s: %d files are good", p->name, n);
	return 0;
}

static int cmd_install(pack *p)
{
	char dl_dir[INST_PATH], zip_path[INST_PATH], tdir[INST_PATH], sp[INST_PATH];
	inst_zip z;
	char *files = NULL, *links = NULL, *line, *next;
	int i, rc;
	int64_t prog[2] = { 0, 0 };
	FILE *st;

	if (!Have_manifest && (rc = load_manifest()) != 0)
		return rc;
	if (!p->sha256[0])
		return fail(EXIT_NO_PACK, LN("The server has no pack %s."), p->name);
	inst_join(dl_dir, sizeof(dl_dir), Root, "content/download");
	if (!inst_mkdirs(dl_dir))
		return fail(EXIT_WRITE, LN("Cannot make the folder %s."), dl_dir);
	inst_join(zip_path, sizeof(zip_path), dl_dir, p->file);
	if ((rc = download_pack(p, zip_path)) != 0) {
		RemoveDirectoryA(dl_dir);		// only if it is empty
		return rc;
	}
	if (!inst_zip_open(&z, zip_path)) {
		remove(zip_path);
		return fail(EXIT_WRITE, LN("The pack %s is not a ZIP archive."), p->file);
	}
	i = inst_zip_find(&z, "_files.txt");
	files = i >= 0 ? inst_zip_read(&z, i, NULL) : NULL;
	i = inst_zip_find(&z, "_links.txt");
	links = i >= 0 ? inst_zip_read(&z, i, NULL) : NULL;
	if (!files) {
		inst_zip_close(&z);
		remove(zip_path);
		return fail(EXIT_WRITE, LN("The pack %s has no file list."), p->file);
	}
	// A new version replaces the files of the old one.
	state_path(sp, sizeof(sp), p->name);
	if (inst_is_file(sp))
		remove_files(p, sp);
	target_dir(p, tdir, sizeof(tdir));
	for (i = 0; i < z.n; i++)
		prog[1] += z.e[i].usize;
	rc = 0;
	for (i = 0; i < z.n && !rc; i++) {
		char to[INST_PATH], hex[65], *d;
		const char *name = z.e[i].name;
		if (name[0] == '_' || name[strlen(name) - 1] == '/')
			continue;
		inst_join(to, sizeof(to), tdir, name);
		d = strrchr(to, '/');
		if (d) {
			*d = 0;
			inst_mkdirs(to);
			*d = '/';
		}
		// The CRC of the ZIP entry is checked here; the SHA-256 of the file
		// list is checked at the end (cmd_verify).
		if (!inst_zip_extract(&z, i, to, hex, on_extract, prog))
			rc = fail(EXIT_WRITE, LN("Cannot extract %s of the pack %s (disk full?)."), name, p->name);
	}
	inst_zip_close(&z);
	// The duplicates: hard links (or copies) of a file of the pack.
	if (!rc && links) {
		int n = 0;
		for (line = links; line && *line; line = next) {
			char *tab, a[INST_PATH], b[INST_PATH], *d;
			next = strchr(line, '\n');
			if (next)
				*next++ = 0;
			line[strcspn(line, "\r")] = 0;
			if (!(tab = strchr(line, '\t')))
				continue;
			*tab = 0;
			inst_join(a, sizeof(a), tdir, line);		// the link
			inst_join(b, sizeof(b), tdir, tab + 1);	// the file of the pack
			d = strrchr(a, '/');
			if (d) {
				*d = 0;
				inst_mkdirs(a);
				*d = '/';
			}
			if (!inst_link_or_copy(b, a)) {
				rc = fail(EXIT_WRITE, LN("Cannot make %s (disk full?)."), a);
				break;
			}
			if (++n % 500 == 0)
				progress(100, LN("Installing %s: %d links"), p->name, n);
		}
	}
	free(links);
	remove(zip_path);
	RemoveDirectoryA(dl_dir);
	if (!rc) {
		char dir[INST_PATH];
		inst_join(dir, sizeof(dir), Root, "content/installed");
		inst_mkdirs(dir);
		st = fopen(sp, "w");
		if (!st || fprintf(st, "version=%s\ntarget=%s\ntitle=%s\n%s", p->version, p->target, p->title, files) < 0) {
			if (st) fclose(st);
			rc = fail(EXIT_WRITE, LN("Cannot write %s."), sp);
		} else if (fclose(st))
			rc = fail(EXIT_WRITE, LN("Cannot write %s."), sp);
	}
	free(files);
	if (rc)
		return rc;
	// The check of what was written (the file list has the SHA-256 of
	// each file).
	if ((rc = cmd_verify(p, 1)) != 0)
		return fail(EXIT_HASH, LN("The files of %s do not match the file list of the pack."), p->name);
	snprintf(p->installed, sizeof(p->installed), "%s", p->version);
	out("INFO installed %s version %s", p->name, p->version);
	progress(100, LN("Installed %s"), pack_title(p));
	return 0;
}

static int cmd_repair(pack *p)
{
	int rc = cmd_verify(p, 1);
	if (rc == 0)
		return 0;
	if (rc != EXIT_DAMAGED)
		return rc;
	out("INFO repairing %s", p->name);
	return cmd_install(p);
}

// ---------------------------------------------------------------------
// The program update (update.h). The releases and the setup program come
// from GitHub over HTTPS; the setup program runs only after the check of
// its size and SHA-256 against the release.

static upd_result Release;		// the result of the last check
static int No_launcher;			// update-program --no-launcher
static int Release_rc = -1;		// -1 not checked, 0 checked, 2 failed

static int io_fetch_mem(void *ctx, const char *url, char **out, size_t *len)
{
	http_sink s;
	int ok;

	(void) ctx;
	memset(&s, 0, sizeof(s));
	inst_sha256_init(&s.sha);
	Http_github = 1;
	ok = http_get(url, &s);
	Http_github = 0;
	if (ok && !s.mem)
		s.mem = calloc(1, 1);
	*out = s.mem;
	*len = s.mem_len;
	return ok && s.mem;
}

static int io_fetch_file(void *ctx, const char *url, const char *path)
{
	const upd_result *r = ctx;
	http_sink s;
	int ok;

	memset(&s, 0, sizeof(s));
	inst_sha256_init(&s.sha);
	s.total = r ? r->asset.size : 0;
	s.what = T(LN("the setup program"));
	if (!(s.f = fopen(path, "wb")))
		return fail(EXIT_WRITE, LN("Cannot write %s."), path), 0;
	Http_github = 2;
	ok = http_get(url, &s);
	Http_github = 0;
	if (fclose(s.f))
		ok = 0;
	return ok;
}

static int io_run(void *ctx, const char *path, const char *args)
{
	wchar_t cmd[4096];
	char line[3000];
	STARTUPINFOW si;
	PROCESS_INFORMATION pi;

	(void) ctx;
	snprintf(line, sizeof(line), "\"%s\" %s", path, args);
	wide(line, cmd, 4096);
	memset(&si, 0, sizeof(si));
	si.cb = sizeof(si);
	if (!CreateProcessW(NULL, cmd, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi))
		return 0;
	CloseHandle(pi.hThread);
	CloseHandle(pi.hProcess);
	return 1;
}

static void make_io(upd_io *io, void *ctx)
{
	io->ctx = ctx;
	io->fetch_mem = io_fetch_mem;
	io->fetch_file = io_fetch_file;
	io->run = io_run;
}

// Pre-releases are offered when the user asks, or when the installed
// version is a pre-release (a tester of 1.0-rc1 gets 1.0-rc2 and 1.0).
static int want_pre(int arg)
{
	return arg || upd_version_is_pre(program_version());
}

static int program_check(int pre, const char *want)
{
	upd_io io;
	int rc;

	if (!Releases_url[0]) {
		snprintf(Release.error, sizeof(Release.error), "%s", T(LN("No address of the releases (releases_url in content.ini).")));
		return Release_rc = fail(EXIT_NO_PACK, "%s", Release.error);
	}
	make_io(&io, NULL);
	rc = upd_check(&io, Releases_url, program_version(), UPD_WINDOWS, want_pre(pre), want, &Release);
	if (rc)
		fail(EXIT_DOWNLOAD, "%s", Release.error);
	return Release_rc = rc;
}

// Downloads, checks and runs the setup program of Release on the install
// in Root (setup option /UPDATE=1: keep the game files, the packs and the
// settings; ascent.iss). Returns 0 when the setup program runs.
static int program_update(void)
{
	char dir[INST_PATH], path[INST_PATH], log[INST_PATH], args[2 * INST_PATH + 200], err[600];
	wchar_t wtmp[MAX_PATH];
	upd_io io;
	int rc;

	if (!Release.found)
		return fail(EXIT_DOWNLOAD, LN("There is no newer release."));
	if (!GetTempPathW(MAX_PATH, wtmp) || !WideCharToMultiByte(CP_UTF8, 0, wtmp, -1, dir, sizeof(dir), NULL, NULL))
		return fail(EXIT_WRITE, LN("No folder for temporary files."));
	inst_join(path, sizeof(path), dir, "ASCENT-DTU-update");
	snprintf(dir, sizeof(dir), "%s", path);
	inst_remove_tree(dir);		// the setup programs of earlier updates
	if (!inst_mkdirs(dir))
		return fail(EXIT_WRITE, LN("Cannot make the folder %s."), dir);
	inst_join(path, sizeof(path), dir, Release.asset.name);
	inst_join(log, sizeof(log), dir, "setup.log");
	// /UPDATE=1: an update in place (no disc, no import, no new downloads);
	// /RUNLAUNCHER=1: the launcher starts again at the end (not with
	// --no-launcher, for a scripted update).
	snprintf(args, sizeof(args), "/SILENT /SUPPRESSMSGBOXES /NORESTART /CLOSEAPPLICATIONS /SP- /UPDATE=1 /RUNLAUNCHER=%d "
		"/DIR=\"%s\" /LOG=\"%s\"", No_launcher ? 0 : 1, Root, log);
	progress(0, LN("Downloading ASCENT-DTU %s"), Release.release.version);
	make_io(&io, &Release);
	rc = upd_install(&io, &Release, path, args, err, sizeof(err));
	if (rc)
		return fail(rc, "%s", err);
	out("INFO the setup program of %s runs (SHA-256 %s)", Release.release.version, Release.asset.sha256);
	progress(100, LN("The setup program of ASCENT-DTU %s runs."), Release.release.version);
	return 0;
}

static void program_text(char *text, int size)
{
	const char *v = program_version();

	if (Release_rc < 0)
		snprintf(text, size, T(LN("Program: ASCENT-DTU %s. Checking for a new release...")), v);
	else if (Release_rc)
		snprintf(text, size, T(LN("Program: ASCENT-DTU %s. The releases cannot be checked now.")), v);
	else if (Release.found)
		snprintf(text, size, T(LN("Program: ASCENT-DTU %s. A new release is available: %s (%.10s).")), v,
			Release.release.version, Release.release.published);
	else
		snprintf(text, size, T(LN("Program: ASCENT-DTU %s, the newest release.")), v);
}

// ---------------------------------------------------------------------
// The window

// ---------------------------------------------------------------------
// Update all: each installed pack with another version on the server
// (upd_update_all_packs), then the program when a newer release exists.
// The packs first: the setup program of the program closes the window. A
// pack that fails does not stop the others; the program waits until all
// packs are updated.

static int plan_packs(int *out)
{
	const char *inst[MAX_PACKS], *avail[MAX_PACKS];
	int sha[MAX_PACKS], listed[MAX_PACKS], i;

	for (i = 0; i < N_packs; i++) {
		inst[i] = Packs[i].installed;
		avail[i] = Packs[i].version;
		sha[i] = Packs[i].sha256[0] != 0;
		listed[i] = inst_stricmp(Packs[i].target, "data") != 0;
	}
	return upd_update_all_packs(N_packs, inst, avail, sha, listed, out);
}

static int update_all_due(void)
{
	int idx[MAX_PACKS];
	return plan_packs(idx) > 0 || (Release_rc == 0 && Release.found);
}

// Returns 0 when all is done (the program update runs if *program_runs),
// else the code of the first failure. result gets the message of the run.
static int update_all(char *result, int size, int *program_runs)
{
	int idx[MAX_PACKS], n = plan_packs(idx), i, rc = 0, bad = 0, good = 0;
	char failed[600] = "", done[600] = "", first[sizeof(Last_error)] = "";

	*program_runs = 0;
	result[0] = 0;
	for (i = 0; i < n; i++) {
		pack *p = &Packs[idx[i]];
		int r;
		Prog_lo = i * 100 / n;
		Prog_hi = (i + 1) * 100 / n;
		Last_error[0] = 0;
		r = cmd_install(p);
		if (r) {
			if (!rc)
				rc = r;
			if (!first[0])
				snprintf(first, sizeof(first), "%s", Last_error);
			snprintf(failed + strlen(failed), sizeof(failed) - strlen(failed), "%s%s", bad++ ? ", " : "", pack_title(p));
		} else
			snprintf(done + strlen(done), sizeof(done) - strlen(done), "%s%s", good++ ? ", " : "", pack_title(p));
	}
	Prog_lo = 0;
	Prog_hi = 100;
	if (bad) {
		snprintf(result, size, T(LN("Could not update: %s (%s).")), failed, first);
		if (Release.found)
			snprintf(result + strlen(result), size - strlen(result), " %s",
				T(LN("The program is updated after the packs: click Update all again.")));
		snprintf(Last_error, sizeof(Last_error), "%s", result);
		return rc;
	}
	if (Release_rc == 0 && Release.found) {
		if ((rc = program_update()) != 0) {
			snprintf(result, size, "%s", Last_error);
			return rc;
		}
		*program_runs = 1;
		return 0;
	}
	if (good)
		snprintf(result, size, T(LN("Updated: %s.")), done);
	else
		snprintf(result, size, "%s", T(LN("Everything is up to date.")));
	return 0;
}

// ---------------------------------------------------------------------
// The window

enum { ID_LIST = 100, ID_INSTALL, ID_REMOVE, ID_REPAIR, ID_REFRESH, ID_CLOSE, ID_STATUS, ID_BAR, ID_PROGRAM, ID_UPDATE,
	ID_UPDATE_ALL };
static HWND List, Status, Bar, Buttons[6], Program, Update_button;
static int Lang_arg = -1;		// --lang CODE: the language of the window (the launcher gives its own)
static volatile LONG Busy;
static int Job_cmd, Job_pack, Job_rc, Job_program_runs;
static char Job_text[1200];
static HFONT Font;

static void fmt_size(int64_t b, char *out, int n)
{
	if (b >= (1 << 20)) snprintf(out, n, "%lld MB", (long long) ((b + (1 << 19)) >> 20));
	else if (b > 0) snprintf(out, n, "%lld KB", (long long) ((b + 1023) >> 10));
	else snprintf(out, n, "-");
}

static void fill_list(void)
{
	int i, row = 0, sel = (int) SendMessageA(List, LVM_GETNEXTITEM, (WPARAM) -1, LVNI_SELECTED);

	SendMessageA(List, LVM_DELETEALLITEMS, 0, 0);
	for (i = 0; i < N_packs; i++) {
		pack *p = &Packs[i];
		LVITEMA it;
		char size[32], status[64];
		if (!inst_stricmp(p->target, "data"))		// the patch is for the setup program
			continue;
		memset(&it, 0, sizeof(it));
		it.mask = LVIF_TEXT | LVIF_PARAM;
		it.iItem = row;
		it.pszText = (char *) pack_title(p);
		it.lParam = i;
		SendMessageA(List, LVM_INSERTITEMA, 0, (LPARAM) &it);
		fmt_size(p->size, size, sizeof(size));
		if (!p->installed[0]) snprintf(status, sizeof(status), "%s", p->sha256[0] ? T(LN("Not installed")) : "-");
		else if (p->state == 2) snprintf(status, sizeof(status), "%s", T(LN("Damaged")));
		else if (p->sha256[0] && strcmp(p->installed, p->version)) snprintf(status, sizeof(status), "%s", T(LN("Update available")));
		else if (p->state == 1) snprintf(status, sizeof(status), "%s", T(LN("Installed, checked")));
		else snprintf(status, sizeof(status), "%s", T(LN("Installed")));
		it.mask = LVIF_TEXT;
		it.iSubItem = 1; it.pszText = p->installed[0] ? p->installed : "-";
		SendMessageA(List, LVM_SETITEMA, 0, (LPARAM) &it);
		it.iSubItem = 2; it.pszText = p->version[0] ? p->version : "-";
		SendMessageA(List, LVM_SETITEMA, 0, (LPARAM) &it);
		it.iSubItem = 3; it.pszText = size;
		SendMessageA(List, LVM_SETITEMA, 0, (LPARAM) &it);
		it.iSubItem = 4; it.pszText = status;
		SendMessageA(List, LVM_SETITEMA, 0, (LPARAM) &it);
		row++;
	}
	if (sel >= 0 && sel < row) {
		LVITEMA it;
		memset(&it, 0, sizeof(it));
		it.stateMask = it.state = LVIS_SELECTED | LVIS_FOCUSED;
		SendMessageA(List, LVM_SETITEMSTATE, sel, (LPARAM) &it);
	}
}

static void set_buttons(void)
{
	int i, busy = Busy != 0, sel = (int) SendMessageA(List, LVM_GETNEXTITEM, (WPARAM) -1, LVNI_SELECTED);
	pack *p = NULL;

	if (sel >= 0) {
		LVITEMA it;
		memset(&it, 0, sizeof(it));
		it.mask = LVIF_PARAM;
		it.iItem = sel;
		if (SendMessageA(List, LVM_GETITEMA, 0, (LPARAM) &it))
			p = &Packs[it.lParam];
	}
	EnableWindow(Buttons[0], !busy && p && p->sha256[0] && (!p->installed[0] || strcmp(p->installed, p->version)));
	EnableWindow(Buttons[1], !busy && p && p->installed[0]);
	EnableWindow(Buttons[2], !busy && p && p->installed[0]);
	EnableWindow(Buttons[3], !busy);
	EnableWindow(Update_button, !busy && Release_rc == 0 && Release.found);
	EnableWindow(Buttons[5], !busy && update_all_due());		// dark: all is up to date
	for (i = 0; i < 6; i++)
		InvalidateRect(Buttons[i], NULL, FALSE);
	{
		char text[300];
		program_text(text, sizeof(text));
		SetWindowTextA(Program, text);
	}
}

static unsigned __stdcall job_thread(void *arg)
{
	(void) arg;
	Last_error[0] = 0;
	if (Job_cmd == ID_REFRESH) {
		char err[sizeof(Last_error)];
		read_installed();
		Job_rc = load_manifest();
		read_installed();
		// the program: its own result, the message of the packs stays
		snprintf(err, sizeof(err), "%s", Last_error);
		program_check(Pre_arg, NULL);
		snprintf(Last_error, sizeof(Last_error), "%s", err);
	} else if (Job_cmd == ID_UPDATE)
		Job_rc = program_update();
	else if (Job_cmd == ID_UPDATE_ALL)
		Job_rc = update_all(Job_text, sizeof(Job_text), &Job_program_runs);
	else if (Job_cmd == ID_INSTALL)
		Job_rc = cmd_install(&Packs[Job_pack]);
	else if (Job_cmd == ID_REMOVE)
		Job_rc = cmd_remove(&Packs[Job_pack]);
	else if (Job_cmd == ID_REPAIR) {
		Job_rc = cmd_verify(&Packs[Job_pack], 1);
		if (Job_rc == EXIT_DAMAGED && Have_manifest) {
			Job_rc = cmd_install(&Packs[Job_pack]);
			if (Job_rc == 0)
				Packs[Job_pack].state = 1;
		} else if (Job_rc == EXIT_DAMAGED)
			snprintf(Last_error, sizeof(Last_error), "%s", T(LN("The pack is damaged, and the server cannot be reached to repair it.")));
	}
	PostMessageA(Main_wnd, WM_APP_DONE, 0, 0);
	return 0;
}

static void start_job(int cmd)
{
	int sel = (int) SendMessageA(List, LVM_GETNEXTITEM, (WPARAM) -1, LVNI_SELECTED);
	LVITEMA it;

	if (Busy)
		return;
	if (cmd == ID_UPDATE_ALL && !update_all_due())
		return;
	if (cmd == ID_UPDATE || (cmd == ID_UPDATE_ALL && Release_rc == 0 && Release.found)) {
		char q[600];
		if (!Release.found)
			return;
		snprintf(q, sizeof(q), T(LN("Download and install ASCENT-DTU %s (now %s)?\n\n"
			"The setup program of the release is checked (SHA-256) and then updates this installation in place. "
			"Your settings, saves, game files and downloaded packs stay.\n\n"
			"Save and close the game first: the setup program closes ASCENT-DTU and this window.")),
			Release.release.version, program_version());
		if (MessageBoxA(Main_wnd, q, T(LN("ASCENT-DTU Content")), MB_YESNO | MB_ICONQUESTION) != IDYES)
			return;
	} else if (cmd != ID_REFRESH && cmd != ID_UPDATE_ALL) {
		if (sel < 0)
			return;
		memset(&it, 0, sizeof(it));
		it.mask = LVIF_PARAM;
		it.iItem = sel;
		SendMessageA(List, LVM_GETITEMA, 0, (LPARAM) &it);
		Job_pack = (int) it.lParam;
		if (cmd == ID_REMOVE) {
			char q[300];
			snprintf(q, sizeof(q), T(LN("Remove %s?")), pack_title(&Packs[Job_pack]));
			if (MessageBoxA(Main_wnd, q, T(LN("ASCENT-DTU Content")), MB_YESNO | MB_ICONQUESTION) != IDYES)
				return;
		}
	}
	Job_cmd = cmd;
	Busy = 1;
	SendMessageA(Bar, PBM_SETPOS, 0, 0);
	if (cmd == ID_REFRESH)
		Release_rc = -1;
	SetWindowTextA(Status, cmd == ID_REFRESH ? T(LN("Asking the servers for the packs and the releases...")) : T(LN("Working...")));
	set_buttons();
	CloseHandle((HANDLE) _beginthreadex(NULL, 0, job_thread, NULL, 0, NULL));
}

static HWND make(const char *cls, const char *text, DWORD style, int id)
{
	HWND w = CreateWindowExA(0, cls, text, WS_CHILD | WS_VISIBLE | style, 0, 0, 10, 10, Main_wnd,
		(HMENU) (INT_PTR) id, GetModuleHandleA(NULL), NULL);
	SendMessageA(w, WM_SETFONT, (WPARAM) Font, TRUE);
	return w;
}

static void layout(void)
{
	RECT r;
	int dpi = 96, m, bh, bw, i, w, h;
	HMODULE u = GetModuleHandleA("user32.dll");
	UINT (WINAPI *get_dpi)(HWND) = u ? (UINT (WINAPI *)(HWND)) GetProcAddress(u, "GetDpiForWindow") : NULL;

	if (get_dpi)
		dpi = (int) get_dpi(Main_wnd);
	m = MulDiv(10, dpi, 96);
	bh = MulDiv(26, dpi, 96);
	bw = MulDiv(130, dpi, 96);		// room for "Comprobar / reparar"
	GetClientRect(Main_wnd, &r);
	w = r.right; h = r.bottom;
	// the program on top: its line and the button "Update program"
	MoveWindow(Program, m, m + bh / 5, w - 3 * m - bw * 3 / 2, bh, TRUE);
	MoveWindow(Update_button, w - m - bw * 3 / 2, m, bw * 3 / 2, bh, TRUE);
	MoveWindow(List, m, 2 * m + bh, w - 2 * m, h - 5 * m - 4 * bh, TRUE);
	MoveWindow(Status, m, h - 3 * m - 3 * bh + m / 2, w - 2 * m, bh, TRUE);
	MoveWindow(Bar, m, h - 2 * m - 2 * bh + m / 2, w - 2 * m, bh * 2 / 3, TRUE);
	// Install, Remove, Check / repair, Refresh on the left; Update all and
	// Close on the right
	for (i = 0; i < 4; i++)
		MoveWindow(Buttons[i], m + i * (bw + m), h - m - bh, bw, bh, TRUE);
	MoveWindow(Buttons[5], w - 2 * m - 2 * bw, h - m - bh, bw, bh, TRUE);
	MoveWindow(Buttons[4], w - m - bw, h - m - bh, bw, bh, TRUE);
	{
		int cw[5] = { 330, 75, 75, 75, 170 }, k, total = 0;
		for (k = 0; k < 5; k++) total += cw[k];
		for (k = 0; k < 5; k++)
			SendMessageA(List, LVM_SETCOLUMNWIDTH, k, MulDiv(cw[k], w - 2 * m - MulDiv(24, dpi, 96), total));
	}
}

static LRESULT CALLBACK wnd_proc(HWND w, UINT msg, WPARAM wp, LPARAM lp)
{
	switch (msg) {
	case WM_CREATE: {
		static const char *cols[5] = { LN("Pack"), LN("Installed"), LN("Available"), LN("Download"), LN("Status") };
		NONCLIENTMETRICSA ncm;
		int i;
		Main_wnd = w;
		memset(&ncm, 0, sizeof(ncm));
		ncm.cbSize = sizeof(ncm);
		SystemParametersInfoA(SPI_GETNONCLIENTMETRICS, sizeof(ncm), &ncm, 0);
		Font = CreateFontIndirectA(&ncm.lfMessageFont);
		List = make(WC_LISTVIEWA, "", LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS | WS_BORDER, ID_LIST);
		SendMessageA(List, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
		for (i = 0; i < 5; i++) {
			LVCOLUMNA c;
			memset(&c, 0, sizeof(c));
			c.mask = LVCF_TEXT | LVCF_WIDTH;
			c.pszText = (char *) T(cols[i]);
			c.cx = 100;
			SendMessageA(List, LVM_INSERTCOLUMNA, i, (LPARAM) &c);
		}
		Status = make("STATIC", "", SS_LEFTNOWORDWRAP | SS_ENDELLIPSIS, ID_STATUS);
		Bar = make(PROGRESS_CLASSA, "", 0, ID_BAR);
		SendMessageA(Bar, PBM_SETRANGE32, 0, 100);
		Buttons[0] = make("BUTTON", T(LN("&Install")), BS_PUSHBUTTON, ID_INSTALL);
		Buttons[1] = make("BUTTON", T(LN("&Remove")), BS_PUSHBUTTON, ID_REMOVE);
		Buttons[2] = make("BUTTON", T(LN("Check / re&pair")), BS_PUSHBUTTON, ID_REPAIR);
		Buttons[3] = make("BUTTON", T(LN("Re&fresh")), BS_PUSHBUTTON, ID_REFRESH);
		Buttons[4] = make("BUTTON", T(LN("Close")), BS_PUSHBUTTON, ID_CLOSE);
		Buttons[5] = make("BUTTON", T(LN("Update &all")), BS_PUSHBUTTON, ID_UPDATE_ALL);
		EnableWindow(Buttons[5], FALSE);
		Program = make("STATIC", "", SS_LEFTNOWORDWRAP | SS_ENDELLIPSIS, ID_PROGRAM);
		Update_button = make("BUTTON", T(LN("&Update program")), BS_PUSHBUTTON, ID_UPDATE);
		EnableWindow(Update_button, FALSE);
		layout();
		read_installed();
		fill_list();
		start_job(ID_REFRESH);
		return 0;
	}
	case WM_SIZE:
		layout();
		return 0;
	case WM_GETMINMAXINFO:
		((MINMAXINFO *) lp)->ptMinTrackSize.x = 900;
		((MINMAXINFO *) lp)->ptMinTrackSize.y = 400;
		return 0;
	case WM_NOTIFY:
		if (((NMHDR *) lp)->idFrom == ID_LIST && ((NMHDR *) lp)->code == LVN_ITEMCHANGED)
			set_buttons();
		return 0;
	case WM_COMMAND:
		switch (LOWORD(wp)) {
		case ID_INSTALL: case ID_REMOVE: case ID_REPAIR: case ID_REFRESH: case ID_UPDATE: case ID_UPDATE_ALL:
			start_job(LOWORD(wp));
			break;
		case ID_CLOSE:
			PostMessageA(w, WM_CLOSE, 0, 0);
			break;
		}
		return 0;
	case WM_APP_PROGRESS:
		SendMessageA(Bar, PBM_SETPOS, Progress_percent, 0);
		SetWindowTextA(Status, Progress_text);
		return 0;
	case WM_APP_DONE: {
		char text[1200];
		Busy = 0;
		if ((Job_cmd == ID_UPDATE && Job_rc == 0) || (Job_cmd == ID_UPDATE_ALL && Job_rc == 0 && Job_program_runs)) {
			// the setup program runs and replaces this program: close
			DestroyWindow(w);
			return 0;
		}
		if (Job_cmd == ID_UPDATE_ALL)
			snprintf(text, sizeof(text), "%s", Job_text);	// one message for the run
		else if (Job_cmd == ID_REFRESH && Job_rc)
			snprintf(text, sizeof(text), T(LN("The server cannot be reached: %s The installed packs can still be checked and removed.")), Last_error);
		else if (Job_rc)
			snprintf(text, sizeof(text), "%s", Last_error[0] ? Last_error : T(LN("The operation failed.")));
		else if (Job_cmd == ID_REPAIR)
			snprintf(text, sizeof(text), T(LN("%s: all files are good.")), pack_title(&Packs[Job_pack]));
		else if (Job_cmd == ID_REFRESH && update_all_due())
			snprintf(text, sizeof(text), "%s", T(LN("Select a pack to update, or click Update all.")));
		else if (Job_cmd == ID_REFRESH)
			snprintf(text, sizeof(text), "%s", T(LN("Everything is up to date.")));
		else
			snprintf(text, sizeof(text), "%s", T(LN("Done.")));
		SetWindowTextA(Status, text);
		SendMessageA(Bar, PBM_SETPOS, Job_rc ? 0 : 100, 0);
		fill_list();
		set_buttons();
		if (Job_rc && Job_cmd != ID_REFRESH)
			MessageBoxA(w, text, T(LN("ASCENT-DTU Content")), MB_OK | MB_ICONWARNING);
		return 0;
	}
	case WM_CLOSE:
		if (Busy && MessageBoxA(w, T(LN("A download or an installation is running. Stop it and close?")), T(LN("ASCENT-DTU Content")),
				MB_YESNO | MB_ICONQUESTION) != IDYES)
			return 0;
		DestroyWindow(w);
		return 0;
	case WM_DESTROY:
		PostQuitMessage(0);
		return 0;
	}
	return DefWindowProcA(w, msg, wp, lp);
}

static const char *ui_tr(const char *en)
{
	return T(en);
}

static int run_window(void)
{
	WNDCLASSEXA wc;
	INITCOMMONCONTROLSEX icc;
	MSG m;
	HWND w;
	int dpi = 96;
	HMODULE u = GetModuleHandleA("user32.dll");
	UINT (WINAPI *get_dpi)(void) = u ? (UINT (WINAPI *)(void)) GetProcAddress(u, "GetDpiForSystem") : NULL;

	Gui = 1;
	// The language: as the launcher (lc_ui_lang): Language= of ascent.cfg of
	// the player, else of default.cfg of the installation, else the language
	// of the setup program (SetupLanguage= of default.cfg).
	{
		wchar_t wa[MAX_PATH];
		char a[INST_PATH], user[INST_PATH], user_cfg[INST_PATH], inst_cfg[INST_PATH];
		user_cfg[0] = 0;
		if (SHGetFolderPathW(NULL, CSIDL_APPDATA, NULL, 0, wa) == S_OK
				&& WideCharToMultiByte(CP_UTF8, 0, wa, -1, a, sizeof(a), NULL, NULL)) {
			inst_join(user, sizeof(user), a, "ASCENT-DTU");
			inst_join(user_cfg, sizeof(user_cfg), user, "ascent.cfg");
		}
		inst_join(inst_cfg, sizeof(inst_cfg), Root, "default.cfg");
		Ui_lang = Lang_arg >= 0 ? Lang_arg : lc_ui_lang(inst_cfg, user_cfg[0] ? user_cfg : NULL);
		lc_catalogs_load();
		Upd_tr = ui_tr;
	}
	icc.dwSize = sizeof(icc);
	icc.dwICC = ICC_LISTVIEW_CLASSES | ICC_PROGRESS_CLASS | ICC_STANDARD_CLASSES;
	InitCommonControlsEx(&icc);
	memset(&wc, 0, sizeof(wc));
	wc.cbSize = sizeof(wc);
	wc.lpfnWndProc = wnd_proc;
	wc.hInstance = GetModuleHandleA(NULL);
	wc.hIcon = LoadIconA(wc.hInstance, MAKEINTRESOURCEA(1));
	wc.hCursor = LoadCursorA(NULL, (LPCSTR) IDC_ARROW);
	wc.hbrBackground = (HBRUSH) (COLOR_BTNFACE + 1);
	wc.lpszClassName = "AscentContent";
	RegisterClassExA(&wc);
	if (get_dpi)
		dpi = (int) get_dpi();
	w = CreateWindowExA(0, wc.lpszClassName, T(LN("ASCENT-DTU Content")), WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
		MulDiv(920, dpi, 96), MulDiv(460, dpi, 96), NULL, NULL, wc.hInstance, NULL);
	ShowWindow(w, SW_SHOWDEFAULT);		// the show state of the caller (STARTUPINFO)
	while (GetMessageA(&m, NULL, 0, 0) > 0) {
		if (!IsDialogMessageA(w, &m)) {
			TranslateMessage(&m);
			DispatchMessageA(&m);
		}
	}
	return 0;
}

// ---------------------------------------------------------------------

static void usage(void)
{
	out("Usage: ascent-content [--root DIR] [--url URL] [--releases URL] [--pre]\n"
		"       [list | download PACK FILE | install PACK... | remove PACK... | verify PACK... |\n"
		"       repair PACK... | update-check | update-program [--version V] [--no-launcher] |\n"
		"       update-all [--no-launcher]]\n"
		"Without a command the program opens its window.");
}

// update-check and update-program
static int cmd_program(const char *cmd, int argc, char **argv, int first)
{
	const char *want = NULL;
	int i, rc;

	for (i = first; i < argc; i++) {
		if (!strcmp(argv[i], "--version") && i + 1 < argc) want = argv[++i];
		else if (!strcmp(argv[i], "--no-launcher")) No_launcher = 1;
		else if (!strcmp(argv[i], "--pre")) Pre_arg = 1;
		else {
			usage();
			return EXIT_USAGE;
		}
	}
	if (want && !strcmp(cmd, "update-check")) {
		usage();
		return EXIT_USAGE;
	}
	out("INSTALLED %s", program_version());
	if ((rc = program_check(Pre_arg, want)) != 0)
		return rc;
	if (!Release.found) {
		if (want)
			return fail(EXIT_DOWNLOAD, LN("There is no release %s with a setup program for Windows."), want);
		out("NOUPDATE");
		return 0;
	}
	out("RELEASE %s %s %s %lld", Release.release.version, Release.release.page[0] ? Release.release.page : "-",
		Release.asset.name, (long long) Release.asset.size);
	if (!strcmp(cmd, "update-check"))
		return 0;
	return program_update();
}

int main(int argc, char **argv)
{
	const char *url = NULL, *cmd = NULL, *releases = NULL;
	int i, first = 0, rc = 0;

	// A program of the Windows subsystem has no console. The output goes
	// to the pipe of the setup program, or to the console of the caller.
	if (GetFileType(GetStdHandle(STD_OUTPUT_HANDLE)) == FILE_TYPE_UNKNOWN && AttachConsole(ATTACH_PARENT_PROCESS)) {
		freopen("CONOUT$", "w", stdout);
		freopen("CONOUT$", "w", stderr);
	}

	if (!GetModuleFileNameA(NULL, Root, sizeof(Root)))
		Root[0] = 0;
	if (strrchr(Root, '\\'))
		*strrchr(Root, '\\') = 0;
	for (i = 1; i < argc; i++) {
		if (!strcmp(argv[i], "--root") && i + 1 < argc) snprintf(Root, sizeof(Root), "%s", argv[++i]);
		else if (!strcmp(argv[i], "--url") && i + 1 < argc) url = argv[++i];
		else if (!strcmp(argv[i], "--releases") && i + 1 < argc) releases = argv[++i];
		else if (!strcmp(argv[i], "--pre")) Pre_arg = 1;
		else if (!strcmp(argv[i], "--lang") && i + 1 < argc && lc_lang_from_code(argv[i + 1]) >= 0)
			Lang_arg = lc_lang_from_code(argv[++i]);
		else if (argv[i][0] == '-' && argv[i][1] == '-') {
			usage();
			return EXIT_USAGE;
		} else {
			cmd = argv[i];
			first = i + 1;
			break;
		}
	}
	read_config(url);
	if (releases)
		snprintf(Releases_url, sizeof(Releases_url), "%s", releases);
	if (!cmd)
		return run_window();
	if (!strcmp(cmd, "update-check") || !strcmp(cmd, "update-program"))
		return cmd_program(cmd, argc, argv, first);
	if (!strcmp(cmd, "update-all")) {
		// the packs with an update, then the program (as the button)
		char result[1200];
		int runs;
		for (i = first; i < argc; i++) {
			if (!strcmp(argv[i], "--no-launcher")) No_launcher = 1;
			else if (!strcmp(argv[i], "--pre")) Pre_arg = 1;
			else {
				usage();
				return EXIT_USAGE;
			}
		}
		read_installed();
		if ((rc = load_manifest()) != 0)
			return rc;
		read_installed();
		if (program_check(Pre_arg, NULL) != 0)
			out("INFO the releases cannot be checked: only the packs");
		rc = update_all(result, sizeof(result), &runs);
		if (!runs)
			out(rc ? "ERROR: %s" : "INFO %s", result);
		return rc;
	}

	read_installed();
	if (!strcmp(cmd, "list")) {
		if ((rc = load_manifest()) != 0)
			out("INFO no manifest: the list has only the installed packs");
		read_installed();
		for (i = 0; i < N_packs; i++)
			out("PACK %s\tavailable=%s\tinstalled=%s\ttarget=%s\tsize=%lld\t%s", Packs[i].name,
				Packs[i].version[0] ? Packs[i].version : "-", Packs[i].installed[0] ? Packs[i].installed : "-",
				Packs[i].target, (long long) Packs[i].size, Packs[i].title);
		return rc;
	}
	if (!strcmp(cmd, "download")) {
		pack *p;
		if (first + 2 != argc) {
			usage();
			return EXIT_USAGE;
		}
		if ((rc = load_manifest()) != 0)
			return rc;
		if (!(p = find_pack(argv[first])) || !p->sha256[0])
			return fail(EXIT_NO_PACK, LN("The server has no pack %s."), argv[first]);
		return download_pack(p, argv[first + 1]);
	}
	if (first >= argc) {
		usage();
		return EXIT_USAGE;
	}
	if (!strcmp(cmd, "install") || !strcmp(cmd, "repair"))
		if ((rc = load_manifest()) != 0)
			return rc;
	for (i = first; i < argc && !rc; i++) {
		pack *p = find_pack(argv[i]);
		if (!p)
			return fail(EXIT_NO_PACK, LN("There is no pack %s."), argv[i]);
		if (!strcmp(cmd, "install")) rc = cmd_install(p);
		else if (!strcmp(cmd, "remove")) rc = cmd_remove(p);
		else if (!strcmp(cmd, "verify")) rc = cmd_verify(p, 0);
		else if (!strcmp(cmd, "repair")) rc = cmd_repair(p);
		else {
			usage();
			return EXIT_USAGE;
		}
	}
	return rc;
}
