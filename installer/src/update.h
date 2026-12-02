/*
 * ASCENT: the program update (new, not in the DOS game). docs/install.md,
 * "Program updates".
 *
 * The releases come from the GitHub releases API of the repository
 * (releases_url in content.ini): a JSON array of releases, each with
 * tag_name, draft, prerelease, html_url and the assets (name,
 * browser_download_url, size, digest "sha256:<hex>"). The update takes
 * the newest release that is newer than the installed version, downloads
 * the file of the platform (the Windows setup program), checks its size
 * and its SHA-256 against the values of the release, and only then runs it.
 *
 * The code here has no network and no window: ascent-content (WinHTTP),
 * ascent-launcher and the test (test_update.c, local files) give the
 * functions that fetch and run (upd_io).
 */
#ifndef UPDATE_H
#define UPDATE_H

#include <stdint.h>
#include <stddef.h>

// ---------------------------------------------------------------------
// Versions: "1.0", "1.0.1", "1.0-rc1", "v1.0-rc2" (a "v" in front is
// ignored). The order: the numbers first (a missing number is 0, so 1.0
// equals 1.0.0), then a pre-release is older than the release with the same
// numbers: 1.0-alpha1 < 1.0-beta1 < 1.0-rc1 < 1.0-rc2 < 1.0 < 1.0.1 < 1.1-rc1
// < 1.1. A pre-release is "alpha", "beta" or "rc" with an optional number
// (no number is 0), after "-" or ".". Anything else is not a version.

typedef struct {
	int num[4];		// major, minor, patch, build
	int pre;		// 0 alpha, 1 beta, 2 rc, 3 a release (no suffix)
	int pre_num;
} upd_version;

int upd_version_parse(const char *s, upd_version *v);	// 1 if valid
// <0 if a is older than b, 0 if equal, >0 if newer. A text that is not a
// version is older than every version (and equal to another such text).
int upd_version_cmp(const char *a, const char *b);
int upd_version_is_pre(const char *s);					// 1 for "1.0-rc1"

// ---------------------------------------------------------------------
// Releases

#define UPD_MAX_ASSETS	16
#define UPD_MAX_RELEASES	30

typedef struct {
	char name[128];
	char url[1024];		// browser_download_url
	char sha256[65];	// from digest "sha256:<hex>", lower case; "" if none
	int64_t size;
} upd_asset;

typedef struct {
	char tag[64];		// tag_name
	char version[64];	// the tag without a "v" in front
	char page[512];		// html_url
	char published[32];	// published_at
	int draft, prerelease;
	int n_assets;
	upd_asset assets[UPD_MAX_ASSETS];
} upd_release;

// Parses the JSON of GET /repos/OWNER/REPO/releases (an array). Returns the
// number of releases (at most max), or -1 if the text is not that JSON.
int upd_parse_releases(const char *json, upd_release *out, int max);

#define UPD_WINDOWS	0
#define UPD_LINUX	1

// The file of a release for a platform: "ascent-dtu-setup-<version>.exe"
// (Windows) or "ascent-dtu-<version>-linux-x86_64.tar.gz" (Linux), with the
// version of the release. NULL if the release has none.
const upd_asset *upd_asset_for(const upd_release *r, int platform);

// The release to offer: not a draft, with a valid version, with the file of
// the platform, newer than installed. A pre-release (the version or the flag
// of GitHub) only when pre is 1. want: a version that the user asked for
// (also an older one, a downgrade), or NULL. NULL if there is none.
const upd_release *upd_pick(const upd_release *r, int n, const char *installed, int platform, int pre,
	const char *want);

// The address may be used: https://, or http:// to 127.0.0.1 or localhost
// (the tests). 1 if it may.
int upd_url_ok(const char *url);

// "Update all" of the content window: the packs to update, in the order of
// the list. A pack is updated when it is installed (installed[i] not ""),
// listed (not the patch of the setup program), the server has it (has_sha)
// and its version there differs from the installed one (the status "Update
// available"). A pack that is not installed is never installed. out gets
// the indices; returns their number. The program comes after the packs (the
// caller), because its setup program closes the window.
int upd_update_all_packs(int n, const char *const *installed, const char *const *available, const int *has_sha,
	const int *listed, int *out);

// ---------------------------------------------------------------------
// The flow, with the functions of the caller

typedef struct {
	void *ctx;
	// GET url into memory (a text that ends with a 0 byte; free() it).
	// 1 if successful.
	int (*fetch_mem)(void *ctx, const char *url, char **out, size_t *len);
	// GET url into the file path. 1 if successful.
	int (*fetch_file)(void *ctx, const char *url, const char *path);
	// Run the program path with the arguments (a command line); do not wait.
	// 1 if it started.
	int (*run)(void *ctx, const char *path, const char *args);
} upd_io;

typedef struct {
	upd_release release;	// the release found
	upd_asset asset;		// its file of the platform
	int found;
	char error[512];
} upd_result;

// Asks releases_url and fills res. Returns 0 (res->found tells if a release
// is newer), or 2 when the releases cannot be read (res->error says why).
int upd_check(const upd_io *io, const char *releases_url, const char *installed, int platform, int pre,
	const char *want, upd_result *res);

// Downloads the file of res to path (path.part first), checks its size and
// its SHA-256 against the release, and runs it with args. A file that fails
// the check is deleted and never runs. Returns 0 if it runs; 2 download
// failed, 3 no SHA-256 in the release or an address that is not https, 4
// the check failed, 5 the program cannot start. err gets the message.
int upd_install(const upd_io *io, const upd_result *res, const char *path, const char *args,
	char *err, int err_size);

// The language of the messages of upd_check and upd_install: NULL (the
// default) for English, else a function that gives the text in the language
// of the window (the formats keep their %-fields in the same order).
extern const char *(*Upd_tr)(const char *en);

// ---------------------------------------------------------------------
// The state of the check (launcher.cfg in the folder of the user):
// "CheckUpdates=1", "LastCheck=<seconds since 1970>", "Latest=<version>",
// "LatestPage=<url>".

typedef struct {
	int check;			// 1: check at start, at most once a day
	int64_t last;		// the time of the last check
	char latest[64];	// the newest release that the last check found, or ""
	char page[512];
} upd_state;

void upd_state_read(const char *path, upd_state *s);	// defaults if no file
int upd_state_write(const char *path, const upd_state *s);	// 1 if written
// 1 if the check at start is due: on, and a day since the last check (or a
// last check in the future, a clock that went back).
int upd_check_due(const upd_state *s, int64_t now);

#endif
