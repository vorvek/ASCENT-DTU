/*
 * ascent-launcher: the launcher of ASCENT-DTU (new, not in the DOS game).
 * docs/install.md, "The launcher".
 *
 * Windows: a window with the installed version, the settings that a player
 * sets before play (the Improvements and Graphics settings of ascent.cfg,
 * from the one table of the settings, engine/main/dtuopts_table.h, and the
 * language), Play, and "Check for updates", which opens ascent-content (the
 * program update and the content packs). The shortcuts of the setup program
 * start it; ascent.exe still starts directly.
 *
 * At start, at most once a day (launcher.cfg in the folder of the user,
 * update.h), it asks for the newest release with "ascent-content
 * update-check" and shows a line when a newer release exists. The check
 * can be turned off in the window. Without the network it says nothing.
 *
 * Linux: no window (SDL3 has no controls, see docs/install.md). It makes
 * the same daily check with curl or wget, shows a message box (SDL3) when a
 * newer release exists, and starts the game. Options:
 *   --check            print the installed version and the newest release
 *   --update           download, check and install the newest release
 *                      (setup.sh --update), in a terminal
 *   --updates on|off   the check at start
 * The other arguments go to the game.
 *
 * Both: --userdir DIR (the folder of the player), --releases URL (another
 * list of releases, for the tests).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "inst.h"
#include "update.h"
#include "launcher_core.h"

// The texts of the launcher. LN marks them for tools/lang_extract.py; the
// Spanish texts are in engine/lang/es_port.catalog.
#define LN(s)	(s)
#include "dtuopts_table.h"	// DTU_MENU_*, DTU_OPT_GFX_FIRST_GPU

#ifndef ASCENT_PROGRAM_VERSION
#define ASCENT_PROGRAM_VERSION ""
#endif
static const char *program_version(void)
{
	return ASCENT_PROGRAM_VERSION[0] ? ASCENT_PROGRAM_VERSION : "dev";
}

extern const unsigned char Lang_port_es[];	// engine/lang/es_port.catalog (cmake/embed_text.cmake)

static char Install[INST_PATH];		// the folder of the launcher and the game
static char User[INST_PATH];		// the folder of the player
static char User_cfg[INST_PATH], Install_cfg[INST_PATH], State_path[INST_PATH], Ini[INST_PATH];
static char Releases_arg[1024];
static lc_settings S;
static upd_state St;
static int Changed;

#define T(s)	lc_tr(S.lang, s)

static void paths_done(void)
{
	inst_join(User_cfg, sizeof(User_cfg), User, "ascent.cfg");
	inst_join(Install_cfg, sizeof(Install_cfg), Install, "default.cfg");
	inst_join(State_path, sizeof(State_path), User, "launcher.cfg");
	inst_join(Ini, sizeof(Ini), Install, "content.ini");
}

// A newer release than the installed one is known (the last check)
static int notice_due(void)
{
	return St.latest[0] && upd_version_cmp(St.latest, program_version()) > 0
		&& strcmp(program_version(), "dev") != 0;
}

static void state_found(const char *version, const char *page)
{
	St.last = (int64_t) time(NULL);
	snprintf(St.latest, sizeof(St.latest), "%s", version ? version : "");
	snprintf(St.page, sizeof(St.page), "%s", page ? page : "");
	inst_mkdirs(User);
	upd_state_write(State_path, &St);
}

#ifdef _WIN32
// =====================================================================
// Windows

#include <windows.h>
#include <commctrl.h>
#include <shlobj.h>
#include <process.h>

static HWND Wnd, Version_text, Notice_text, Notice_button, Impr_box, Gfx_box, Lang_label, Lang_combo, Check_box;
static HWND Gfx_note, Buttons[3];
static HWND Opt_ctl[LC_MAX_OPTS], Opt_label[LC_MAX_OPTS];
static HFONT Font, Bold;
static int Dpi = 96;
#define WM_APP_CHECKED	(WM_APP + 1)

enum { ID_PLAY = 100, ID_CHECK, ID_CLOSE, ID_LANG, ID_AUTOCHECK, ID_NOTICE, ID_OPT = 200 };

static int px(int v) { return MulDiv(v, Dpi, 96); }

static void wide(const char *s, wchar_t *w, int n)
{
	if (!MultiByteToWideChar(CP_UTF8, 0, s, -1, w, n))
		w[0] = 0;
}

static void set_text(HWND h, const char *utf8)
{
	wchar_t w[1024];
	wide(utf8, w, 1024);
	SetWindowTextW(h, w);
}

static void message(const char *text, UINT type)
{
	wchar_t w[2048], t[64];
	wide(text, w, 2048);
	wide("ASCENT-DTU", t, 64);
	MessageBoxW(Wnd, w, t, type);
}

// Starts a program of the installation, not waiting. 1 if it started.
static int start(const char *exe, const char *args, HANDLE *out_pipe)
{
	char path[INST_PATH], line[3 * INST_PATH];
	wchar_t wline[3 * INST_PATH], wdir[INST_PATH];
	STARTUPINFOW si;
	PROCESS_INFORMATION pi;
	HANDLE rd = NULL, wr = NULL;
	BOOL ok;

	inst_join(path, sizeof(path), Install, exe);
	snprintf(line, sizeof(line), "\"%s\"%s%s", path, args && *args ? " " : "", args ? args : "");
	wide(line, wline, 3 * INST_PATH);
	wide(Install, wdir, INST_PATH);
	memset(&si, 0, sizeof(si));
	si.cb = sizeof(si);
	if (out_pipe) {
		SECURITY_ATTRIBUTES sa = { sizeof(sa), NULL, TRUE };
		if (!CreatePipe(&rd, &wr, &sa, 0))
			return 0;
		SetHandleInformation(rd, HANDLE_FLAG_INHERIT, 0);
		si.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
		si.wShowWindow = SW_HIDE;
		si.hStdOutput = wr;
		si.hStdError = wr;
		si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
	}
	ok = CreateProcessW(NULL, wline, NULL, NULL, out_pipe != NULL, out_pipe ? CREATE_NO_WINDOW : 0, NULL, wdir, &si, &pi);
	if (wr)
		CloseHandle(wr);
	if (!ok) {
		if (rd)
			CloseHandle(rd);
		return 0;
	}
	CloseHandle(pi.hThread);
	CloseHandle(pi.hProcess);
	if (out_pipe)
		*out_pipe = rd;
	return 1;
}

// ---------------------------------------------------------------------
// The check at start: "ascent-content update-check" in the background.
// A failure (no network) shows nothing.

static char Check_version[64], Check_page[512];
static volatile LONG Check_ok;

static unsigned __stdcall check_thread(void *arg)
{
	HANDLE rd;
	char args[1200], buf[8192], *line;
	DWORD got, n = 0;
	int ok = 0, found = 0;

	(void) arg;
	snprintf(args, sizeof(args), "update-check%s%s%s", Releases_arg[0] ? " --releases \"" : "", Releases_arg,
		Releases_arg[0] ? "\"" : "");
	if (start("ascent-content.exe", args, &rd)) {
		while (n < sizeof(buf) - 1 && ReadFile(rd, buf + n, sizeof(buf) - 1 - n, &got, NULL) && got)
			n += got;
		CloseHandle(rd);
		buf[n] = 0;
		for (line = strtok(buf, "\r\n"); line; line = strtok(NULL, "\r\n")) {
			if (!strcmp(line, "NOUPDATE"))
				ok = 1;
			else if (!strncmp(line, "RELEASE ", 8)) {
				char v[64], page[512];
				if (sscanf(line + 8, "%63s %511s", v, page) == 2) {
					snprintf(Check_version, sizeof(Check_version), "%s", v);
					snprintf(Check_page, sizeof(Check_page), "%s", strcmp(page, "-") ? page : "");
					ok = found = 1;
				}
			}
		}
	}
	Check_ok = ok ? (found ? 2 : 1) : 0;
	PostMessageA(Wnd, WM_APP_CHECKED, 0, 0);
	return 0;
}

// ---------------------------------------------------------------------
// The texts (again after a change of the language)

static void update_notice(void)
{
	char text[300];
	int show = notice_due();

	if (show) {
		snprintf(text, sizeof(text), T(LN("A new release of ASCENT-DTU is available: %s (installed: %s).")),
			St.latest, program_version());
		set_text(Notice_text, text);
	}
	ShowWindow(Notice_text, show ? SW_SHOW : SW_HIDE);
	ShowWindow(Notice_button, show ? SW_SHOW : SW_HIDE);
}

static void gpu_items(void)
{
	int i, k = 0, gpu = 1, g;

	g = lc_opt_index("GpuRenderer");
	if (g >= 0)
		gpu = S.value[g];
	for (i = 0; i < Lc_n_opts; i++)
		if (Lc_opts[i].key && Lc_opts[i].menu == DTU_MENU_GFX) {
			if (k >= DTU_OPT_GFX_FIRST_GPU) {
				EnableWindow(Opt_ctl[i], gpu);
				EnableWindow(Opt_label[i], gpu);
			}
			k++;
		}
	ShowWindow(Gfx_note, gpu ? SW_HIDE : SW_SHOW);
}

static void set_texts(void)
{
	char text[300];
	int i, j;

	if (!strcmp(program_version(), "dev"))
		snprintf(text, sizeof(text), "ASCENT-DTU  %s", T(LN("(development build)")));
	else {
		char v[100];
		snprintf(v, sizeof(v), T(LN("Version %s")), program_version());
		snprintf(text, sizeof(text), "ASCENT-DTU  %s", v);
	}
	set_text(Version_text, text);
	set_text(Impr_box, T(LN("Improvements")));
	set_text(Gfx_box, T(LN("Graphics")));
	set_text(Lang_label, T(LN("Language")));
	set_text(Check_box, T(LN("Check for updates at start (once a day)")));
	set_text(Buttons[0], T(LN("&Play")));
	set_text(Buttons[1], T(LN("Check for &updates")));
	set_text(Buttons[2], T(LN("&Close")));
	set_text(Notice_button, T(LN("&Update...")));
	snprintf(text, sizeof(text), "%s %s", T(LN("The software renderer")), T(LN("ignores these settings.")));
	set_text(Gfx_note, text);
	for (i = 0; i < Lc_n_opts; i++) {
		const lc_opt *o = &Lc_opts[i];
		if (!Opt_ctl[i] && !Opt_label[i])
			continue;
		if (o->menu == DTU_MENU_GFX && o->key) {	// a choice: the label and the names
			int sel = S.value[i] - o->min;
			set_text(Opt_label[i], T(o->text));
			SendMessageW(Opt_ctl[i], CB_RESETCONTENT, 0, 0);
			for (j = 0; j < lc_n_labels(o->labels) && j <= o->max - o->min; j++) {
				wchar_t w[100];
				wide(T(lc_label(o->labels, j)), w, 100);
				SendMessageW(Opt_ctl[i], CB_ADDSTRING, 0, (LPARAM) w);
			}
			SendMessageW(Opt_ctl[i], CB_SETCURSEL, sel, 0);
		} else if (o->key)
			set_text(Opt_ctl[i], T(o->text));
		else
			set_text(Opt_label[i], T(o->text));	// a heading
	}
	update_notice();
	gpu_items();
}

// ---------------------------------------------------------------------
// The window

static HWND make(const char *cls, DWORD style, int id, HFONT font)
{
	wchar_t wcls[64];
	HWND h;
	wide(cls, wcls, 64);
	h = CreateWindowExW(0, wcls, L"", WS_CHILD | WS_VISIBLE | style, 0, 0, 10, 10, Wnd, (HMENU) (INT_PTR) id,
		GetModuleHandleW(NULL), NULL);
	SendMessageW(h, WM_SETFONT, (WPARAM) font, TRUE);
	return h;
}

#define ROW		22		// the height of a line of Improvements (96 dpi)
#define GROW	27		// of a line of Graphics

static int N_impr_rows, N_gfx_rows;

static void create_controls(void)
{
	int i;

	Version_text = make("STATIC", SS_LEFT, 0, Bold);
	Notice_text = make("STATIC", SS_LEFT | SS_ENDELLIPSIS, 0, Font);
	Notice_button = make("BUTTON", BS_PUSHBUTTON, ID_NOTICE, Font);
	Impr_box = make("BUTTON", BS_GROUPBOX, 0, Bold);
	Gfx_box = make("BUTTON", BS_GROUPBOX, 0, Bold);
	for (i = 0; i < Lc_n_opts; i++) {
		const lc_opt *o = &Lc_opts[i];
		if (o->menu == DTU_MENU_IMPR) {
			if (o->key)
				Opt_ctl[i] = make("BUTTON", BS_AUTOCHECKBOX | WS_TABSTOP, ID_OPT + i, Font);
			else {
				Opt_label[i] = make("STATIC", SS_LEFT, 0, Bold);
				N_impr_rows++;			// the empty line above a heading
			}
			N_impr_rows++;
		} else if (o->menu == DTU_MENU_GFX && o->key) {
			Opt_label[i] = make("STATIC", SS_LEFT, 0, Font);
			Opt_ctl[i] = make("COMBOBOX", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, ID_OPT + i, Font);
			N_gfx_rows++;
		}
		if (o->key && o->menu == DTU_MENU_IMPR)
			SendMessageW(Opt_ctl[i], BM_SETCHECK, S.value[i] ? BST_CHECKED : BST_UNCHECKED, 0);
	}
	Gfx_note = make("STATIC", SS_LEFT, 0, Font);
	Lang_label = make("STATIC", SS_LEFT, 0, Font);
	Lang_combo = make("COMBOBOX", CBS_DROPDOWNLIST | WS_TABSTOP, ID_LANG, Font);
	SendMessageW(Lang_combo, CB_ADDSTRING, 0, (LPARAM) L"English");
	SendMessageW(Lang_combo, CB_ADDSTRING, 0, (LPARAM) L"Español");
	SendMessageW(Lang_combo, CB_SETCURSEL, S.lang, 0);
	Check_box = make("BUTTON", BS_AUTOCHECKBOX | WS_TABSTOP, ID_AUTOCHECK, Font);
	SendMessageW(Check_box, BM_SETCHECK, St.check ? BST_CHECKED : BST_UNCHECKED, 0);
	Buttons[0] = make("BUTTON", BS_DEFPUSHBUTTON | WS_TABSTOP, ID_PLAY, Font);
	Buttons[1] = make("BUTTON", BS_PUSHBUTTON | WS_TABSTOP, ID_CHECK, Font);
	Buttons[2] = make("BUTTON", BS_PUSHBUTTON | WS_TABSTOP, ID_CLOSE, Font);
}

// The size of the window for its content (96 dpi units)
static void content_size(int *w, int *h)
{
	int rows = N_impr_rows * ROW > N_gfx_rows * GROW + 40 ? N_impr_rows * ROW : N_gfx_rows * GROW + 40;
	*w = 780;
	*h = 12 + 26 + 30 + 28 + rows + 16 + 12 + 26 + 12 + 30 + 12;
}

static void layout(void)
{
	RECT r;
	int m = px(12), w, y, x, i, col, top, bw = px(150), bh = px(30), rows;

	GetClientRect(Wnd, &r);
	w = r.right;
	col = (w - 3 * m) / 2;
	y = m;
	MoveWindow(Version_text, m, y + px(4), w - 2 * m, px(22), TRUE);
	y += px(30);
	MoveWindow(Notice_text, m, y + px(5), w - 3 * m - px(110), px(20), TRUE);
	MoveWindow(Notice_button, w - m - px(110), y, px(110), px(26), TRUE);
	y += px(34);
	rows = N_impr_rows * ROW > N_gfx_rows * GROW + 40 ? N_impr_rows * ROW : N_gfx_rows * GROW + 40;
	MoveWindow(Impr_box, m, y, col, px(rows + 36), TRUE);
	MoveWindow(Gfx_box, 2 * m + col, y, col, px(rows + 36), TRUE);
	top = y + px(24);
	// Improvements
	y = top;
	for (i = 0; i < Lc_n_opts; i++) {
		const lc_opt *o = &Lc_opts[i];
		if (o->menu != DTU_MENU_IMPR)
			continue;
		if (!o->key) {
			y += px(ROW);
			MoveWindow(Opt_label[i], m + px(12), y + px(3), col - px(24), px(ROW - 2), TRUE);
		} else
			MoveWindow(Opt_ctl[i], m + px(12), y, col - px(24), px(ROW), TRUE);
		y += px(ROW);
	}
	// Graphics
	y = top;
	x = 2 * m + col + px(12);
	for (i = 0; i < Lc_n_opts; i++) {
		const lc_opt *o = &Lc_opts[i];
		if (o->menu != DTU_MENU_GFX || !o->key)
			continue;
		MoveWindow(Opt_label[i], x, y + px(4), col - px(24) - px(130), px(20), TRUE);
		MoveWindow(Opt_ctl[i], x + col - px(24) - px(124), y, px(124), px(200), TRUE);
		y += px(GROW);
	}
	MoveWindow(Gfx_note, x, y + px(8), col - px(24), px(36), TRUE);
	// the language and the check, then the buttons
	y = top - px(24) + px(rows + 36) + px(12);
	MoveWindow(Lang_label, m, y + px(4), px(80), px(20), TRUE);
	MoveWindow(Lang_combo, m + px(84), y, px(140), px(200), TRUE);
	MoveWindow(Check_box, 2 * m + col, y, col, px(24), TRUE);
	y = r.bottom - m - bh;
	MoveWindow(Buttons[0], m, y, bw, bh, TRUE);
	MoveWindow(Buttons[1], 2 * m + bw, y, px(190), bh, TRUE);
	MoveWindow(Buttons[2], w - m - px(110), y, px(110), bh, TRUE);
}

static void save_settings(void)
{
	char text[INST_PATH + 200];

	if (!Changed)
		return;
	inst_mkdirs(User);
	if (lc_settings_save(&S, User_cfg))
		Changed = 0;
	else {
		snprintf(text, sizeof(text), T(LN("The settings cannot be written to %s.")), User_cfg);
		message(text, MB_OK | MB_ICONWARNING);
	}
}

static void open_updater(void)
{
	char args[1200], text[INST_PATH + 100];

	save_settings();
	// the content window in the language of the launcher
	snprintf(args, sizeof(args), "--lang %s%s%s%s", lc_lang_code(S.lang), Releases_arg[0] ? " --releases \"" : "",
		Releases_arg, Releases_arg[0] ? "\"" : "");
	if (!start("ascent-content.exe", args, NULL)) {
		snprintf(text, sizeof(text), T(LN("Cannot start %s.")), "ascent-content.exe");
		message(text, MB_OK | MB_ICONWARNING);
	}
}

static void play(void)
{
	char text[INST_PATH + 100];

	save_settings();
	if (!start("ascent.exe", NULL, NULL)) {
		snprintf(text, sizeof(text), T(LN("Cannot start %s.")), "ascent.exe");
		message(text, MB_OK | MB_ICONERROR);
		return;
	}
	DestroyWindow(Wnd);
}

static LRESULT CALLBACK wnd_proc(HWND w, UINT msg, WPARAM wp, LPARAM lp)
{
	switch (msg) {
	case WM_CREATE: {
		NONCLIENTMETRICSW ncm;
		LOGFONTW lf;
		Wnd = w;
		memset(&ncm, 0, sizeof(ncm));
		ncm.cbSize = sizeof(ncm);
		SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, sizeof(ncm), &ncm, 0);
		lf = ncm.lfMessageFont;
		lf.lfHeight = -px(12);
		Font = CreateFontIndirectW(&lf);
		lf.lfWeight = FW_BOLD;
		Bold = CreateFontIndirectW(&lf);
		create_controls();
		set_texts();
		layout();
		return 0;
	}
	case WM_SIZE:
		layout();
		return 0;
	case WM_CTLCOLORSTATIC:
		// the line of a new release in the color of a link
		if ((HWND) lp == Notice_text) {
			SetTextColor((HDC) wp, RGB(0, 90, 180));
			SetBkMode((HDC) wp, TRANSPARENT);
			return (LRESULT) GetSysColorBrush(COLOR_BTNFACE);
		}
		break;
	case WM_COMMAND: {
		int id = LOWORD(wp);
		if (id >= ID_OPT && id < ID_OPT + Lc_n_opts) {
			int i = id - ID_OPT;
			if (Lc_opts[i].menu == DTU_MENU_IMPR && HIWORD(wp) == BN_CLICKED) {
				S.value[i] = SendMessageW(Opt_ctl[i], BM_GETCHECK, 0, 0) == BST_CHECKED;
				Changed = 1;
			} else if (Lc_opts[i].menu == DTU_MENU_GFX && HIWORD(wp) == CBN_SELCHANGE) {
				S.value[i] = Lc_opts[i].min + (int) SendMessageW(Opt_ctl[i], CB_GETCURSEL, 0, 0);
				Changed = 1;
				gpu_items();
			}
			return 0;
		}
		switch (id) {
		case ID_LANG:
			if (HIWORD(wp) == CBN_SELCHANGE) {
				S.lang = (int) SendMessageW(Lang_combo, CB_GETCURSEL, 0, 0) == 1 ? LC_LANG_ES : LC_LANG_EN;
				Changed = 1;
				set_texts();
				layout();
				InvalidateRect(w, NULL, TRUE);
			}
			break;
		case ID_AUTOCHECK:
			St.check = SendMessageW(Check_box, BM_GETCHECK, 0, 0) == BST_CHECKED;
			inst_mkdirs(User);
			upd_state_write(State_path, &St);
			break;
		case ID_PLAY:
			play();
			break;
		case ID_CHECK:
		case ID_NOTICE:
			open_updater();
			break;
		case ID_CLOSE:
			PostMessageW(w, WM_CLOSE, 0, 0);
			break;
		}
		return 0;
	}
	case WM_APP_CHECKED:
		if (Check_ok)
			state_found(Check_ok == 2 ? Check_version : "", Check_ok == 2 ? Check_page : "");
		update_notice();
		return 0;
	case WM_CLOSE:
		save_settings();
		DestroyWindow(w);
		return 0;
	case WM_DESTROY:
		PostQuitMessage(0);
		return 0;
	}
	return DefWindowProcW(w, msg, wp, lp);
}

static void user_dir_default(void)
{
	wchar_t w[MAX_PATH];
	char a[INST_PATH];

	if (SHGetFolderPathW(NULL, CSIDL_APPDATA, NULL, 0, w) == S_OK
			&& WideCharToMultiByte(CP_UTF8, 0, w, -1, a, sizeof(a), NULL, NULL))
		inst_join(User, sizeof(User), a, "ASCENT-DTU");
}

int WINAPI WinMain(HINSTANCE inst, HINSTANCE prev, LPSTR cmdline, int show)
{
	WNDCLASSEXW wc;
	INITCOMMONCONTROLSEX icc;
	MSG m;
	RECT r;
	int argc, i, cw, ch;
	wchar_t **wargv = CommandLineToArgvW(GetCommandLineW(), &argc);
	wchar_t wexe[INST_PATH];
	HMODULE u = GetModuleHandleA("user32.dll");
	UINT (WINAPI *get_dpi)(void) = u ? (UINT (WINAPI *)(void)) GetProcAddress(u, "GetDpiForSystem") : NULL;

	(void) prev; (void) cmdline; (void) show;
	if (GetModuleFileNameW(NULL, wexe, INST_PATH))
		WideCharToMultiByte(CP_UTF8, 0, wexe, -1, Install, sizeof(Install), NULL, NULL);
	if (strrchr(Install, '\\'))
		*strrchr(Install, '\\') = 0;
	user_dir_default();
	for (i = 1; wargv && i < argc; i++) {
		char a[INST_PATH], b[1024] = "";
		WideCharToMultiByte(CP_UTF8, 0, wargv[i], -1, a, sizeof(a), NULL, NULL);
		if (i + 1 < argc)
			WideCharToMultiByte(CP_UTF8, 0, wargv[i + 1], -1, b, sizeof(b), NULL, NULL);
		if (!strcmp(a, "--userdir") && b[0]) { snprintf(User, sizeof(User), "%s", b); i++; }
		else if (!strcmp(a, "--releases") && b[0]) { snprintf(Releases_arg, sizeof(Releases_arg), "%s", b); i++; }
	}
	paths_done();
	lc_catalog_load((const char *) Lang_port_es);
	lc_settings_load(&S, Install_cfg, User_cfg);
	upd_state_read(State_path, &St);

	icc.dwSize = sizeof(icc);
	icc.dwICC = ICC_STANDARD_CLASSES;
	InitCommonControlsEx(&icc);
	if (get_dpi)
		Dpi = (int) get_dpi();
	memset(&wc, 0, sizeof(wc));
	wc.cbSize = sizeof(wc);
	wc.lpfnWndProc = wnd_proc;
	wc.hInstance = inst;
	wc.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(1));
	wc.hCursor = LoadCursorW(NULL, (LPCWSTR) IDC_ARROW);
	wc.hbrBackground = (HBRUSH) (COLOR_BTNFACE + 1);
	wc.lpszClassName = L"AscentLauncher";
	RegisterClassExW(&wc);
	// the size of the window for its content (the rows of the table)
	for (i = 0; i < Lc_n_opts; i++)
		if (Lc_opts[i].menu == DTU_MENU_IMPR)
			N_impr_rows += Lc_opts[i].key ? 1 : 2;
		else if (Lc_opts[i].menu == DTU_MENU_GFX && Lc_opts[i].key)
			N_gfx_rows++;
	content_size(&cw, &ch);
	r.left = r.top = 0;
	r.right = px(cw);
	r.bottom = px(ch);
	AdjustWindowRect(&r, WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX, FALSE);
	N_impr_rows = N_gfx_rows = 0;		// counted again by create_controls
	CreateWindowExW(0, wc.lpszClassName, L"ASCENT-DTU", WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
		CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top, NULL, NULL, inst, NULL);
	ShowWindow(Wnd, SW_SHOWDEFAULT);
	// the check at start: at most once a day, not for a development build
	if (upd_check_due(&St, (int64_t) time(NULL)) && strcmp(program_version(), "dev") != 0)
		CloseHandle((HANDLE) _beginthreadex(NULL, 0, check_thread, NULL, 0, NULL));
	while (GetMessageW(&m, NULL, 0, 0) > 0) {
		if (!IsDialogMessageW(Wnd, &m)) {
			TranslateMessage(&m);
			DispatchMessageW(&m);
		}
	}
	return 0;
}

#else
// =====================================================================
// Linux and the other systems: the check, a message box, then the game

#include <unistd.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <SDL3/SDL.h>

static char User_agent[128] = "ASCENT-Setup/1.0";

// Runs argv (no shell) and keeps its output in memory. 1 if it ended with
// status 0.
static int run_capture(char *const argv[], char **out, size_t *len)
{
	int fd[2], st = 0;
	pid_t pid;
	size_t n = 0, max = 0;
	char *buf = NULL;

	*out = NULL;
	*len = 0;
	if (pipe(fd) != 0)
		return 0;
	pid = fork();
	if (pid < 0)
		return close(fd[0]), close(fd[1]), 0;
	if (pid == 0) {
		int nul = open("/dev/null", O_WRONLY);
		dup2(fd[1], 1);
		if (nul >= 0)
			dup2(nul, 2);
		close(fd[0]);
		close(fd[1]);
		execvp(argv[0], argv);
		_exit(127);
	}
	close(fd[1]);
	for (;;) {
		ssize_t got;
		if (n + 4097 > max) {
			char *m = realloc(buf, max = max ? max * 2 : 65536);
			if (!m)
				break;
			buf = m;
		}
		got = read(fd[0], buf + n, max - n - 1);
		if (got <= 0)
			break;
		n += (size_t) got;
	}
	close(fd[0]);
	waitpid(pid, &st, 0);
	if (buf)
		buf[n] = 0;
	*out = buf;
	*len = n;
	return WIFEXITED(st) && WEXITSTATUS(st) == 0;
}

static int have(const char *prog)
{
	char *out;
	size_t len;
	char *argv[] = { "sh", "-c", NULL, NULL };
	char cmd[100];
	int ok;
	snprintf(cmd, sizeof(cmd), "command -v %s", prog);
	argv[2] = cmd;
	ok = run_capture(argv, &out, &len);
	free(out);
	return ok;
}

// GET with curl (else wget): HTTPS only (http to 127.0.0.1 for the tests),
// the redirects too. to: a file, or NULL for the memory.
static int fetch(const char *url, int api, const char *to, char **out, size_t *len)
{
	char *argv[24], *mem = NULL;
	size_t n = 0;
	int a = 0, ok, https = !strncmp(url, "https://", 8);

	if (!upd_url_ok(url))
		return 0;
	if (have("curl")) {
		argv[a++] = "curl"; argv[a++] = "-fsSL"; argv[a++] = "--max-time"; argv[a++] = to ? "600" : "20";
		if (https) { argv[a++] = "--proto"; argv[a++] = "=https"; argv[a++] = "--proto-redir"; argv[a++] = "=https"; }
		argv[a++] = "-A"; argv[a++] = User_agent;
		if (api) { argv[a++] = "-H"; argv[a++] = "Accept: application/vnd.github+json"; }
		if (to) { argv[a++] = "-o"; argv[a++] = (char *) to; }
	} else if (have("wget")) {
		argv[a++] = "wget"; argv[a++] = "-q"; argv[a++] = "-T"; argv[a++] = "20";
		if (https) argv[a++] = "--https-only";
		argv[a++] = "-U"; argv[a++] = User_agent;
		if (api) argv[a++] = "--header=Accept: application/vnd.github+json";
		argv[a++] = "-O"; argv[a++] = to ? (char *) to : "-";
	} else
		return 0;
	argv[a++] = (char *) url;
	argv[a] = NULL;
	ok = run_capture(argv, &mem, &n);
	if (out) {
		*out = mem;
		*len = n;
	} else
		free(mem);
	return ok;
}

static int io_mem(void *ctx, const char *url, char **out, size_t *len)
{
	(void) ctx;
	return fetch(url, 1, NULL, out, len) && *out;
}

static int io_file(void *ctx, const char *url, const char *path)
{
	(void) ctx;
	printf("%s %s\n", T(LN("Downloading")), url);
	return fetch(url, 0, path, NULL, NULL);
}

// The update: unpack the checked tarball and run its setup.sh --update on
// this installation (it asks no question that has an answer already).
static int io_run(void *ctx, const char *path, const char *args)
{
	const upd_result *r = ctx;
	char dir[INST_PATH], top[INST_PATH], setup[INST_PATH], name[200];
	char *argv[8], *out;
	size_t len;
	int ok;

	(void) args;
	snprintf(dir, sizeof(dir), "%s.d", path);
	inst_remove_tree(dir);
	inst_mkdirs(dir);
	argv[0] = "tar"; argv[1] = "-xzf"; argv[2] = (char *) path; argv[3] = "-C"; argv[4] = dir; argv[5] = NULL;
	ok = run_capture(argv, &out, &len);
	free(out);
	if (!ok)
		return 0;
	snprintf(name, sizeof(name), "ascent-dtu-%s-linux-x86_64", r->release.version);
	inst_join(top, sizeof(top), dir, name);
	inst_join(setup, sizeof(setup), top, "setup.sh");
	fflush(stdout);
	{
		pid_t pid = fork();
		int st = 0;
		if (pid == 0) {
			execl("/bin/sh", "sh", setup, "--update", "--prefix", Install, (char *) NULL);
			_exit(127);
		}
		if (pid < 0)
			return 0;
		waitpid(pid, &st, 0);
		return WIFEXITED(st) && WEXITSTATUS(st) == 0;
	}
}

static int do_check(upd_result *res, int pre)
{
	char url[1024] = "";
	upd_io io = { NULL, io_mem, io_file, io_run };

	if (Releases_arg[0])
		snprintf(url, sizeof(url), "%s", Releases_arg);
	else
		lc_ini_get(Ini, "update", "releases_url", url, sizeof(url));
	io.ctx = res;
	return upd_check(&io, url, program_version(), UPD_LINUX, pre || upd_version_is_pre(program_version()), NULL, res);
}

static void notice_box(void)
{
	char text[1200], v[300];
	const SDL_MessageBoxButtonData buttons[] = {
		{ SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT | SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, 0, T(LN("Play")) },
		{ 0, 1, T(LN("Release page")) },
		{ 0, 2, T(LN("Do not check again")) },
	};
	SDL_MessageBoxData box;
	int hit = 0;

	snprintf(v, sizeof(v), T(LN("A new release of ASCENT-DTU is available: %s (installed: %s).")), St.latest, program_version());
	snprintf(text, sizeof(text), "%s\n\n%s", v,
		T(LN("To update, run \"ascent-dtu --update\" in a terminal, or download the Linux release from the release page, unpack it and run \"./setup.sh --update\".")));
	memset(&box, 0, sizeof(box));
	box.flags = SDL_MESSAGEBOX_INFORMATION;
	box.title = "ASCENT-DTU";
	box.message = text;
	box.numbuttons = 3;
	box.buttons = buttons;
	if (!SDL_ShowMessageBox(&box, &hit))
		return;
	if (hit == 1)
		SDL_OpenURL(St.page[0] ? St.page : "https://github.com/vorvek/ASCENT-DTU/releases");
	else if (hit == 2) {
		St.check = 0;
		upd_state_write(State_path, &St);
	}
}

// The messages of update.c in the language of the launcher
static const char *upd_text(const char *en)
{
	return T(en);
}

int main(int argc, char **argv)
{
	char exe[INST_PATH], game[INST_PATH], **gargv;
	ssize_t n = readlink("/proc/self/exe", exe, sizeof(exe) - 1);
	int i, g = 0, check = 0, update = 0, pre = 0;
	const char *updates = NULL, *home = getenv("HOME"), *xdg = getenv("XDG_DATA_HOME");
	upd_result res;

	if (n <= 0)
		return 1;
	exe[n] = 0;
	snprintf(Install, sizeof(Install), "%s", exe);
	if (strrchr(Install, '/'))
		*strrchr(Install, '/') = 0;
	if (xdg && *xdg)
		inst_join(User, sizeof(User), xdg, "ASCENT-DTU");
	else {
		char d[INST_PATH];
		inst_join(d, sizeof(d), home ? home : ".", ".local/share");
		inst_join(User, sizeof(User), d, "ASCENT-DTU");
	}
	gargv = calloc(argc + 2, sizeof(*gargv));
	inst_join(game, sizeof(game), Install, "ascent");
	gargv[g++] = game;
	for (i = 1; i < argc; i++) {
		if (!strcmp(argv[i], "--check")) check = 1;
		else if (!strcmp(argv[i], "--update")) update = 1;
		else if (!strcmp(argv[i], "--pre")) pre = 1;
		else if (!strcmp(argv[i], "--updates") && i + 1 < argc) updates = argv[++i];
		else if (!strcmp(argv[i], "--releases") && i + 1 < argc) snprintf(Releases_arg, sizeof(Releases_arg), "%s", argv[++i]);
		else if (!strcmp(argv[i], "--userdir") && i + 1 < argc) snprintf(User, sizeof(User), "%s", argv[++i]);
		else gargv[g++] = argv[i];
	}
	gargv[g] = NULL;
	paths_done();
	lc_ini_get(Ini, "content", "user_agent", User_agent, sizeof(User_agent));
	lc_catalog_load((const char *) Lang_port_es);
	lc_settings_load(&S, Install_cfg, User_cfg);
	upd_state_read(State_path, &St);
	Upd_tr = upd_text;

	if (updates) {
		St.check = !strcmp(updates, "on");
		inst_mkdirs(User);
		upd_state_write(State_path, &St);
		printf("%s\n", St.check ? T(LN("The check for updates at start is on.")) : T(LN("The check for updates at start is off.")));
		return 0;
	}
	if (check || update) {
		printf("%s %s\n", T(LN("Installed:")), program_version());
		if (do_check(&res, pre) != 0) {
			printf("%s\n", res.error);
			return 2;
		}
		state_found(res.found ? res.release.version : "", res.found ? res.release.page : "");
		if (!res.found) {
			printf("%s\n", T(LN("This is the newest release.")));
			return 0;
		}
		printf("%s %s  %s\n", T(LN("New release:")), res.release.version, res.release.page);
		if (update) {
			char dir[INST_PATH], path[INST_PATH], err[600];
			upd_io io = { &res, io_mem, io_file, io_run };
			const char *tmp = getenv("TMPDIR");
			int rc;
			inst_join(dir, sizeof(dir), tmp && *tmp ? tmp : "/tmp", "ascent-dtu-update");
			inst_remove_tree(dir);
			inst_mkdirs(dir);
			inst_join(path, sizeof(path), dir, res.asset.name);
			rc = upd_install(&io, &res, path, "", err, sizeof(err));
			inst_remove_tree(dir);
			if (rc) {
				printf("%s\n", err);
				return rc;
			}
		}
		return 0;
	}
	// the check at start: at most once a day; without the network nothing
	if (upd_check_due(&St, (int64_t) time(NULL)) && strcmp(program_version(), "dev") != 0) {
		if (do_check(&res, pre) == 0) {
			state_found(res.found ? res.release.version : "", res.found ? res.release.page : "");
			if (notice_due())
				notice_box();
		}
	}
	// the game in the folder of the player (the screenshots go there)
	inst_mkdirs(User);
	if (chdir(User) != 0)
		return 1;
	execv(game, gargv);
	fprintf(stderr, "Cannot start %s\n", game);
	return 1;
}
#endif
