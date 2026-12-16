// NP21W status bar: shows only devices that are actually present/configured.
// Uses a borderless owned popup window docked below the main window so that
// DirectDraw / Direct3D renderers cannot overwrite the GDI strip.

#include "compiler.h"
#include <wchar.h>
#include <string.h>
#include "statusbar.h"
#include "np2.h"
#include "pccore.h"
#include "iocore.h"
#include "scrnmng.h"
#include "winloc.h"
#include "fdd/sxsi.h"

#ifndef WS_EX_NOACTIVATE
#define WS_EX_NOACTIVATE	0x08000000L
#endif

#define SB_CLASS_NAME	L"NP2StatusBarWnd"
#define SB_TIMER_ID		1
#define SB_TIMER_MS		40
#define SB_HEIGHT		26
#define SB_LED_HOLD_MS	200

#define SB_FACE			RGB(192, 192, 192)
#define SB_WHITE		RGB(255, 255, 255)
#define SB_SHADE		RGB(128, 128, 128)
#define SB_DARK			RGB(64, 64, 64)
#define SB_BLACK		RGB(0, 0, 0)

enum {
	SB_LED_FDD = 0,
	SB_LED_HDD,
	SB_LED_CD,
	SB_LED_SCSI,
	SB_LED_NET,
	SB_LED_SND,
	SB_LED_COUNT
};

enum {
	SB_ICON_FDD = 0,
	SB_ICON_HDD,
	SB_ICON_CD,
	SB_ICON_SCSI,
	SB_ICON_NET,
	SB_ICON_SND,
	SB_ICON_COUNT
};

typedef struct {
	const wchar_t *label;
	int icon;
} SBITEM;

static const SBITEM g_items[SB_LED_COUNT] = {
	{ L"FDD",  SB_ICON_FDD  },
	{ L"HDD",  SB_ICON_HDD  },
	{ L"CD",   SB_ICON_CD   },
	{ L"SCSI", SB_ICON_SCSI },
	{ L"NET",  SB_ICON_NET  },
	{ L"SND",  SB_ICON_SND  }
};

// 16x16 Win98 SE icons from the SE98 icon theme (https://github.com/nestoris/Win98SE).
#include "statusbar_icons.inc"

static const UINT32 * const g_iconPixels[SB_ICON_COUNT] = {
	g_iconFdd, g_iconHdd, g_iconCd, g_iconScsi, g_iconNet, g_iconSnd
};

static HWND g_hSB = NULL;
static BOOL g_classRegistered = FALSE;
static BOOL g_resCreated = FALSE;
static BOOL g_visible = FALSE;

static HBITMAP g_hIcons[SB_ICON_COUNT];
static HDC g_hMemDC = NULL;
static HFONT g_hFont = NULL;
static BOOL g_ownFont = FALSE;
static HBRUSH g_brFace = NULL;
static HBRUSH g_brWhite = NULL;
static HBRUSH g_brShade = NULL;

static volatile LONG g_lastTick[SB_LED_COUNT];
static DWORD g_presentMask = 0;
static DWORD g_activeMask = 0;

static int g_posX = 0;
static int g_posY = 0;
static int g_posW = 0;

typedef HRESULT (WINAPI *PFN_DwmGetWindowAttribute)(HWND, DWORD, PVOID, DWORD);
static PFN_DwmGetWindowAttribute g_pDwmGetWindowAttribute = NULL;
static BOOL g_dwmTried = FALSE;

static void create_resources(void)
{
	int i;

	if (g_resCreated) {
		return;
	}

	g_brFace = CreateSolidBrush(SB_FACE);
	g_brWhite = CreateSolidBrush(SB_WHITE);
	g_brShade = CreateSolidBrush(SB_SHADE);

	g_hFont = CreateFontW(-11, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
		DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
		DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, L"MS Sans Serif");
	if (g_hFont != NULL) {
		g_ownFont = TRUE;
	}
	else {
		g_hFont = (HFONT)GetStockObject(DEFAULT_GUI_FONT);
		g_ownFont = FALSE;
	}

	HDC hdc = GetDC(NULL);
	g_hMemDC = CreateCompatibleDC(hdc);
	for (i = 0; i < SB_ICON_COUNT; i++) {
		BITMAPINFO bmi;
		void *bits = NULL;
		ZeroMemory(&bmi, sizeof(bmi));
		bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
		bmi.bmiHeader.biWidth = 16;
		bmi.bmiHeader.biHeight = -16;
		bmi.bmiHeader.biPlanes = 1;
		bmi.bmiHeader.biBitCount = 32;
		bmi.bmiHeader.biCompression = BI_RGB;
		g_hIcons[i] = CreateDIBSection(hdc, &bmi, DIB_RGB_COLORS, &bits, NULL, 0);
		if (g_hIcons[i] != NULL && bits != NULL) {
			memcpy(bits, g_iconPixels[i], 256 * sizeof(UINT32));
		}
	}
	ReleaseDC(NULL, hdc);
	g_resCreated = TRUE;
}

static void destroy_resources(void)
{
	int i;

	if (!g_resCreated) {
		return;
	}
	for (i = 0; i < SB_ICON_COUNT; i++) {
		if (g_hIcons[i] != NULL) {
			DeleteObject(g_hIcons[i]);
			g_hIcons[i] = NULL;
		}
	}
	if (g_hMemDC != NULL) {
		DeleteDC(g_hMemDC);
		g_hMemDC = NULL;
	}
	if (g_ownFont && g_hFont != NULL) {
		DeleteObject(g_hFont);
	}
	g_hFont = NULL;
	g_ownFont = FALSE;
	if (g_brFace != NULL) { DeleteObject(g_brFace); g_brFace = NULL; }
	if (g_brWhite != NULL) { DeleteObject(g_brWhite); g_brWhite = NULL; }
	if (g_brShade != NULL) { DeleteObject(g_brShade); g_brShade = NULL; }
	g_resCreated = FALSE;
}

static void fill_ellipse(HDC hdc, int left, int top, int right, int bottom, COLORREF col)
{
	HBRUSH br = CreateSolidBrush(col);
	HGDIOBJ oldBrush = SelectObject(hdc, br);
	HGDIOBJ oldPen = SelectObject(hdc, GetStockObject(NULL_PEN));
	Ellipse(hdc, left, top, right, bottom);
	SelectObject(hdc, oldPen);
	SelectObject(hdc, oldBrush);
	DeleteObject(br);
}

static void draw_led(HDC hdc, int x, int y, BOOL active)
{
	fill_ellipse(hdc, x, y, x + 10, y + 10, RGB(0, 0, 0));
	if (active) {
		fill_ellipse(hdc, x + 1, y + 1, x + 9, y + 9, RGB(160, 0, 0));
		fill_ellipse(hdc, x + 2, y + 2, x + 8, y + 8, RGB(255, 32, 32));
		fill_ellipse(hdc, x + 3, y + 3, x + 5, y + 5, RGB(255, 210, 180));
	}
	else {
		fill_ellipse(hdc, x + 1, y + 1, x + 9, y + 9, RGB(0, 96, 0));
		fill_ellipse(hdc, x + 2, y + 2, x + 8, y + 8, RGB(0, 168, 0));
		fill_ellipse(hdc, x + 3, y + 3, x + 5, y + 5, RGB(150, 255, 150));
	}
}

static void fill_rect_color(HDC hdc, int left, int top, int right, int bottom, HBRUSH brush)
{
	RECT r;
	r.left = left;
	r.top = top;
	r.right = right;
	r.bottom = bottom;
	FillRect(hdc, &r, brush);
}

static void paint_statusbar(HWND hwnd)
{
	PAINTSTRUCT ps;
	RECT rc;
	HDC hdc;
	int i;
	int x;
	BOOL first;
	int oldBkMode;
	COLORREF oldTextColor;
	HGDIOBJ oldFont;
	TEXTMETRICW tm;
	UINT32 present;
	UINT32 active;

	hdc = BeginPaint(hwnd, &ps);
	GetClientRect(hwnd, &rc);
	if (rc.right <= 0 || rc.bottom <= 0) {
		EndPaint(hwnd, &ps);
		return;
	}

	FillRect(hdc, &rc, g_brFace);
	// Win98 style raised 3D border.
	fill_rect_color(hdc, 0, 0, rc.right, 1, g_brWhite);
	fill_rect_color(hdc, 0, 0, 1, rc.bottom, g_brWhite);
	fill_rect_color(hdc, 0, rc.bottom - 1, rc.right, rc.bottom, g_brShade);
	fill_rect_color(hdc, rc.right - 1, 0, rc.right, rc.bottom, g_brShade);
	fill_rect_color(hdc, 1, rc.bottom - 2, rc.right - 1, rc.bottom - 1, g_brFace);
	fill_rect_color(hdc, rc.right - 2, 1, rc.right - 1, rc.bottom - 2, g_brFace);

	oldBkMode = SetBkMode(hdc, TRANSPARENT);
	oldTextColor = SetTextColor(hdc, RGB(0, 0, 0));
	oldFont = SelectObject(hdc, g_hFont);
	GetTextMetricsW(hdc, &tm);

	present = g_presentMask;
	active = g_activeMask;
	x = 7;
	first = TRUE;

	for (i = 0; i < SB_LED_COUNT; i++) {
		const SBITEM *item;
		SIZE sz;
		int itemW;
		int iconX;
		int textX;
		int textY;
		int ledY;
		int iconY;
		HGDIOBJ oldBmp;

		if ((present & (1u << i)) == 0) {
			continue;
		}
		item = &g_items[i];
		if (GetTextExtentPoint32W(hdc, item->label, (int)wcslen(item->label), &sz) == FALSE) {
			sz.cx = 0;
		}
		itemW = 10 + 4 + 16 + 4 + sz.cx;
		if (!first) {
			int sx = x - 7;
			fill_rect_color(hdc, sx, 5, sx + 1, rc.bottom - 5, g_brShade);
			fill_rect_color(hdc, sx + 1, 5, sx + 2, rc.bottom - 5, g_brWhite);
		}
		ledY = (rc.bottom - 10) / 2;
		iconX = x + 14;
		iconY = (rc.bottom - 16) / 2;
		draw_led(hdc, x, ledY, (active & (1u << i)) != 0);
		if (g_hMemDC != NULL && g_hIcons[item->icon] != NULL) {
			oldBmp = SelectObject(g_hMemDC, g_hIcons[item->icon]);
			BitBlt(hdc, iconX, iconY, 16, 16, g_hMemDC, 0, 0, SRCCOPY);
			SelectObject(g_hMemDC, oldBmp);
		}
		textX = iconX + 16 + 4;
		textY = (rc.bottom - tm.tmHeight) / 2 - 1;
		if (textY < 2) {
			textY = 2;
		}
		TextOutW(hdc, textX, textY, item->label, (int)wcslen(item->label));
		x += itemW + 12;
		first = FALSE;
	}

	SelectObject(hdc, oldFont);
	SetTextColor(hdc, oldTextColor);
	SetBkMode(hdc, oldBkMode);
	EndPaint(hwnd, &ps);
}

static BOOL get_visible_rect(HWND hwnd, RECT *rc)
{
	if (!g_dwmTried) {
		HMODULE hmod;
		g_dwmTried = TRUE;
		hmod = LoadLibraryW(L"dwmapi.dll");
		if (hmod != NULL) {
			g_pDwmGetWindowAttribute = (PFN_DwmGetWindowAttribute)GetProcAddress(
				hmod, "DwmGetWindowAttribute");
		}
	}
	if (g_pDwmGetWindowAttribute != NULL) {
		RECT r;
		// DWMWA_EXTENDED_FRAME_BOUNDS = 9
		if (SUCCEEDED(g_pDwmGetWindowAttribute(hwnd, 9, &r, sizeof(r)))) {
			*rc = r;
			return TRUE;
		}
	}
	return GetWindowRect(hwnd, rc);
}

static DWORD query_presence(void)
{
	DWORD mask = 0;
	int i;

	if (((np2cfg.fddequip | fdc.equip) & 0x0f) != 0) {
		mask |= (1u << SB_LED_FDD);
	}

	for (i = 0; i < 4; i++) {
		UINT8 devtype = sxsi_getdevtype((UINT8)i);
		if (devtype == SXSIDEV_HDD) {
			mask |= (1u << SB_LED_HDD);
		}
		else if (devtype == SXSIDEV_CDROM) {
			mask |= (1u << SB_LED_CD);
		}
	}

#if defined(SUPPORT_SCSI)
	for (i = 0; i < 4; i++) {
		if (sxsi_getdevtype((UINT8)(SXSIDRV_SCSI + i)) == SXSIDEV_HDD) {
			mask |= (1u << SB_LED_SCSI);
		}
	}
#endif

#if defined(SUPPORT_LGY98)
	if (np2cfg.uselgy98) {
		mask |= (1u << SB_LED_NET);
	}
#endif

	if (np2cfg.SOUND_SW != 0) {
		mask |= (1u << SB_LED_SND);
	}
	return mask;
}

static void update_window(void)
{
	BOOL show;
	RECT rc;

	if (g_hSB == NULL || g_hWndMain == NULL) {
		return;
	}
	if (!IsWindow(g_hWndMain)) {
		return;
	}

	show = (g_presentMask != 0) &&
		IsWindowVisible(g_hWndMain) &&
		!IsIconic(g_hWndMain) &&
		!scrnmng_isfullscreen();

	if (!show) {
		if (g_visible) {
			ShowWindow(g_hSB, SW_HIDE);
			g_visible = FALSE;
		}
		return;
	}

	if (!get_visible_rect(g_hWndMain, &rc)) {
		return;
	}
	{
		int w = rc.right - rc.left;
		int h = SB_HEIGHT;
		int x = rc.left;
		int y = rc.bottom;
		BOOL moved = FALSE;

		if (w < 16) {
			if (g_visible) {
				ShowWindow(g_hSB, SW_HIDE);
				g_visible = FALSE;
			}
			return;
		}
		if (!g_visible || x != g_posX || y != g_posY || w != g_posW) {
			UINT flags = SWP_NOZORDER | SWP_NOACTIVATE;
			if (!g_visible) {
				flags |= SWP_SHOWWINDOW;
			}
			SetWindowPos(g_hSB, NULL, x, y, w, h, flags);
			g_posX = x;
			g_posY = y;
			g_posW = w;
			if (!g_visible) {
				g_visible = TRUE;
			}
			moved = TRUE;
		}
		if (moved) {
			InvalidateRect(g_hSB, NULL, FALSE);
		}
	}
}

static void statusbar_tick(void)
{
	DWORD present;
	DWORD active;
	DWORD now;
	int i;

	if (g_hSB == NULL) {
		return;
	}
	now = GetTickCount();
	present = query_presence();
	active = 0;
	for (i = 0; i < SB_LED_COUNT; i++) {
		LONG t;
		if ((present & (1u << i)) == 0) {
			continue;
		}
		t = g_lastTick[i];
		if (t != 0) {
			LONG dt = (LONG)(now - (DWORD)t);
			if (dt >= 0 && dt < SB_LED_HOLD_MS) {
				active |= (1u << i);
			}
		}
	}
	if (present != g_presentMask || active != g_activeMask) {
		g_presentMask = present;
		g_activeMask = active;
		if (g_hSB != NULL) {
			InvalidateRect(g_hSB, NULL, FALSE);
		}
	}
	update_window();
}

static LRESULT CALLBACK StatusBarWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

static BOOL register_statusbar_class(void)
{
	WNDCLASSEXW wc;

	if (g_classRegistered) {
		return TRUE;
	}
	ZeroMemory(&wc, sizeof(wc));
	wc.cbSize = sizeof(wc);
	wc.style = CS_HREDRAW | CS_VREDRAW;
	wc.lpfnWndProc = StatusBarWndProc;
	wc.hInstance = GetModuleHandleW(NULL);
	wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
	wc.hbrBackground = NULL;
	wc.lpszClassName = SB_CLASS_NAME;
	if (RegisterClassExW(&wc) == 0) {
		if (GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
			return FALSE;
		}
	}
	g_classRegistered = TRUE;
	return TRUE;
}

static LRESULT CALLBACK StatusBarWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	switch (msg) {
		case WM_CREATE:
			g_hSB = hwnd;
			SetTimer(hwnd, SB_TIMER_ID, SB_TIMER_MS, NULL);
			return 0;

		case WM_DESTROY:
			KillTimer(hwnd, SB_TIMER_ID);
			if (g_hSB == hwnd) {
				g_hSB = NULL;
			}
			g_visible = FALSE;
			return 0;

		case WM_TIMER:
			if (wParam == SB_TIMER_ID) {
				statusbar_tick();
			}
			return 0;

		case WM_ERASEBKGND:
			return 1;

		case WM_PAINT:
			paint_statusbar(hwnd);
			return 0;

		case WM_MOUSEACTIVATE:
			return MA_NOACTIVATE;

		case WM_NCHITTEST:
			return HTTRANSPARENT;

		case WM_LBUTTONDOWN:
		case WM_LBUTTONUP:
		case WM_LBUTTONDBLCLK:
		case WM_RBUTTONDOWN:
		case WM_RBUTTONUP:
		case WM_MOUSEMOVE:
			return 0;
	}
	return DefWindowProcW(hwnd, msg, wParam, lParam);
}

void statusbar_initialize(void)
{
	if (!g_classRegistered) {
		register_statusbar_class();
	}
	if (!g_resCreated) {
		create_resources();
	}
}

void statusbar_create(void)
{
	int i;

	if (g_hSB != NULL) {
		return;
	}
	statusbar_initialize();
	if (!g_classRegistered || g_hWndMain == NULL) {
		return;
	}
	for (i = 0; i < SB_LED_COUNT; i++) {
		g_lastTick[i] = 0;
	}
	g_presentMask = 0;
	g_activeMask = 0;
	g_visible = FALSE;
	g_posX = 0;
	g_posY = 0;
	g_posW = 0;

	g_hSB = CreateWindowExW(
		WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
		SB_CLASS_NAME, L"", WS_POPUP,
		0, 0, 10, SB_HEIGHT,
		g_hWndMain, NULL, GetModuleHandleW(NULL), NULL);
	if (g_hSB != NULL) {
		winloc_DisableCornerRound(g_hSB);
		statusbar_tick();
	}
}

void statusbar_destroy(void)
{
	if (g_hSB != NULL) {
		DestroyWindow(g_hSB);
		g_hSB = NULL;
	}
	g_visible = FALSE;
	destroy_resources();
}

void statusbar_update(void)
{
	if (g_hSB != NULL) {
		statusbar_tick();
	}
}

static void flash_led(int dev)
{
	if (dev >= 0 && dev < SB_LED_COUNT) {
		InterlockedExchange(&g_lastTick[dev], (LONG)GetTickCount());
	}
}

void statusbar_fddaccess(UINT8 drv)
{
	if (drv < 4) {
		flash_led(SB_LED_FDD);
	}
}

void statusbar_hddaccess(UINT8 drv)
{
	int dev;
	if (drv & SXSIDRV_SCSI) {
		dev = SB_LED_SCSI;
	}
	else if (sxsi_getdevtype(drv) == SXSIDEV_CDROM) {
		dev = SB_LED_CD;
	}
	else {
		dev = SB_LED_HDD;
	}
	flash_led(dev);
}

void statusbar_netaccess(void)
{
	flash_led(SB_LED_NET);
}

void statusbar_soundaccess(void)
{
	flash_led(SB_LED_SND);
}
