// Copyright (C) 2026 ZoneDev. All rights reserved. For internal use by the ZoneDev team only; do not redistribute outside of it.
// zoneui.cpp: the zoneui window. API and usage in zoneui.h and README.md.
//
// Drawing: everything in an off-screen bitmap (double buffer), copied in WM_PAINT. Text in GDI
// (ClearType, embedded fonts); rounded corners, symbol, icons and sparkline in GDI+ with
// antialias. The measurements and colors come from the approved mockup (Obsidian, 1280x800).

#include <windows.h>
#include <windowsx.h>
#include <objidl.h>
#include <gdiplus.h>
#include <wchar.h>
#include <math.h>
#include <string>
#include <vector>
#include <deque>
#include <set>

#include "zoneui.h"
#include "zoneui_res.h"

#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "ole32.lib")		// CreateStreamOnHGlobal (symbol as image)

#ifndef WM_MOUSEHWHEEL
#define WM_MOUSEHWHEEL		0x020E
#endif
#ifndef WM_NCXBUTTONDBLCLK
#define WM_NCXBUTTONDBLCLK	0x00AD
#endif
#ifndef WM_UNINITMENUPOPUP
#define WM_UNINITMENUPOPUP	0x0125
#endif

namespace {

//----------------------------------------------------------------------------
// Theme and texts (whole process; see ZuiTheme and ZuiStrings in zoneui.h)
//----------------------------------------------------------------------------

inline COLORREF Hex(unsigned v) { return RGB((v >> 16) & 0xFF, (v >> 8) & 0xFF, v & 0xFF); }

// The polygons of the ZoneDev symbol: 4 slanted parallelograms, measured on
// logo_ZoneDev_PRINCIPAL.png (385 x 506 px box).
const float SYMBOL_W = 385.0f, SYMBOL_H = 506.0f;
const float SYMBOL_PTS[4][8] = {
	{  41, 130,  98, 130,  57, 237,   0, 237 },
	{ 206,   0, 262,   0, 121, 367,  64, 367 },
	{ 262, 139, 318, 139, 177, 506, 120, 506 },
	{ 328, 260, 385, 260, 344, 367, 287, 367 },
};

// The outlined parallelograms at the top and in the About (420 x 200 SVG).
const float HEADER_SHAPES[4][8] = {
	{ 150,   0, 210,   0, 130, 200,  70, 200 },
	{ 250,  40, 310,  40, 250, 200, 190, 200 },
	{  90,  50, 130,  50, 106, 110,  66, 110 },
	{ 330, 100, 370, 100, 346, 160, 306, 160 },
};

// The theme keeps a copy of everything that is text or list: the caller of ZuiSetTheme can free its own.
struct ThemeStore
{
	ZuiTheme			t;
	std::wstring		brandL, brandR, resName, resType, file, fBrand, fUi, fUiSB, fMono, fCjk;
	std::vector<float>	polys;
	int					gen;			// changes on each ZuiSetTheme: windows rebuild fonts and brushes
	Gdiplus::Bitmap *	img;			// IMAGE symbol, loaded on the first paint
	BOOL				imgTried;
	std::vector<BYTE>	imgBytes;		// GDI+ reads from the stream while the image lives
};

ThemeStore &Th()
{
	static ThemeStore *s = NULL;
	if( s == NULL )
	{
		s = new ThemeStore();
		ZuiThemeDefaults(&s->t);
		s->gen = 1;
		s->img = NULL;
		s->imgTried = FALSE;
	}
	return *s;
}

#define THM				(Th().t)
#define C_SIDEBAR		(THM.sidebar)		// Marine
#define C_SIDE_ACTIVE	(THM.sideActive)
#define C_SIDE_HOVER	(THM.sideHover)
#define C_SIDE_CARD		(THM.sideCard)
#define C_SIDE_TEXT		(THM.sideText)
#define C_SIDE_MUTED	(THM.sideMuted)
#define C_SIDE_CARDTXT	(THM.sideCardText)
#define C_SIDE_LINE		(THM.sideLine)
#define C_BRAND_EMU		(THM.brandAccent)
#define C_ON_TEXT		(THM.okText)
#define C_ON_DOT		(THM.okDot)
#define C_WHITE			(THM.textStrong)

#define C_BG			(THM.bg)				// Grafite escuro
#define C_DOT			(THM.dot)
#define C_BORDER		(THM.border)
#define C_SHAPE			(THM.shape)
#define C_ACCENT		(THM.accent)
#define C_ACCENT_HOVER	(THM.accentHover)
#define C_SUBTEXT		(THM.subtext)
#define C_TEXT			(THM.text)
#define C_CARD			(THM.card)
#define C_CARD_HOVER	(THM.cardHover)
#define C_CARD_BORDER	(THM.cardBorder)
#define C_BTN_BORDER	(THM.btnBorder)
#define C_BTN_BORDER_HOT	(THM.btnBorderHot)
#define C_PRIMARY_TEXT	(THM.primaryText)
#define C_LOG_BG		(THM.logBg)
#define C_TIME			(THM.time)
#define C_LOG_TEXT		(THM.logText)
#define C_ERROR			(THM.error)
#define C_WARNING		(THM.warning)
#define C_EVENT			(THM.event)
#define C_PILL_ON_BG	(THM.pillOnBg)
#define C_PILL_ON_TEXT	(THM.pillOnText)
#define C_SCROLL		(THM.scroll)

struct StringsStore
{
	ZuiStrings					s;
	std::vector<std::wstring>	keep;
};

StringsStore &Str()
{
	static StringsStore *s = NULL;
	if( s == NULL )
	{
		s = new StringsStore();
		ZuiStringsDefaults(&s->s);
	}
	return *s;
}

#define STR				(Str().s)

// Replaces each "%d" in the text with the number (it is not printf: a translated text with a wrong "%" does not break).
std::wstring Fmt(const wchar_t *pattern, int n)
{
	std::wstring s = pattern ? pattern : L"", num = std::to_wstring(n);
	size_t p = 0;
	while( (p = s.find(L"%d", p)) != std::wstring::npos ) { s.replace(p, 2, num); p += num.size(); }
	return s;
}

const int SIDEBAR_W			= 248;
const int SIDEBAR_COLLAPSED	= 64;
const int MENUBAR_H			= 34;
const int HEADER_H			= 113;		// 26 + 18 + 6 + 40 + 22 + border
const int CARD_H			= 98;
const int LOG_ROW_H			= 25;
const int LOG_HEAD_H		= 58;
const int STRIP_H			= 28;

//----------------------------------------------------------------------------
// Fonts
//----------------------------------------------------------------------------

enum { FONT_POPPINS_SB, FONT_PLEX, FONT_PLEX_SB, FONT_MONO, FONT_COUNT };

ULONG_PTR	g_gdipToken = 0;
BOOL		g_gdipOk = FALSE;
HANDLE		g_fontHandle[FONT_COUNT] = { 0 };
BOOL		g_fontOk[FONT_COUNT] = { 0 };

BOOL LoadFontRes(HINSTANCE h, int id, int slot)
{
	if( g_fontOk[slot] ) return TRUE;
	HRSRC r = FindResourceW(h, MAKEINTRESOURCEW(id), MAKEINTRESOURCEW(10));	// RT_RCDATA
	if( r == NULL ) return FALSE;
	HGLOBAL g = LoadResource(h, r);
	DWORD size = SizeofResource(h, r);
	void *data = g ? LockResource(g) : NULL;
	if( data == NULL || size == 0 ) return FALSE;
	DWORD count = 0;
	g_fontHandle[slot] = AddFontMemResourceEx(data, size, NULL, &count);
	g_fontOk[slot] = (g_fontHandle[slot] != NULL && count > 0);
	return g_fontOk[slot];
}

HFONT MkFont(int px, const wchar_t *face, int weight)
{
	return CreateFontW(-px, 0, 0, 0, weight, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_TT_PRECIS,
		CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, face);
}

// The GDI family names (name ID 1) of the embedded fonts; without them, Segoe UI and Consolas. A
// family given in the theme overrides both (the theme's semibold comes out with FW_SEMIBOLD).
HFONT FontPlex(int px)
{
	if( THM.fontUi ) return MkFont(px, THM.fontUi, FW_NORMAL);
	return g_fontOk[FONT_PLEX] ? MkFont(px, L"IBM Plex Sans", FW_NORMAL) : MkFont(px, L"Segoe UI", FW_NORMAL);
}
HFONT FontPlexSB(int px)
{
	if( THM.fontUiSemibold ) return MkFont(px, THM.fontUiSemibold, FW_SEMIBOLD);
	return g_fontOk[FONT_PLEX_SB] ? MkFont(px, L"IBM Plex Sans SmBld", FW_NORMAL) : MkFont(px, L"Segoe UI", FW_SEMIBOLD);
}
HFONT FontMono(int px)
{
	if( THM.fontMono ) return MkFont(px, THM.fontMono, FW_NORMAL);
	return g_fontOk[FONT_MONO] ? MkFont(px, L"JetBrains Mono", FW_NORMAL) : MkFont(px, L"Consolas", FW_NORMAL);
}
HFONT FontBrand(int px)
{
	if( THM.fontBrand ) return MkFont(px, THM.fontBrand, FW_SEMIBOLD);
	return g_fontOk[FONT_POPPINS_SB] ? MkFont(px, L"Poppins SemiBold", FW_NORMAL) : MkFont(px, L"Segoe UI", FW_SEMIBOLD);
}

struct Fonts
{
	HFONT brand, caption, nav, navSB, smallTxt, smallSB, sub, title, btn, btnSB, cardLabel, cardVal,
		cardVal2, mono22, logTitle, mono, cjk, menu, abbrev, status, footSB;
};

void FontsCreate(Fonts &f)
{
	f.brand		= FontBrand(24);
	f.caption	= FontPlex(11);
	f.nav		= FontPlex(13);
	f.navSB		= FontPlexSB(13);
	f.smallTxt		= FontPlex(12);
	f.smallSB	= FontPlexSB(11);
	f.sub		= FontPlex(12);
	f.title		= FontPlexSB(32);
	f.btn		= FontPlex(13);
	f.btnSB		= FontPlexSB(13);
	f.cardLabel	= FontPlex(12);
	f.cardVal	= FontPlexSB(34);
	f.cardVal2	= FontPlexSB(22);
	f.mono22	= FontMono(22);
	f.logTitle	= FontPlexSB(14);
	f.mono		= FontMono(13);
	f.cjk		= MkFont(13, THM.fontCjk ? THM.fontCjk : L"Malgun Gothic", FW_NORMAL);	// hangul/CJK do log
	f.menu		= FontPlex(13);
	f.abbrev	= FontPlexSB(12);
	f.status	= FontPlex(11);
	f.footSB	= FontPlexSB(12);
}

void FontsDestroy(Fonts &f)
{
	HFONT *p = (HFONT *)&f;
	for( size_t i=0; i<sizeof(Fonts)/sizeof(HFONT); i++ )
	{
		if( p[i] ) DeleteObject(p[i]);
		p[i] = NULL;
	}
}

//----------------------------------------------------------------------------
// Window state
//----------------------------------------------------------------------------

enum { H_NONE, H_MENU, H_ACTION, H_SERVER, H_SEARCH, H_FILTER, H_THUMB, H_TRACK, H_TOEND };

struct Hit { RECT rc; int type; int idx; int radius; };

struct SrvItem { std::wstring name, status, cls, title; int state, level; BOOL current; UINT cmd; };
struct CardItem { std::wstring label, value, accent; BOOL smallTxt; std::vector<float> spark; };
struct ActItem { std::wstring label; UINT cmd; HMENU popup; BOOL primary; };
struct LogLine { wchar_t time[9]; std::wstring text, lower; int kind; unsigned long long seq; };

} // namespace

struct ZuiWindow
{
	HWND			hwnd;
	HMENU			menu;
	BOOL			menuDetached;
	std::wstring	brandL, brandR, navCaption, title, subtitle, logTitle;
	BOOL			brandOwn;		// the brand came from ZuiConfig (otherwise, the theme's)
	int				themeGen;		// theme generation with which fonts and brushes were made
	std::wstring	footLabel, footValue, footLine2, notice, search;
	int				minW, minH, collapseBelow;
	std::vector<SrvItem>	servers;
	std::vector<CardItem>	cards;
	std::vector<ActItem>	actions;		// os do host e, no fim, o de idioma
	std::vector<ActItem>	hostActions;
	BOOL			showLang;
	int				tileSlot;
	std::deque<LogLine>		log;
	int				nErr, nWarn;
	int				filter;			// 0 tudo, 1 erros, 2 avisos
	int				scroll;			// lines above the end (0: follows the end)
	BOOL			searchFocus;
	std::vector<Hit>	hits;
	int				hotType, hotIdx, pressType, pressIdx, focusType, focusIdx;
	BOOL			kbFocus, tracking;
	int				menuOpen;
	BOOL			menuKbd;		// the next menu opens via keyboard (underlines the "&")
	void *			menuRun;		// the drawn menu's loop, while open
	HDC				memdc;
	HBITMAP			bmp, oldBmp;
	int				bw, bh;
	Fonts			f;
	HBRUSH			dotBrush;
	HWND			strip;
	RECT			stripRc;
	int				stripOx, stripOy;
	HFONT			stripFont;
	HBRUSH			stripBrush;
	std::wstring	stripPlaceholder;
	BOOL			stripPainted;
	RECT			logArea, track, thumb;
	int				rows, total;
	BOOL			dragThumb;
	int				dragY, dragScroll;
	BOOL			collapsed;
	// Log selection (by line sequence number: survives new lines and trimming of old ones)
	std::set<unsigned long long>	sel;
	unsigned long long	nextSeq, anchorSeq, cursorSeq;
	BOOL			logFocus, dragSel;
	std::vector<int>	vis;			// lines that pass the filter (log indices), from the last paint
	int				viewFirst;		// position in vis of the first line on screen
	int				newCount;		// new lines arrived while the view was stopped
	DWORD			toastUntil;
	std::wstring	toast;
	// Host area (ZuiSetContent)
	int				contentMode, contentLogH;
	RECT			contentRc;		// the last one reported to the host
	ZuiContentCallback	contentCb;
	void *			contentCtx;
};

namespace {

//----------------------------------------------------------------------------
// Desenho: primitivas
//----------------------------------------------------------------------------

inline int Min(int a, int b) { return a < b ? a : b; }
inline int Max(int a, int b) { return a > b ? a : b; }

Gdiplus::Color GC(COLORREF c, BYTE a = 255) { return Gdiplus::Color(a, GetRValue(c), GetGValue(c), GetBValue(c)); }

void Fill(HDC dc, int l, int t, int r, int b, COLORREF c)
{
	RECT rc = { l, t, r, b };
	SetDCBrushColor(dc, c);
	FillRect(dc, &rc, (HBRUSH)GetStockObject(DC_BRUSH));
}

void Prep(Gdiplus::Graphics &g)
{
	g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
	g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
}

void RoundPath(Gdiplus::GraphicsPath &p, float x, float y, float w, float h, float r)
{
	float d = r * 2;
	if( d > w ) d = w;
	if( d > h ) d = h;
	if( d <= 0.5f ) { p.AddRectangle(Gdiplus::RectF(x, y, w, h)); return; }
	p.AddArc(x, y, d, d, 180, 90);
	p.AddArc(x + w - d, y, d, d, 270, 90);
	p.AddArc(x + w - d, y + h - d, d, d, 0, 90);
	p.AddArc(x, y + h - d, d, d, 90, 90);
	p.CloseFigure();
}

// Rounded rectangle with fill and/or border (the border sits inside the rectangle, as in CSS).
void RRect(HDC dc, const RECT &rc, float r, const COLORREF *fill, const COLORREF *border, float bw = 1.0f)
{
	Gdiplus::Graphics g(dc);
	Prep(g);
	float x = (float)rc.left, y = (float)rc.top, w = (float)(rc.right - rc.left), h = (float)(rc.bottom - rc.top);
	if( fill )
	{
		Gdiplus::GraphicsPath p;
		RoundPath(p, x, y, w, h, r);
		Gdiplus::SolidBrush b(GC(*fill));
		g.FillPath(&b, &p);
	}
	if( border )
	{
		Gdiplus::GraphicsPath p;
		RoundPath(p, x + bw / 2, y + bw / 2, w - bw, h - bw, r - bw / 2);
		Gdiplus::Pen pen(GC(*border), bw);
		g.DrawPath(&pen, &p);
	}
}

void Circle(HDC dc, float cx, float cy, float d, COLORREF c, BOOL ring)
{
	Gdiplus::Graphics g(dc);
	Prep(g);
	if( ring )
	{
		Gdiplus::Pen pen(GC(c), 1.5f);
		g.DrawEllipse(&pen, cx - d / 2 + 0.75f, cy - d / 2 + 0.75f, d - 1.5f, d - 1.5f);
	}
	else
	{
		Gdiplus::SolidBrush b(GC(c));
		g.FillEllipse(&b, cx - d / 2, cy - d / 2, d, d);
	}
}

void Text(HDC dc, HFONT f, COLORREF c, const wchar_t *s, int len, RECT rc, UINT fmt, int extra = 0)
{
	SelectObject(dc, f);
	SetTextColor(dc, c);
	SetBkMode(dc, TRANSPARENT);
	SetTextCharacterExtra(dc, extra);
	DrawTextW(dc, s, len, &rc, fmt | DT_NOPREFIX);
	SetTextCharacterExtra(dc, 0);
}

void Text(HDC dc, HFONT f, COLORREF c, const std::wstring &s, RECT rc, UINT fmt, int extra = 0)
{
	Text(dc, f, c, s.c_str(), (int)s.size(), rc, fmt, extra);
}

int TextW(HDC dc, HFONT f, const wchar_t *s, int len, int extra = 0)
{
	if( len <= 0 ) return 0;
	SelectObject(dc, f);
	SetTextCharacterExtra(dc, extra);
	SIZE sz = { 0, 0 };
	GetTextExtentPoint32W(dc, s, len, &sz);
	SetTextCharacterExtra(dc, 0);
	return sz.cx;
}

int TextW(HDC dc, HFONT f, const std::wstring &s, int extra = 0) { return TextW(dc, f, s.c_str(), (int)s.size(), extra); }

BOOL HasSymbol() { return THM.symbolKind != ZUI_SYMBOL_NONE; }

// Loads the symbol image (resource or file) once per theme. NULL: not found.
Gdiplus::Bitmap *SymbolImage()
{
	ThemeStore &s = Th();
	if( s.imgTried ) return s.img;
	s.imgTried = TRUE;
	if( THM.symbolResName )
	{
		HRSRC r = FindResourceW(THM.symbolResInst, THM.symbolResName, THM.symbolResType ? THM.symbolResType : MAKEINTRESOURCEW(10));
		HGLOBAL g = r ? LoadResource(THM.symbolResInst, r) : NULL;
		const BYTE *data = g ? (const BYTE *)LockResource(g) : NULL;
		DWORD size = r ? SizeofResource(THM.symbolResInst, r) : 0;
		if( data && size ) s.imgBytes.assign(data, data + size);
	}
	else if( THM.symbolFile )
	{
		HANDLE f = CreateFileW(THM.symbolFile, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
		if( f != INVALID_HANDLE_VALUE )
		{
			DWORD size = GetFileSize(f, NULL), got = 0;
			if( size != INVALID_FILE_SIZE && size > 0 && size < 16 * 1024 * 1024 )
			{
				s.imgBytes.resize(size);
				if( !ReadFile(f, &s.imgBytes[0], size, &got, NULL) || got != size ) s.imgBytes.clear();
			}
			CloseHandle(f);
		}
	}
	if( s.imgBytes.empty() ) return NULL;
	HGLOBAL hg = GlobalAlloc(GMEM_MOVEABLE, s.imgBytes.size());
	if( hg == NULL ) return NULL;
	memcpy(GlobalLock(hg), &s.imgBytes[0], s.imgBytes.size());
	GlobalUnlock(hg);
	IStream *st = NULL;
	if( CreateStreamOnHGlobal(hg, TRUE, &st) != S_OK ) { GlobalFree(hg); return NULL; }
	// Copy into its own bitmap: the stream can be released right away.
	Gdiplus::Bitmap tmp(st);
	if( tmp.GetLastStatus() == Gdiplus::Ok )
	{
		Gdiplus::Bitmap *bm = new Gdiplus::Bitmap((INT)tmp.GetWidth(), (INT)tmp.GetHeight(), PixelFormat32bppPARGB);
		if( bm->GetLastStatus() == Gdiplus::Ok )
		{
			Gdiplus::Graphics g(bm);
			g.Clear(Gdiplus::Color(0, 0, 0, 0));
			g.DrawImage(&tmp, 0, 0, (INT)tmp.GetWidth(), (INT)tmp.GetHeight());
			s.img = bm;
		}
		else delete bm;
	}
	st->Release();
	return s.img;
}

// The brand symbol, centered in the box and scaled without distortion: vector (color c) or image.
void DrawSymbol(HDC dc, const RECT &box, COLORREF c)
{
	if( THM.symbolKind == ZUI_SYMBOL_NONE ) return;
	float bw = (float)(box.right - box.left), bh = (float)(box.bottom - box.top);
	Gdiplus::Graphics g(dc);
	Prep(g);
	if( THM.symbolKind == ZUI_SYMBOL_IMAGE )
	{
		Gdiplus::Bitmap *img = SymbolImage();
		if( img == NULL ) return;
		float iw = (float)img->GetWidth(), ih = (float)img->GetHeight();
		if( iw <= 0 || ih <= 0 ) return;
		float s = bw / iw < bh / ih ? bw / iw : bh / ih;
		g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
		g.DrawImage(img, Gdiplus::RectF(box.left + (bw - iw * s) / 2, box.top + (bh - ih * s) / 2, iw * s, ih * s));
		return;
	}
	const float *pts = THM.symbolPolys ? THM.symbolPolys : &SYMBOL_PTS[0][0];
	int count = THM.symbolPolys ? THM.symbolPolyCount : 4;
	float SW = THM.symbolPolys ? THM.symbolBoxW : SYMBOL_W, SH = THM.symbolPolys ? THM.symbolBoxH : SYMBOL_H;
	if( SW <= 0 || SH <= 0 ) return;
	float s = bw / SW < bh / SH ? bw / SW : bh / SH;
	float ox = box.left + (bw - SW * s) / 2, oy = box.top + (bh - SH * s) / 2;
	Gdiplus::SolidBrush b(GC(c));
	for( int i=0; i<count; i++ )
	{
		Gdiplus::PointF p[4];
		for( int k=0; k<4; k++ ) p[k] = Gdiplus::PointF(ox + pts[i*8 + k*2] * s, oy + pts[i*8 + k*2+1] * s);
		g.FillPolygon(&b, p, 4);
	}
}

// Icon for the log line type (different shape for each type, besides the color).
void KindIcon(HDC dc, int kind, float cx, float cy)
{
	if( kind == ZUI_LOG_NORMAL ) return;
	Gdiplus::Graphics g(dc);
	Prep(g);
	if( kind == ZUI_LOG_ERROR )
	{
		Gdiplus::SolidBrush b(GC(C_ERROR));
		g.FillEllipse(&b, cx - 3.5f, cy - 3.5f, 7.0f, 7.0f);
	}
	else if( kind == ZUI_LOG_WARNING )
	{
		Gdiplus::SolidBrush b(GC(C_WARNING));
		Gdiplus::PointF p[3] = { Gdiplus::PointF(cx, cy - 4.0f), Gdiplus::PointF(cx + 4.5f, cy + 3.5f), Gdiplus::PointF(cx - 4.5f, cy + 3.5f) };
		g.FillPolygon(&b, p, 3);
	}
	else
	{
		Gdiplus::SolidBrush b(GC(C_EVENT));
		Gdiplus::PointF p[4] = { Gdiplus::PointF(cx, cy - 4.0f), Gdiplus::PointF(cx + 4.0f, cy), Gdiplus::PointF(cx, cy + 4.0f), Gdiplus::PointF(cx - 4.0f, cy) };
		g.FillPolygon(&b, p, 4);
	}
}

void Chevron(HDC dc, float cx, float cy, COLORREF c)
{
	Gdiplus::Graphics g(dc);
	Prep(g);
	Gdiplus::Pen pen(GC(c), 1.6f);
	pen.SetLineJoin(Gdiplus::LineJoinRound);
	pen.SetStartCap(Gdiplus::LineCapRound);
	pen.SetEndCap(Gdiplus::LineCapRound);
	Gdiplus::PointF p[3] = { Gdiplus::PointF(cx - 4, cy - 2), Gdiplus::PointF(cx, cy + 2), Gdiplus::PointF(cx + 4, cy - 2) };
	g.DrawLines(&pen, p, 3);
}

void Check(HDC dc, float x, float cy, COLORREF c)
{
	Gdiplus::Graphics g(dc);
	Prep(g);
	Gdiplus::Pen pen(GC(c), 1.6f);
	pen.SetLineJoin(Gdiplus::LineJoinRound);
	pen.SetStartCap(Gdiplus::LineCapRound);
	pen.SetEndCap(Gdiplus::LineCapRound);
	Gdiplus::PointF p[3] = { Gdiplus::PointF(x, cy), Gdiplus::PointF(x + 3, cy + 3), Gdiplus::PointF(x + 8, cy - 3) };
	g.DrawLines(&pen, p, 3);
}

BOOL IsCjk(wchar_t c)
{
	return (c >= 0x1100 && c <= 0x11FF) || (c >= 0x2E80 && c <= 0x9FFF) || (c >= 0xAC00 && c <= 0xD7AF) ||
		(c >= 0xF900 && c <= 0xFAFF) || (c >= 0xFF00 && c <= 0xFFEF);
}

// Log text: mono for Latin and Malgun Gothic for hangul/CJK (the embedded fonts lack them),
// on the same baseline.
void DrawMixed(HDC dc, const Fonts &f, const std::wstring &s, int x, int baseline, const RECT &clip, COLORREF c)
{
	SetTextColor(dc, c);
	SetBkMode(dc, TRANSPARENT);
	UINT oldAlign = SetTextAlign(dc, TA_BASELINE | TA_LEFT);
	size_t i = 0, n = s.size();
	while( i < n && x < clip.right )
	{
		BOOL cjk = IsCjk(s[i]);
		size_t j = i + 1;
		while( j < n && IsCjk(s[j]) == cjk ) j++;
		HFONT font = cjk ? f.cjk : f.mono;
		SelectObject(dc, font);
		ExtTextOutW(dc, x, baseline, ETO_CLIPPED, &clip, s.c_str() + i, (UINT)(j - i), NULL);
		SIZE sz = { 0, 0 };
		GetTextExtentPoint32W(dc, s.c_str() + i, (int)(j - i), &sz);
		x += sz.cx;
		i = j;
	}
	SetTextAlign(dc, oldAlign);
}

//----------------------------------------------------------------------------
// Layout e pintura
//----------------------------------------------------------------------------

void AddHit(ZuiWindow *w, const RECT &rc, int type, int idx, int radius)
{
	Hit h;
	h.rc = rc; h.type = type; h.idx = idx; h.radius = radius;
	w->hits.push_back(h);
}

BOOL IsHot(ZuiWindow *w, int type, int idx) { return w->hotType == type && w->hotIdx == idx; }

std::wstring BrandL(ZuiWindow *w) { return w->brandOwn ? w->brandL : (THM.brandLeft ? THM.brandLeft : L""); }
std::wstring BrandR(ZuiWindow *w) { return w->brandOwn ? w->brandR : (THM.brandRight ? THM.brandRight : L""); }

std::wstring MenuLabel(HMENU menu, int i, wchar_t *mnemonic)
{
	wchar_t buf[128] = { 0 };
	GetMenuStringW(menu, i, buf, 127, MF_BYPOSITION);
	std::wstring out;
	if( mnemonic ) *mnemonic = 0;
	for( int k=0; buf[k]; k++ )
	{
		if( buf[k] == L'&' )
		{
			if( buf[k+1] == L'&' ) { out += L'&'; k++; continue; }
			if( buf[k+1] && mnemonic ) *mnemonic = (wchar_t)(ULONG_PTR)CharUpperW((LPWSTR)(ULONG_PTR)buf[k+1]);
			continue;
		}
		if( buf[k] == L'\t' ) break;
		out += buf[k];
	}
	return out;
}

std::wstring Abbrev(const std::wstring &name)
{
	std::wstring a;
	for( size_t i=0; i<name.size() && a.size() < 2; i++ )
		if( name[i] >= L'A' && name[i] <= L'Z' ) a += name[i];
	if( a.empty() && !name.empty() ) a = name.substr(0, 2);
	return a;
}

void PaintSidebarItemStatus(ZuiWindow *w, HDC dc, const SrvItem &s, int right, int top, int bottom)
{
	int mid = (top + bottom) / 2;
	int x = right;
	if( !s.current && s.state != ZUI_STATE_NONE )
	{
		COLORREF dot = s.state == ZUI_STATE_ON ? C_ON_DOT : C_WARNING;
		Circle(dc, (float)(x - 3.5f), (float)mid, 7.0f, dot, s.state == ZUI_STATE_OFF);
		x -= 7 + 6;
	}
	if( !s.status.empty() )
	{
		COLORREF tc = s.state == ZUI_STATE_ON ? C_ON_TEXT : (s.state == ZUI_STATE_OFF ? C_WARNING : C_SIDE_MUTED);
		HFONT font = s.current ? w->f.smallSB : w->f.status;
		RECT rc = { x - 120, top, x, bottom };
		Text(dc, font, tc, s.status, rc, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
	}
}

void PaintSidebar(ZuiWindow *w, HDC dc, int H)
{
	int sw = w->collapsed ? SIDEBAR_COLLAPSED : SIDEBAR_W;
	Fill(dc, 0, 0, sw, H, C_SIDEBAR);

	if( w->collapsed )
	{
		RECT sym = { 17, 22, 47, 52 };
		if( HasSymbol() ) DrawSymbol(dc, sym, THM.symbolColor);
		else
		{
			// No symbol: the brand initials, in the same colors.
			std::wstring il = BrandL(w).substr(0, 1), irr = BrandR(w).substr(0, 1);
			int wl = TextW(dc, w->f.brand, il), wr = TextW(dc, w->f.brand, irr);
			RECT ir = { (SIDEBAR_COLLAPSED - wl - wr) / 2, 20, SIDEBAR_COLLAPSED, 54 };
			Text(dc, w->f.brand, C_WHITE, il, ir, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
			ir.left += wl;
			Text(dc, w->f.brand, C_BRAND_EMU, irr, ir, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
		}
		int y = 78;
		for( size_t i=0; i<w->servers.size(); i++ )
		{
			const SrvItem &s = w->servers[i];
			if( s.level != 0 ) continue;
			RECT rc = { 10, y, 54, y + 40 };
			BOOL click = !s.current && (s.cmd != 0 || !s.cls.empty() || !s.title.empty());
			if( s.current ) RRect(dc, rc, 8, &C_SIDE_ACTIVE, NULL);
			else if( click && IsHot(w, H_SERVER, (int)i) ) RRect(dc, rc, 8, &C_SIDE_HOVER, NULL);
			if( s.current )
			{
				RECT bar = { rc.left + 4, rc.top + 12, rc.left + 7, rc.bottom - 12 };
				RRect(dc, bar, 1.5f, &C_ACCENT, NULL);
			}
			Text(dc, w->f.abbrev, s.current ? C_WHITE : C_SIDE_TEXT, Abbrev(s.name), rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
			if( s.state != ZUI_STATE_NONE && !s.current )
				Circle(dc, (float)rc.right - 8, (float)rc.top + 8, 6.0f, s.state == ZUI_STATE_ON ? C_ON_DOT : C_WARNING, s.state == ZUI_STATE_OFF);
			if( click ) AddHit(w, rc, H_SERVER, (int)i, 8);
			y += 44;
		}
		return;
	}

	// Brand: 30 px symbol + "Zone" white and "Emu" light blue, Poppins SemiBold 24.
	RECT sym = { 22, 25, 52, 55 };
	DrawSymbol(dc, sym, THM.symbolColor);
	RECT br = { HasSymbol() ? 62 : 24, 22, sw - 14, 58 };
	std::wstring bl = BrandL(w), brr = BrandR(w);
	int wl = TextW(dc, w->f.brand, bl);
	Text(dc, w->f.brand, C_WHITE, bl, br, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
	br.left += wl;
	Text(dc, w->f.brand, C_BRAND_EMU, brr, br, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

	// Navigation
	int y = 84;
	RECT cap = { 24, y, sw - 14, y + 16 };
	Text(dc, w->f.caption, C_SIDE_MUTED, w->navCaption, cap, DT_LEFT | DT_VCENTER | DT_SINGLELINE, 1);
	y += 16 + 8;

	for( size_t i=0; i<w->servers.size(); i++ )
	{
		const SrvItem &s = w->servers[i];
		if( s.level == 0 )
		{
			RECT rc = { 14, y, sw - 14, y + 38 };
			BOOL click = !s.current && (s.cmd != 0 || !s.cls.empty() || !s.title.empty());
			if( s.current ) RRect(dc, rc, 8, &C_SIDE_ACTIVE, NULL);
			else if( click && IsHot(w, H_SERVER, (int)i) ) RRect(dc, rc, 8, &C_SIDE_HOVER, NULL);
			if( s.current )
			{
				RECT bar = { rc.left + 10, rc.top + 11, rc.left + 13, rc.bottom - 11 };
				RRect(dc, bar, 1.5f, &C_ACCENT, NULL);
			}
			RECT tr = { rc.left + 23, rc.top, rc.right - 70, rc.bottom };
			Text(dc, s.current ? w->f.navSB : w->f.nav, s.current ? C_WHITE : C_SIDE_TEXT, s.name, tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
			PaintSidebarItemStatus(w, dc, s, rc.right - 10, rc.top, rc.bottom);
			if( click ) AddHit(w, rc, H_SERVER, (int)i, 8);
			y += 38 + 2;
		}
		else
		{
			// Subitem group: 23 px indent, line on the left, 24 px rows.
			size_t j = i;
			int top = y - 2;
			int yy = top;
			for( ; j<w->servers.size() && w->servers[j].level != 0; j++ )
			{
				const SrvItem &t = w->servers[j];
				RECT rc = { 37 + 12, yy, sw - 14 - 10, yy + 24 };
				Text(dc, w->f.smallTxt, C_SIDE_MUTED, t.name, rc, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
				COLORREF tc = t.state == ZUI_STATE_ON ? C_ON_TEXT : (t.state == ZUI_STATE_OFF ? C_WARNING : C_SIDE_MUTED);
				Text(dc, w->f.smallTxt, tc, t.status, rc, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
				yy += 24 + 2;
			}
			Fill(dc, 37, top, 38, yy - 2, C_SIDE_LINE);
			y = yy - 2 + 4 + 2;
			i = j - 1;
		}
	}

	// Footer: uptime and the process.
	if( !w->footLabel.empty() || !w->footLine2.empty() )
	{
		RECT rc = { 14, H - 16 - 60, sw - 14, H - 16 };
		if( rc.top > y + 12 )
		{
			RRect(dc, rc, 10, &C_SIDE_CARD, NULL);
			RECT l1 = { rc.left + 12, rc.top + 12, rc.right - 12, rc.top + 28 };
			int lw = TextW(dc, w->f.smallTxt, w->footLabel + L" ");
			Text(dc, w->f.smallTxt, C_SIDE_CARDTXT, w->footLabel + L" ", l1, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
			l1.left += lw;
			Text(dc, w->f.footSB, C_WHITE, w->footValue, l1, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
			RECT l2 = { rc.left + 12, rc.top + 32, rc.right - 12, rc.top + 48 };
			Text(dc, w->f.smallTxt, C_SIDE_CARDTXT, w->footLine2, l2, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
		}
	}
}

HBRUSH DotBrush()
{
	// Top dot grid: radial-gradient(#2E3442 1px) every 14 px, dot at the tile center.
	BITMAPINFO bi;
	ZeroMemory(&bi, sizeof(bi));
	bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
	bi.bmiHeader.biWidth = 14;
	bi.bmiHeader.biHeight = -14;
	bi.bmiHeader.biPlanes = 1;
	bi.bmiHeader.biBitCount = 32;
	void *bits = NULL;
	HBITMAP b = CreateDIBSection(NULL, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
	if( b == NULL ) return CreateSolidBrush(C_BG);
	DWORD *px = (DWORD *)bits;
	for( int i=0; i<14*14; i++ ) px[i] = (GetRValue(C_BG) << 16) | (GetGValue(C_BG) << 8) | GetBValue(C_BG);
	// 1 px radius centered at (7,7): ~78% coverage on the four middle pixels
	int r = GetRValue(C_BG) + (GetRValue(C_DOT) - GetRValue(C_BG)) * 78 / 100;
	int g = GetGValue(C_BG) + (GetGValue(C_DOT) - GetGValue(C_BG)) * 78 / 100;
	int bl = GetBValue(C_BG) + (GetBValue(C_DOT) - GetBValue(C_BG)) * 78 / 100;
	DWORD v = (r << 16) | (g << 8) | bl;
	px[6*14+6] = px[6*14+7] = px[7*14+6] = px[7*14+7] = v;
	HBRUSH br = CreatePatternBrush(b);
	DeleteObject(b);
	return br;
}

void PaintButton(ZuiWindow *w, HDC dc, const ActItem &a, const RECT &rc, BOOL hot)
{
	if( a.primary )
	{
		COLORREF c = hot ? C_ACCENT_HOVER : C_ACCENT;
		RRect(dc, rc, 8, &c, NULL);
	}
	else
	{
		COLORREF c = hot ? C_CARD_HOVER : C_CARD;
		RRect(dc, rc, 8, &c, &C_BTN_BORDER);
	}
	COLORREF tc = a.primary ? C_PRIMARY_TEXT : C_TEXT;
	HFONT font = a.primary ? w->f.btnSB : w->f.btn;
	RECT tr = rc;
	if( a.popup )
	{
		tr.right -= 14;
		Chevron(dc, (float)rc.right - 18, (float)(rc.top + rc.bottom) / 2, tc);
	}
	Text(dc, font, tc, a.label, tr, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

void PaintHeader(ZuiWindow *w, HDC dc, int x0, int top, int W)
{
	RECT hd = { x0, top, W, top + HEADER_H - 1 };
	SetBrushOrgEx(dc, x0 % 14, top % 14, NULL);
	FillRect(dc, &hd, w->dotBrush);
	Fill(dc, x0, top + HEADER_H - 1, W, top + HEADER_H, C_BORDER);

	// Paralelogramos em contorno no canto direito (SVG 420x200 em right:-20px, top:-30px).
	if( THM.headerShapes )
	{
		Gdiplus::Graphics g(dc);
		Prep(g);
		g.SetClip(Gdiplus::RectF((float)hd.left, (float)hd.top, (float)(hd.right - hd.left), (float)(hd.bottom - hd.top)));
		float sx = (float)(W + 20 - 420), sy = (float)(top - 30);
		for( int i=0; i<4; i++ )
		{
			Gdiplus::Pen pen(i == 3 ? GC(C_ACCENT, 153) : GC(C_SHAPE), 1.2f);
			Gdiplus::PointF p[4];
			for( int k=0; k<4; k++ ) p[k] = Gdiplus::PointF(sx + HEADER_SHAPES[i][k*2], sy + HEADER_SHAPES[i][k*2+1]);
			g.DrawPolygon(&pen, p, 4);
		}
	}

	// Buttons, aligned at the bottom with the title.
	int bx = W - 28;
	int btop = top + 50, bbot = top + 90;
	for( int i=(int)w->actions.size()-1; i>=0; i-- )
	{
		const ActItem &a = w->actions[i];
		int tw = TextW(dc, a.primary ? w->f.btnSB : w->f.btn, a.label);
		int bwid = tw + (a.primary ? 36 : 32) + (a.popup ? 14 : 0);
		RECT rc = { bx - bwid, btop, bx, bbot };
		PaintButton(w, dc, a, rc, IsHot(w, H_ACTION, i) || w->menuOpen == 1000 + i);
		AddHit(w, rc, H_ACTION, i, 8);
		bx -= bwid + 8;
	}

	RECT st = { x0 + 28, top + 26, bx - 4, top + 44 };
	Text(dc, w->f.sub, C_SUBTEXT, w->subtitle, st, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
	RECT tt = { x0 + 28, top + 50, bx - 12, top + 90 };
	Text(dc, w->f.title, C_TEXT, w->title, tt, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
}

void PaintCards(ZuiWindow *w, HDC dc, int x0, int top, int W)
{
	int n = (int)w->cards.size();
	if( n <= 0 ) return;
	int left = x0 + 28, right = W - 28;
	int gap = 14;
	int cw = (right - left - gap * (n - 1)) / n;
	for( int i=0; i<n; i++ )
	{
		const CardItem &c = w->cards[i];
		RECT rc = { left + i * (cw + gap), top, left + i * (cw + gap) + cw, top + CARD_H };
		if( i == n - 1 ) rc.right = right;
		RRect(dc, rc, 12, &C_CARD, &C_CARD_BORDER);

		BOOL spark = c.spark.size() >= 2 && (rc.right - rc.left) >= 250;
		int textRight = spark ? rc.right - 18 - 120 - 8 : rc.right - 18;

		RECT lr = { rc.left + 18, rc.top + 16, rc.right - 18, rc.top + 34 };	// the sparkline sits at the bottom
		Text(dc, w->f.cardLabel, C_SUBTEXT, c.label, lr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

		RECT vr = { rc.left + 18, rc.top + 38, textRight, rc.top + 82 };
		if( c.smallTxt ) { vr.top += 8; vr.bottom = vr.top + 32; }
		HFONT vf = c.smallTxt ? w->f.cardVal2 : w->f.cardVal;
		// The highlight (e.g. the time) has priority: on a narrow card, the value is what shrinks.
		int aw = c.accent.empty() ? 0 : TextW(dc, w->f.mono22, c.accent) + TextW(dc, vf, L" ");
		RECT vt = vr;
		vt.right = Max(vr.left, vr.right - aw);
		int vw = Min(TextW(dc, vf, c.value), vt.right - vt.left);
		Text(dc, vf, C_TEXT, c.value, vt, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
		if( !c.accent.empty() )
		{
			RECT ar = vr;
			ar.left += vw + TextW(dc, vf, L" ");
			if( ar.left < ar.right )
				Text(dc, w->f.mono22, C_ACCENT, c.accent, ar, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
		}

		if( spark )
		{
			// 120x40, bottom right; the series spans y=10 to y=32, as in the mockup.
			float ax = (float)(rc.right - 18 - 120), ay = (float)(rc.bottom - 16 - 40);
			float mn = c.spark[0], mx = c.spark[0];
			for( size_t k=1; k<c.spark.size(); k++ ) { if( c.spark[k] < mn ) mn = c.spark[k]; if( c.spark[k] > mx ) mx = c.spark[k]; }
			std::vector<Gdiplus::PointF> pts;
			size_t cnt = c.spark.size();
			for( size_t k=0; k<cnt; k++ )
			{
				float t = (mx > mn) ? (c.spark[k] - mn) / (mx - mn) : 0.5f;
				pts.push_back(Gdiplus::PointF(ax + 120.0f * k / (cnt - 1), ay + 32.0f - 22.0f * t));
			}
			Gdiplus::Graphics g(dc);
			Prep(g);
			Gdiplus::Pen pen(GC(C_ACCENT), 2.0f);
			pen.SetLineJoin(Gdiplus::LineJoinRound);
			g.DrawLines(&pen, &pts[0], (INT)pts.size());
		}
	}
}

BOOL PassFilter(ZuiWindow *w, const LogLine &l)
{
	if( w->filter == 1 && l.kind != ZUI_LOG_ERROR ) return FALSE;
	if( w->filter == 2 && l.kind != ZUI_LOG_WARNING ) return FALSE;
	if( !w->search.empty() )
	{
		std::wstring q = w->search;
		CharLowerBuffW(&q[0], (DWORD)q.size());
		if( l.lower.find(q) == std::wstring::npos ) return FALSE;
	}
	return TRUE;
}

void PaintLog(ZuiWindow *w, HDC dc, int x0, int top, int W, int H)
{
	RECT p = { x0 + 28, top, W - 28, H - 22 };
	if( p.bottom - p.top < 90 ) { w->rows = 0; return; }
	RRect(dc, p, 12, &C_LOG_BG, &C_BORDER);

	// Header: title, search and filters.
	int mid = p.top + LOG_HEAD_H / 2;
	int lw = TextW(dc, w->f.logTitle, w->logTitle);
	RECT lt = { p.left + 16, p.top, p.left + 16 + lw, p.top + LOG_HEAD_H };
	Text(dc, w->f.logTitle, C_TEXT, w->logTitle, lt, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

	std::wstring lbl[3] = { STR.filterAll, Fmt(STR.filterErrors, w->nErr), Fmt(STR.filterWarnings, w->nWarn) };
	const COLORREF pillText[3] = { C_LOG_TEXT, C_ERROR, C_WARNING };
	int pw[3], ptotal = 0;
	for( int i=0; i<3; i++ )
	{
		pw[i] = TextW(dc, w->f.smallTxt, lbl[i]) + 24 + (w->filter == i ? 14 : 0);
		ptotal += pw[i] + (i ? 6 : 0);
	}
	int px = p.right - 16 - ptotal;
	for( int i=0; i<3; i++ )
	{
		RECT rc = { px, mid - 16, px + pw[i], mid + 16 };
		BOOL on = w->filter == i;
		if( on ) RRect(dc, rc, 16, &C_PILL_ON_BG, &C_ACCENT);
		else RRect(dc, rc, 16, NULL, IsHot(w, H_FILTER, i) ? &C_BTN_BORDER_HOT : &C_BTN_BORDER);
		RECT tr = rc;
		if( on )
		{
			Check(dc, (float)rc.left + 11, (float)mid, i == 0 ? C_PILL_ON_TEXT : pillText[i]);
			tr.left += 14;
		}
		Text(dc, w->f.smallTxt, (on && i == 0) ? C_PILL_ON_TEXT : pillText[i], lbl[i], tr, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
		AddHit(w, rc, H_FILTER, i, 16);
		px += pw[i] + 6;
	}

	int sx = lt.right + 12;
	int sw = Min(260, (p.right - 16 - ptotal - 12) - sx);
	if( sw >= 90 )
	{
		RECT sr = { sx, mid - 17, sx + sw, mid + 17 };
		RRect(dc, sr, 8, &C_BG, w->searchFocus ? &C_ACCENT : &C_BTN_BORDER);
		RECT ti = { sr.left + 12, sr.top, sr.right - 12, sr.bottom };
		if( w->search.empty() )
			Text(dc, w->f.btn, C_TIME, STR.searchPlaceholder, -1, ti, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
		else
		{
			int tw = TextW(dc, w->f.btn, w->search);
			UINT al = tw > (ti.right - ti.left - 2) ? DT_RIGHT : DT_LEFT;
			Text(dc, w->f.btn, C_TEXT, w->search, ti, al | DT_VCENTER | DT_SINGLELINE);
			if( w->searchFocus )
			{
				int cx = al == DT_RIGHT ? ti.right : ti.left + tw;
				Fill(dc, cx + 1, mid - 8, cx + 2, mid + 8, C_TEXT);
			}
		}
		if( w->searchFocus && w->search.empty() ) Fill(dc, ti.left, mid - 8, ti.left + 1, mid + 8, C_TEXT);
		AddHit(w, sr, H_SEARCH, 0, 8);
	}

	Fill(dc, p.left + 1, p.top + LOG_HEAD_H, p.right - 1, p.top + LOG_HEAD_H + 1, C_BORDER);

	// Legacy strip in the footer.
	int linesBottom = p.bottom - 12;
	if( w->strip )
	{
		RECT sr = { p.left + 12, p.bottom - 1 - STRIP_H, p.right - 12, p.bottom - 1 };
		Fill(dc, p.left + 1, sr.top - 1, p.right - 1, sr.top, C_BORDER);
		if( !EqualRect(&sr, &w->stripRc) )
		{
			w->stripRc = sr;
			MoveWindow(w->strip, sr.left, sr.top, sr.right - sr.left, sr.bottom - sr.top, TRUE);
		}
		linesBottom = sr.top - 1 - 10;
	}

	RECT area = { p.left + 18, p.top + LOG_HEAD_H + 1 + 12, p.right - 18 - 8, linesBottom };
	w->logArea = area;
	w->rows = Max(0, (area.bottom - area.top) / LOG_ROW_H);
	SetRectEmpty(&w->track);
	SetRectEmpty(&w->thumb);

	if( !w->notice.empty() )
	{
		w->total = 0;
		w->vis.clear();
		w->viewFirst = 0;
		Text(dc, w->f.btn, C_SUBTEXT, w->notice, area, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
		return;
	}

	std::vector<int> idx;
	idx.reserve(w->log.size());
	for( size_t i=0; i<w->log.size(); i++ ) if( PassFilter(w, w->log[i]) ) idx.push_back((int)i);
	w->total = (int)idx.size();
	int maxScroll = Max(0, w->total - w->rows);
	if( w->scroll > maxScroll ) w->scroll = maxScroll;
	if( w->scroll < 0 ) w->scroll = 0;

	if( w->total == 0 )
	{
		w->vis.clear();
		w->viewFirst = 0;
		Text(dc, w->f.btn, C_TIME, w->log.empty() ? STR.logEmpty : STR.logNoMatch, -1, area, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
		return;
	}

	int first = Max(0, w->total - w->rows - w->scroll);
	int last = Min(w->total, first + w->rows);
	w->vis = idx;
	w->viewFirst = first;

	SelectObject(dc, w->f.mono);
	TEXTMETRICW tm;
	GetTextMetricsW(dc, &tm);
	int timeW = TextW(dc, w->f.mono, L"00:00:00", 8);
	RECT clip = area;
	for( int r=first; r<last; r++ )
	{
		const LogLine &l = w->log[idx[r]];
		int y = area.top + (r - first) * LOG_ROW_H;
		int base = y + (LOG_ROW_H - (tm.tmAscent + tm.tmDescent)) / 2 + tm.tmAscent;
		if( w->sel.count(l.seq) )
		{
			// Selected: the same background and small bar as the highlighted menu item.
			RECT sr = { area.left - 10, y + 1, area.right + 4, y + LOG_ROW_H - 1 };
			RRect(dc, sr, 5, &C_PILL_ON_BG, NULL);
			RECT bar = { sr.left, sr.top + 5, sr.left + 3, sr.bottom - 5 };
			RRect(dc, bar, 1.5f, &C_ACCENT, NULL);
		}
		SetTextColor(dc, C_TIME);
		SetBkMode(dc, TRANSPARENT);
		UINT oldAlign = SetTextAlign(dc, TA_BASELINE | TA_LEFT);
		SelectObject(dc, w->f.mono);
		ExtTextOutW(dc, area.left, base, ETO_CLIPPED, &clip, l.time, 8, NULL);
		SetTextAlign(dc, oldAlign);
		KindIcon(dc, l.kind, (float)(area.left + timeW + 9), (float)(y + LOG_ROW_H / 2));
		COLORREF c = l.kind == ZUI_LOG_ERROR ? C_ERROR : l.kind == ZUI_LOG_WARNING ? C_WARNING : l.kind == ZUI_LOG_EVENT ? C_EVENT : C_LOG_TEXT;
		DrawMixed(dc, w->f, l.text, area.left + timeW + 18, base, clip, c);
	}

	// View held still (selection or scrolled up) with new lines: button to jump back to the end.
	if( w->scroll > 0 && w->newCount > 0 )
	{
		std::wstring lbl = Fmt(w->newCount == 1 ? STR.toEndOne : STR.toEndMany, w->newCount);
		int tw = TextW(dc, w->f.smallSB, lbl);
		int bw = tw + 24 + 16, cx = (area.left + area.right) / 2;
		RECT br = { cx - bw / 2, area.bottom - 34, cx - bw / 2 + bw, area.bottom - 6 };
		COLORREF bc = IsHot(w, H_TOEND, 0) ? C_ACCENT_HOVER : C_ACCENT;
		RRect(dc, br, 14, &bc, NULL);
		Chevron(dc, (float)br.left + 18, (float)(br.top + br.bottom) / 2, C_PRIMARY_TEXT);
		RECT tr = { br.left + 28, br.top, br.right - 12, br.bottom };
		Text(dc, w->f.smallSB, C_PRIMARY_TEXT, lbl, tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
		AddHit(w, br, H_TOEND, 0, 14);
	}

	// Copy feedback: "N lines copied" for 1.5 s in the log corner.
	if( !w->toast.empty() && (int)(w->toastUntil - GetTickCount()) > 0 )
	{
		int tw = TextW(dc, w->f.smallTxt, w->toast);
		RECT tr = { area.right - tw - 40, area.bottom - 34, area.right, area.bottom - 6 };
		RRect(dc, tr, 14, &C_CARD, &C_BTN_BORDER);
		Check(dc, (float)tr.left + 12, (float)(tr.top + tr.bottom) / 2, C_ON_TEXT);
		RECT tt = { tr.left + 28, tr.top, tr.right - 12, tr.bottom };
		Text(dc, w->f.smallTxt, C_ON_TEXT, w->toast, tt, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
	}

	// Thin scroll bar, only when there are more lines than fit.
	if( w->total > w->rows && w->rows > 0 )
	{
		RECT tr = { p.right - 14, area.top, p.right - 9, area.bottom };
		int th = tr.bottom - tr.top;
		int thumbH = Max(24, th * w->rows / w->total);
		int pos = (th - thumbH) * first / Max(1, w->total - w->rows);
		RECT thr = { tr.left, tr.top + pos, tr.right, tr.top + pos + thumbH };
		w->track = tr;
		w->thumb = thr;
		COLORREF c = (IsHot(w, H_THUMB, 0) || w->dragThumb) ? C_BTN_BORDER_HOT : C_SCROLL;
		RRect(dc, thr, 2.5f, &c, NULL);
		AddHit(w, tr, H_TRACK, 0, 0);
		AddHit(w, thr, H_THUMB, 0, 3);
	}
}

void PaintMenuBar(ZuiWindow *w, HDC dc, int x0, int W)
{
	Fill(dc, x0, 0, W, MENUBAR_H - 1, C_LOG_BG);
	Fill(dc, x0, MENUBAR_H - 1, W, MENUBAR_H, C_BORDER);
	int n = GetMenuItemCount(w->menu);
	int x = x0 + 16;
	for( int i=0; i<n; i++ )
	{
		std::wstring s = MenuLabel(w->menu, i, NULL);
		if( s.empty() ) continue;
		int tw = TextW(dc, w->f.menu, s);
		RECT rc = { x, 5, x + tw + 20, MENUBAR_H - 6 };
		if( rc.right > W - 8 ) break;
		UINT st = GetMenuState(w->menu, i, MF_BYPOSITION);
		BOOL gray = (st & (MF_GRAYED | MF_DISABLED)) != 0;
		if( w->menuOpen == i ) RRect(dc, rc, 6, &C_CARD_HOVER, NULL);
		else if( IsHot(w, H_MENU, i) && !gray ) RRect(dc, rc, 6, &C_CARD, NULL);
		Text(dc, w->f.menu, gray ? C_TIME : C_LOG_TEXT, s, rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
		if( !gray ) AddHit(w, rc, H_MENU, i, 6);
		x = rc.right + 2;
	}
}

// Top of what comes after the header and the cards (the same computation as PaintAll).
int BodyTop(ZuiWindow *w)
{
	int y = (w->menu && GetMenuItemCount(w->menu) > 0) ? MENUBAR_H : 0;
	y += HEADER_H;
	return w->cards.empty() ? y + 18 : y + 18 + CARD_H + 14;
}

// The host area in ZUI_CONTENT_HOST mode: the width of the cards, between them and the bottom log.
BOOL ContentRect(ZuiWindow *w, RECT *rc)
{
	SetRectEmpty(rc);
	if( w->contentMode != ZUI_CONTENT_HOST ) return FALSE;
	RECT cl;
	GetClientRect(w->hwnd, &cl);
	int sw = w->collapsed ? SIDEBAR_COLLAPSED : SIDEBAR_W;
	int bottom = cl.bottom - 22;
	if( w->contentLogH > 0 ) bottom -= w->contentLogH + 14;
	SetRect(rc, sw + 28, BodyTop(w), cl.right - 28, bottom);
	if( rc->right <= rc->left || rc->bottom <= rc->top ) { SetRectEmpty(rc); return FALSE; }
	return TRUE;
}

// Recomputes the host area and reports it if it changed.
void UpdateContent(ZuiWindow *w)
{
	RECT rc;
	ContentRect(w, &rc);
	if( EqualRect(&rc, &w->contentRc) ) return;
	w->contentRc = rc;
	if( w->contentCb ) w->contentCb(w, &rc, w->contentCtx);
}

void PaintAll(ZuiWindow *w, HDC dc, int W, int H)
{
	UpdateContent(w);
	w->hits.clear();
	int sw = w->collapsed ? SIDEBAR_COLLAPSED : SIDEBAR_W;
	PaintSidebar(w, dc, H);
	Fill(dc, sw, 0, W, H, C_BG);
	int y = 0;
	if( w->menu && GetMenuItemCount(w->menu) > 0 )
	{
		PaintMenuBar(w, dc, sw, W);
		y = MENUBAR_H;
	}
	PaintHeader(w, dc, sw, y, W);
	y += HEADER_H;
	int cardsTop = y + 18;
	PaintCards(w, dc, sw, cardsTop, W);
	int logTop = w->cards.empty() ? y + 18 : cardsTop + CARD_H + 14;
	if( w->contentMode == ZUI_CONTENT_HOST )
	{
		// The middle area belongs to the host (child windows); the log goes in the bottom strip, if any.
		if( w->contentLogH > 0 ) PaintLog(w, dc, sw, Max(logTop, H - 22 - w->contentLogH), W, H);
		else
		{
			w->rows = w->total = 0;
			w->vis.clear();
			SetRectEmpty(&w->logArea);
			SetRectEmpty(&w->track);
			SetRectEmpty(&w->thumb);
		}
	}
	else PaintLog(w, dc, sw, logTop, W, H);

	// Foco do teclado: anel de 2 px a 2 px do elemento (o :focus-visible do mockup).
	if( w->kbFocus && w->focusType != H_NONE )
	{
		for( size_t i=0; i<w->hits.size(); i++ )
		{
			const Hit &h = w->hits[i];
			if( h.type != w->focusType || h.idx != w->focusIdx ) continue;
			RECT rc = h.rc;
			InflateRect(&rc, 4, 4);
			RRect(dc, rc, (float)(h.radius + 4), NULL, &C_ACCENT, 2.0f);
			break;
		}
	}
}

//----------------------------------------------------------------------------
// Interaction
//----------------------------------------------------------------------------

const Hit *HitAt(ZuiWindow *w, int x, int y)
{
	POINT pt = { x, y };
	for( int i=(int)w->hits.size()-1; i>=0; i-- )
		if( PtInRect(&w->hits[i].rc, pt) ) return &w->hits[i];
	return NULL;
}

const Hit *FindHit(ZuiWindow *w, int type, int idx)
{
	for( size_t i=0; i<w->hits.size(); i++ )
		if( w->hits[i].type == type && w->hits[i].idx == idx ) return &w->hits[i];
	return NULL;
}

void Redraw(ZuiWindow *w) { InvalidateRect(w->hwnd, NULL, FALSE); }

//----------------------------------------------------------------------------
// Drawn dropdown menu (instead of TrackPopupMenuEx)
//
// A layered WS_POPUP window (UpdateLayeredWindow, per-pixel alpha: 10 px antialiased corners
// and shadow), owner = the host window, which is never activated. The HMENU is the source: each (sub)menu is
// re-read with GetMenuItemInfo on every open, after WM_INITMENUPOPUP is sent to the host, as
// TrackPopupMenu does. The loop is modal, like Windows': it dispatches the rest (host timers and painting
// keep going) and eats mouse and keyboard. The chosen item reaches the host as WM_COMMAND(ID, 0).
//----------------------------------------------------------------------------

const int MENU_PAD_Y	= 6;		// respiro em cima e embaixo
const int MENU_INSET	= 4;		// the item line sits 4 px from the edge
const int MENU_PAD_X	= 12;		// padding horizontal do item
const int MENU_CHECK_W	= 20;		// coluna do visto
const int MENU_SUB_W	= 22;		// coluna da seta do submenu
const int MENU_ITEM_H	= 32;
const int MENU_SEP_H	= 13;
const int MENU_MIN_W	= 200;
const float MENU_RADIUS	= 10.0f;
const int MENU_SHADOW	= 14;		// margem da sombra em volta do corpo
const UINT MENU_SUB_DELAY = 250;	// ms until the submenu opens on hover
const UINT_PTR MENU_TIMER_WATCH = 0x5A01, MENU_TIMER_SUB = 0x5A02;

struct MItem
{
	std::wstring	label, accel;		// label with the "&" (DrawText handles it), accel = what comes after the \t
	wchar_t			mnemonic;
	UINT			id;
	HMENU			sub;
	BOOL			sep, gray, checked;
	int				top, bottom;		// em px dentro do corpo
};

struct MLevel
{
	HMENU				menu;
	HWND				hwnd;
	std::vector<MItem>	items;
	RECT				rc;				// body, in screen coordinates
	int					sel;
	int					parentItem;		// item of the upper level that opened this one (-1 on the first)
	BOOL				anySub;
};

struct MenuRun
{
	ZuiWindow *			w;
	std::vector<MLevel>	lv;
	BOOL				kbd;			// opened by keyboard: underlines the "&" letter
	BOOL				notify;			// sends WM_INITMENUPOPUP and co. to the host (FALSE on the lib's own menus)
	BOOL				bar;			// bar open: hovering another bar item switches menu
	int					barIdx;
	RECT				anchor;			// button or item that opened it (screen)
	BOOL				done, exec, ending;
	UINT				cmd;
	int					switchTo;		// bar item to switch to (-1: none)
	BOOL				switchKbd;
	BOOL				watchFg;		// the host was in front when opening: closes if another program comes to the front
	int					pendLevel;		// level with the submenu timer armed
};

BOOL MSelectable(const MItem &it) { return !it.sep && !it.gray; }

void MenuCancel(MenuRun *r)
{
	if( r == NULL || r->done ) return;
	r->done = TRUE;
	PostMessageW(r->w->hwnd, WM_NULL, 0, 0);	// wakes up the loop's GetMessage
}

LRESULT CALLBACK MenuWndProc(HWND h, UINT m, WPARAM wp, LPARAM lp)
{
	switch( m )
	{
	case WM_MOUSEACTIVATE:
		return MA_NOACTIVATE;
	case WM_NCHITTEST:
		return HTCLIENT;
	case WM_CAPTURECHANGED:
		{
			MenuRun *r = (MenuRun *)GetWindowLongPtrW(h, GWLP_USERDATA);
			if( r && !r->ending && (HWND)lp != h ) MenuCancel(r);
		}
		return 0;
	}
	return DefWindowProcW(h, m, wp, lp);
}

void MParse(const wchar_t *raw, MItem &it)
{
	it.mnemonic = 0;
	const wchar_t *tab = wcschr(raw, L'\t');
	it.label.assign(raw, tab ? (size_t)(tab - raw) : wcslen(raw));
	it.accel = tab ? tab + 1 : L"";
	for( size_t k=0; k+1<it.label.size(); k++ )
	{
		if( it.label[k] != L'&' ) continue;
		if( it.label[k+1] == L'&' ) { k++; continue; }
		it.mnemonic = (wchar_t)(ULONG_PTR)CharUpperW((LPWSTR)(ULONG_PTR)it.label[k+1]);
		break;
	}
}

int MTextW(HDC dc, HFONT f, const std::wstring &s, BOOL prefix)
{
	if( s.empty() ) return 0;
	SelectObject(dc, f);
	RECT rc = { 0, 0, 0, 0 };
	DrawTextW(dc, s.c_str(), (int)s.size(), &rc, DT_CALCRECT | DT_SINGLELINE | (prefix ? 0 : DT_NOPREFIX));
	return rc.right - rc.left;
}

// Reads the HMENU (text, separator, disabled, checked, submenu, ID) and measures the body.
void MRead(ZuiWindow *w, MLevel &L, int *outW, int *outH)
{
	L.items.clear();
	L.anySub = FALSE;
	HDC dc = GetDC(NULL);
	int n = GetMenuItemCount(L.menu);
	int labelW = 0, accelW = 0, y = MENU_PAD_Y;
	for( int i=0; i<n; i++ )
	{
		MENUITEMINFOW mi;
		ZeroMemory(&mi, sizeof(mi));
		mi.cbSize = sizeof(mi);
		mi.fMask = MIIM_FTYPE | MIIM_STATE | MIIM_ID | MIIM_SUBMENU | MIIM_STRING;
		if( !GetMenuItemInfoW(L.menu, i, TRUE, &mi) ) continue;
		std::vector<wchar_t> buf(mi.cch + 1, 0);
		if( mi.cch > 0 )
		{
			mi.dwTypeData = &buf[0];
			mi.cch = (UINT)buf.size();
			GetMenuItemInfoW(L.menu, i, TRUE, &mi);
		}
		MItem it;
		it.sep = (mi.fType & MFT_SEPARATOR) != 0;
		it.gray = (mi.fState & MFS_DISABLED) != 0;	// MFS_GRAYED == MFS_DISABLED
		it.checked = (mi.fState & MFS_CHECKED) != 0;
		it.id = mi.wID;
		it.sub = mi.hSubMenu;
		MParse(&buf[0], it);
		if( it.sub ) L.anySub = TRUE;
		it.top = y;
		y += it.sep ? MENU_SEP_H : MENU_ITEM_H;
		it.bottom = y;
		if( !it.sep )
		{
			labelW = Max(labelW, MTextW(dc, w->f.menu, it.label, TRUE));
			accelW = Max(accelW, MTextW(dc, w->f.menu, it.accel, FALSE));
		}
		L.items.push_back(it);
	}
	ReleaseDC(NULL, dc);
	int W = MENU_INSET * 2 + MENU_PAD_X * 2 + MENU_CHECK_W + labelW + (accelW ? 28 + accelW : 0) + (L.anySub ? MENU_SUB_W : 0);
	*outW = Max(W, MENU_MIN_W);
	*outH = y + MENU_PAD_Y;
}

// Signed distance to the rounded rectangle (negative inside).
float SdRound(float px, float py, float W, float H, float R)
{
	float qx = fabsf(px - W / 2) - (W / 2 - R), qy = fabsf(py - H / 2) - (H / 2 - R);
	float ox = qx > 0 ? qx : 0, oy = qy > 0 ? qy : 0;
	float in = qx > qy ? qx : qy;
	return sqrtf(ox * ox + oy * oy) + (in < 0 ? in : 0) - R;
}

void ChevronRight(HDC dc, float cx, float cy, COLORREF c)
{
	Gdiplus::Graphics g(dc);
	Prep(g);
	Gdiplus::Pen pen(GC(c), 1.6f);
	pen.SetLineJoin(Gdiplus::LineJoinRound);
	pen.SetStartCap(Gdiplus::LineCapRound);
	pen.SetEndCap(Gdiplus::LineCapRound);
	Gdiplus::PointF p[3] = { Gdiplus::PointF(cx - 2, cy - 4), Gdiplus::PointF(cx + 2, cy), Gdiplus::PointF(cx - 2, cy + 4) };
	g.DrawLines(&pen, p, 3);
}

HBITMAP MDib(HDC ref, int W, int H, void **bits)
{
	BITMAPINFO bi;
	ZeroMemory(&bi, sizeof(bi));
	bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
	bi.bmiHeader.biWidth = W;
	bi.bmiHeader.biHeight = -H;
	bi.bmiHeader.biPlanes = 1;
	bi.bmiHeader.biBitCount = 32;
	return CreateDIBSection(ref, &bi, DIB_RGB_COLORS, bits, NULL, 0);
}

// Puts the content (W x H, opaque) in the layered window: corners of radius "radius" clipped with
// antialiasing (analytic coverage) over a soft shadow of m px, premultiplied alpha.
void PresentLayered(HWND h, HDC scr, const DWORD *src, int W, int H, int left, int top, float radius, int m)
{
	int TW = W + 2 * m, TH = H + 2 * m;
	void *fbits = NULL;
	HDC fdc = CreateCompatibleDC(scr);
	HBITMAP fbmp = MDib(scr, TW, TH, &fbits);
	HGDIOBJ fold = SelectObject(fdc, fbmp);
	DWORD *dst = (DWORD *)fbits;
	const float blur = (float)(m - 2);
	for( int y=0; y<TH; y++ )
	{
		for( int x=0; x<TW; x++ )
		{
			float px = x + 0.5f - m, py = y + 0.5f - m;
			float sd = SdRound(px, py, (float)W, (float)H, radius);
			float cov = 0.5f - sd;
			if( cov < 0 ) cov = 0;
			if( cov > 1 ) cov = 1;
			float s = 0;
			if( cov < 1 )
			{
				float sd2 = SdRound(px, py - 3.0f, (float)W, (float)H, radius);
				float t = sd2 <= 0 ? 1.0f : 1.0f - sd2 / blur;
				if( t > 0 ) s = t * t * 0.40f;
			}
			DWORD c = 0;
			int sx = x - m, sy = y - m;
			if( cov > 0 && sx >= 0 && sx < W && sy >= 0 && sy < H ) c = src[sy * W + sx];
			float a = cov + s * (1 - cov);
			BYTE rr = (BYTE)(((c >> 16) & 0xFF) * cov + 0.5f);
			BYTE gg = (BYTE)(((c >> 8) & 0xFF) * cov + 0.5f);
			BYTE bb = (BYTE)((c & 0xFF) * cov + 0.5f);
			dst[y * TW + x] = ((DWORD)(BYTE)(a * 255 + 0.5f) << 24) | ((DWORD)rr << 16) | ((DWORD)gg << 8) | bb;
		}
	}
	POINT pos = { left - m, top - m }, zero = { 0, 0 };
	SIZE sz = { TW, TH };
	BLENDFUNCTION bf = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
	UpdateLayeredWindow(h, scr, &pos, &sz, fdc, &zero, 0, &bf, ULW_ALPHA);

	SelectObject(fdc, fold);
	DeleteObject(fbmp);
	DeleteDC(fdc);
}

void MPaint(MenuRun *r, MLevel &L)
{
	ZuiWindow *w = r->w;
	int W = L.rc.right - L.rc.left, H = L.rc.bottom - L.rc.top;
	int m = MENU_SHADOW;
	HDC scr = GetDC(NULL);
	void *cbits = NULL;
	HDC cdc = CreateCompatibleDC(scr);
	HBITMAP cbmp = MDib(scr, W, H, &cbits);
	HGDIOBJ cold = SelectObject(cdc, cbmp);

	Fill(cdc, 0, 0, W, H, C_CARD);
	int rowL = MENU_INSET, rowR = W - MENU_INSET;
	for( size_t i=0; i<L.items.size(); i++ )
	{
		const MItem &it = L.items[i];
		if( it.sep )
		{
			int mid = (it.top + it.bottom) / 2;
			Fill(cdc, rowL + 8, mid, rowR - 8, mid + 1, C_CARD_BORDER);
			continue;
		}
		BOOL hot = (int)i == L.sel && !it.gray;
		int mid = (it.top + it.bottom) / 2;
		if( hot )
		{
			RECT hr = { rowL, it.top, rowR, it.bottom };
			RRect(cdc, hr, 6, &C_PILL_ON_BG, NULL);
			RECT bar = { rowL, it.top + 8, rowL + 3, it.bottom - 8 };
			RRect(cdc, bar, 1.5f, &C_ACCENT, NULL);
		}
		COLORREF tc = it.gray ? C_TIME : (hot ? C_WHITE : C_TEXT);
		if( it.checked ) Check(cdc, (float)(rowL + MENU_PAD_X + 1), (float)mid, it.gray ? C_TIME : C_ACCENT);
		RECT tr = { rowL + MENU_PAD_X + MENU_CHECK_W, it.top, rowR - MENU_PAD_X - (L.anySub ? MENU_SUB_W : 0), it.bottom };
		SelectObject(cdc, w->f.menu);
		SetTextColor(cdc, tc);
		SetBkMode(cdc, TRANSPARENT);
		// The "&" underlines only when the menu came from the keyboard, as in Windows.
		DrawTextW(cdc, it.label.c_str(), (int)it.label.size(), &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | (r->kbd ? 0 : DT_HIDEPREFIX));
		if( !it.accel.empty() )
			Text(cdc, w->f.menu, it.gray ? C_TIME : C_SUBTEXT, it.accel, tr, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
		if( it.sub )
			ChevronRight(cdc, (float)(rowR - MENU_PAD_X - 4), (float)mid, it.gray ? C_TIME : (hot ? C_WHITE : C_SUBTEXT));
	}
	RECT all = { 0, 0, W, H };
	RRect(cdc, all, MENU_RADIUS, NULL, &C_BTN_BORDER);
	GdiFlush();

	PresentLayered(L.hwnd, scr, (const DWORD *)cbits, W, H, L.rc.left, L.rc.top, MENU_RADIUS, m);
	SelectObject(cdc, cold);
	DeleteObject(cbmp);
	DeleteDC(cdc);
	ReleaseDC(NULL, scr);
}

int MFirst(const MLevel &L, int from, int dir)
{
	int n = (int)L.items.size();
	if( n == 0 ) return -1;
	int i = from;
	for( int k=0; k<n; k++ )
	{
		i = ((i + dir) % n + n) % n;
		if( MSelectable(L.items[i]) ) return i;
	}
	return -1;
}

// mode 0: below the anchor, left-aligned; 1: below, right-aligned; 2: submenu, to the
// right of the anchor (the upper level's body), at the item's height (anchor.top/bottom).
BOOL MOpen(MenuRun *r, HMENU menu, int pos, int parentItem, const RECT &a, int mode, BOOL selFirst)
{
	ZuiWindow *w = r->w;
	if( r->notify ) SendMessageW(w->hwnd, WM_INITMENUPOPUP, (WPARAM)menu, MAKELPARAM(pos, FALSE));
	MLevel L;
	L.menu = menu;
	L.parentItem = parentItem;
	int W = 0, H = 0;
	MRead(w, L, &W, &H);
	if( L.items.empty() ) return FALSE;

	POINT c = { (a.left + a.right) / 2, (a.top + a.bottom) / 2 };
	MONITORINFO mi;
	ZeroMemory(&mi, sizeof(mi));
	mi.cbSize = sizeof(mi);
	GetMonitorInfoW(MonitorFromPoint(c, MONITOR_DEFAULTTONEAREST), &mi);
	RECT wk = mi.rcWork;
	int x, y;
	if( mode == 3 )
	{
		// Context menu: at the point, flipping up or left if it does not fit.
		x = a.left;
		y = a.top;
		if( x + W > wk.right ) x = a.left - W;
		if( y + H > wk.bottom ) y = a.top - H;
	}
	else if( mode == 2 )
	{
		x = a.right + 2;
		if( x + W > wk.right ) x = a.left - W - 2;
		y = a.top - MENU_PAD_Y;
		if( y + H > wk.bottom ) y = wk.bottom - H;
	}
	else
	{
		x = mode == 1 ? a.right - W : a.left;
		y = a.bottom + 4;
		if( y + H > wk.bottom ) y = a.top - 4 - H;	// does not fit below: flips upward
		if( x + W > wk.right ) x = wk.right - W;
	}
	if( x < wk.left ) x = wk.left;
	if( y < wk.top ) y = wk.top;
	SetRect(&L.rc, x, y, x + W, y + H);
	L.sel = selFirst ? MFirst(L, -1, 1) : -1;

	HINSTANCE hi = (HINSTANCE)GetWindowLongPtrW(w->hwnd, GWLP_HINSTANCE);
	WNDCLASSW wc;
	if( !GetClassInfoW(hi, L"ZoneUiMenu", &wc) )
	{
		ZeroMemory(&wc, sizeof(wc));
		wc.lpfnWndProc = MenuWndProc;
		wc.hInstance = hi;
		wc.hCursor = LoadCursor(NULL, IDC_ARROW);
		wc.lpszClassName = L"ZoneUiMenu";
		RegisterClassW(&wc);
	}
	L.hwnd = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, L"ZoneUiMenu", L"",
		WS_POPUP, x, y, W, H, w->hwnd, NULL, hi, NULL);
	if( L.hwnd == NULL ) return FALSE;
	SetWindowLongPtrW(L.hwnd, GWLP_USERDATA, (LONG_PTR)r);
	r->lv.push_back(L);
	MPaint(r, r->lv.back());
	SetWindowPos(r->lv.back().hwnd, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
	return TRUE;
}

// Closes from level 'from' down (deepest first).
void MCloseFrom(MenuRun *r, int from)
{
	while( (int)r->lv.size() > from && !r->lv.empty() )
	{
		MLevel &L = r->lv.back();
		if( r->pendLevel >= (int)r->lv.size() - 1 ) r->pendLevel = -1;
		DestroyWindow(L.hwnd);
		if( r->notify ) SendMessageW(r->w->hwnd, WM_UNINITMENUPOPUP, (WPARAM)L.menu, 0);
		r->lv.pop_back();
	}
}

// Opens the submenu of item 'it' at level 'li' (closes whatever is below).
void MOpenSub(MenuRun *r, int li, int it, BOOL selFirst)
{
	MCloseFrom(r, li + 1);
	MLevel &L = r->lv[li];
	if( it < 0 || it >= (int)L.items.size() || !L.items[it].sub || L.items[it].gray ) return;
	RECT a = { L.rc.left, L.rc.top + L.items[it].top, L.rc.right, L.rc.top + L.items[it].bottom };
	MOpen(r, L.items[it].sub, it, it, a, 2, selFirst);
}

void MExec(MenuRun *r, UINT id)
{
	r->exec = TRUE;
	r->cmd = id;
	r->done = TRUE;
}

int MLevelAt(MenuRun *r, POINT pt)
{
	for( int i=(int)r->lv.size()-1; i>=0; i-- )
		if( PtInRect(&r->lv[i].rc, pt) ) return i;
	return -1;
}

int MItemAt(const MLevel &L, POINT pt)
{
	int y = pt.y - L.rc.top;
	for( size_t i=0; i<L.items.size(); i++ )
		if( y >= L.items[i].top && y < L.items[i].bottom ) return MSelectable(L.items[i]) ? (int)i : -1;
	return -1;
}

void MSetSel(MenuRun *r, int li, int sel)
{
	MLevel &L = r->lv[li];
	if( L.sel == sel ) return;
	L.sel = sel;
	MPaint(r, L);
}

// Bar item (H_MENU) under a screen point, or -1.
int MBarAt(MenuRun *r, POINT pt)
{
	ScreenToClient(r->w->hwnd, &pt);
	const Hit *h = HitAt(r->w, pt.x, pt.y);
	return (h && h->type == H_MENU) ? h->idx : -1;
}

int MBarNext(ZuiWindow *w, int idx, int dir)
{
	int n = GetMenuItemCount(w->menu);
	for( int k=1; k<=n; k++ )
	{
		int i = ((idx + dir * k) % n + n) % n;
		if( FindHit(w, H_MENU, i) && GetSubMenu(w->menu, i) ) return i;
	}
	return idx;
}

void MMouse(MenuRun *r, UINT msg, POINT pt)
{
	int li = MLevelAt(r, pt);
	BOOL down = msg == WM_LBUTTONDOWN || msg == WM_RBUTTONDOWN || msg == WM_MBUTTONDOWN ||
		msg == WM_NCLBUTTONDOWN || msg == WM_NCRBUTTONDOWN || msg == WM_NCMBUTTONDOWN;
	BOOL up = msg == WM_LBUTTONUP || msg == WM_NCLBUTTONUP || msg == WM_RBUTTONUP || msg == WM_NCRBUTTONUP;
	BOOL move = msg == WM_MOUSEMOVE || msg == WM_NCMOUSEMOVE;

	if( li < 0 )
	{
		int b = r->bar ? MBarAt(r, pt) : -1;
		if( move )
		{
			// Bar open: moving to another bar item switches menu.
			if( b >= 0 && b != r->barIdx ) { r->switchTo = b; r->switchKbd = FALSE; r->done = TRUE; return; }
			MLevel &D = r->lv.back();
			if( D.sel >= 0 ) MSetSel(r, (int)r->lv.size() - 1, -1);
			return;
		}
		if( down )
		{
			if( b >= 0 && b != r->barIdx ) { r->switchTo = b; r->switchKbd = FALSE; }
			// Outside the menu: closes everything. The click is eaten (on the button or item that opened it, it closes and that's it).
			r->done = TRUE;
		}
		return;
	}

	MLevel &L = r->lv[li];
	int it = MItemAt(L, pt);
	BOOL childOpen = (int)r->lv.size() > li + 1;
	int childParent = childOpen ? r->lv[li + 1].parentItem : -1;
	if( move )
	{
		if( it < 0 && childOpen ) it = childParent;	// outside an item: the open submenu stays highlighted
		if( it != L.sel ) MSetSel(r, li, it);
		// The upper level keeps the item that opened this one highlighted.
		for( int k=li; k>0; k-- ) if( r->lv[k-1].sel != r->lv[k].parentItem ) MSetSel(r, k - 1, r->lv[k].parentItem);
		// Submenu: opens (or switches, or closes the ones below) after a short delay.
		BOOL need = (childOpen && childParent != it) || (it >= 0 && L.items[it].sub && childParent != it) || (int)r->lv.size() > li + 2;
		if( need && r->pendLevel != li )
		{
			if( r->pendLevel >= 0 && r->pendLevel < (int)r->lv.size() ) KillTimer(r->lv[r->pendLevel].hwnd, MENU_TIMER_SUB);
			r->pendLevel = li;
			SetTimer(L.hwnd, MENU_TIMER_SUB, MENU_SUB_DELAY, NULL);
		}
		else if( !need && r->pendLevel == li )
		{
			KillTimer(L.hwnd, MENU_TIMER_SUB);
			r->pendLevel = -1;
		}
		return;
	}
	if( down && it >= 0 )
	{
		if( L.sel != it ) MSetSel(r, li, it);
		if( L.items[it].sub && childParent != it ) MOpenSub(r, li, it, FALSE);
		return;
	}
	if( up && it >= 0 && !L.items[it].sub ) MExec(r, L.items[it].id);
}

void MTimer(MenuRun *r, HWND h, UINT_PTR id)
{
	if( id == MENU_TIMER_WATCH )
	{
		// Another program came to the front (Alt+Tab, click outside): closes, like Windows.
		if( r->watchFg && GetWindowThreadProcessId(GetForegroundWindow(), NULL) != GetCurrentThreadId() ) r->done = TRUE;
		if( !r->lv.empty() && GetCapture() != r->lv[0].hwnd ) r->done = TRUE;
		return;
	}
	KillTimer(h, id);
	int li = -1;
	for( size_t i=0; i<r->lv.size(); i++ ) if( r->lv[i].hwnd == h ) li = (int)i;
	if( li != r->pendLevel ) return;
	r->pendLevel = -1;
	if( li < 0 ) return;
	MLevel &L = r->lv[li];
	int it = L.sel;
	if( (int)r->lv.size() > li + 1 && r->lv[li + 1].parentItem == it ) { MCloseFrom(r, li + 2); return; }
	MCloseFrom(r, li + 1);
	if( it >= 0 && L.items[it].sub ) MOpenSub(r, li, it, FALSE);
}

void MKey(MenuRun *r, WPARAM vk, LPARAM lp, BOOL sys)
{
	int di = (int)r->lv.size() - 1;
	MLevel &D = r->lv[di];
	switch( vk )
	{
	case VK_MENU:
		if( !(lp & 0x40000000) ) r->done = TRUE;	// Alt (not the repeat from whoever opened with Alt+letter)
		return;
	case VK_F10:
		r->done = TRUE;
		return;
	case VK_UP:
	case VK_DOWN:
		{
			int s = MFirst(D, D.sel < 0 ? (vk == VK_UP ? 0 : -1) : D.sel, vk == VK_UP ? -1 : 1);
			if( D.sel < 0 && vk == VK_UP ) s = MFirst(D, 0, -1);
			if( s >= 0 ) MSetSel(r, di, s);
		}
		return;
	case VK_HOME:
		{ int s = MFirst(D, -1, 1); if( s >= 0 ) MSetSel(r, di, s); }
		return;
	case VK_END:
		{ int s = MFirst(D, 0, -1); if( s >= 0 ) MSetSel(r, di, s); }
		return;
	case VK_RIGHT:
		if( D.sel >= 0 && D.items[D.sel].sub ) { MOpenSub(r, di, D.sel, TRUE); return; }
		if( r->bar ) { r->switchTo = MBarNext(r->w, r->barIdx, 1); r->switchKbd = TRUE; r->done = TRUE; }
		return;
	case VK_LEFT:
		if( di > 0 ) { MCloseFrom(r, di); return; }
		if( r->bar ) { r->switchTo = MBarNext(r->w, r->barIdx, -1); r->switchKbd = TRUE; r->done = TRUE; }
		return;
	case VK_ESCAPE:
		if( di > 0 ) MCloseFrom(r, di);
		else r->done = TRUE;
		return;
	case VK_RETURN:
		if( D.sel >= 0 )
		{
			if( D.items[D.sel].sub ) MOpenSub(r, di, D.sel, TRUE);
			else MExec(r, D.items[D.sel].id);
		}
		return;
	}
	(void)sys;
}

void MChar(MenuRun *r, wchar_t ch)
{
	if( ch < 32 ) return;
	wchar_t key = (wchar_t)(ULONG_PTR)CharUpperW((LPWSTR)(ULONG_PTR)ch);
	int di = (int)r->lv.size() - 1;
	MLevel &D = r->lv[di];
	std::vector<int> hits;
	for( size_t i=0; i<D.items.size(); i++ )
		if( !D.items[i].sep && D.items[i].mnemonic == key ) hits.push_back((int)i);
	if( hits.empty() ) return;
	if( hits.size() > 1 )
	{
		// More than one with the same letter: only cycles among them, as in Windows.
		int next = hits[0];
		for( size_t k=0; k<hits.size(); k++ ) if( hits[k] > D.sel ) { next = hits[k]; break; }
		MSetSel(r, di, next);
		return;
	}
	const MItem &it = D.items[hits[0]];
	if( it.gray ) return;
	MSetSel(r, di, hits[0]);
	if( it.sub ) MOpenSub(r, di, hits[0], TRUE);
	else MExec(r, it.id);
}

BOOL MOurs(MenuRun *r, HWND h)
{
	for( size_t i=0; i<r->lv.size(); i++ ) if( r->lv[i].hwnd == h ) return TRUE;
	return FALSE;
}

// What the modal loop eats (TRUE) or dispatches (FALSE).
BOOL MFilter(MenuRun *r, MSG &m)
{
	if( m.message == WM_TIMER && MOurs(r, m.hwnd) ) { MTimer(r, m.hwnd, m.wParam); return TRUE; }
	if( (m.message >= WM_MOUSEFIRST && m.message <= WM_MOUSELAST) || (m.message >= WM_NCMOUSEMOVE && m.message <= WM_NCXBUTTONDBLCLK) )
	{
		if( m.message == WM_MOUSEWHEEL || m.message == WM_MOUSEHWHEEL ) return TRUE;
		POINT pt = { GET_X_LPARAM(m.lParam), GET_Y_LPARAM(m.lParam) };
		if( m.message >= WM_MOUSEFIRST ) ClientToScreen(m.hwnd, &pt);	// NC ones already come in screen coordinates
		MMouse(r, m.message, pt);
		return TRUE;
	}
	switch( m.message )
	{
	case WM_KEYDOWN:
	case WM_SYSKEYDOWN:
		TranslateMessage(&m);
		MKey(r, m.wParam, m.lParam, m.message == WM_SYSKEYDOWN);
		return TRUE;
	case WM_CHAR:
	case WM_SYSCHAR:
		MChar(r, (wchar_t)m.wParam);
		return TRUE;
	case WM_KEYUP:
	case WM_SYSKEYUP:
	case WM_SYSDEADCHAR:
	case WM_DEADCHAR:
		return TRUE;
	case WM_CANCELMODE:
		r->done = TRUE;
		return TRUE;
	}
	return FALSE;
}

// Opens the menu and runs the modal loop until it closes. anchor in client coordinates of the host window.
// Returns the bar item to switch to (-1: none); *cmd receives the chosen ID (0: none).
// notify: menu messages to the host (WM_INITMENUPOPUP...) and WM_COMMAND at the end; without it, only returns.
int RunMenu(ZuiWindow *w, HMENU menu, const RECT &anchor, int openId, BOOL kbd, BOOL selFirst, BOOL bar, int mode,
	BOOL notify, UINT *cmd, BOOL *switchKbd)
{
	if( cmd ) *cmd = 0;
	if( menu == NULL || w->menuRun ) return -1;
	MenuRun r;
	r.w = w;
	r.kbd = kbd;
	r.notify = notify;
	r.bar = bar;
	r.barIdx = bar ? openId : -1;
	r.anchor = anchor;
	MapWindowPoints(w->hwnd, NULL, (POINT *)&r.anchor, 2);
	r.done = r.exec = r.ending = FALSE;
	r.cmd = 0;
	r.switchTo = -1;
	r.switchKbd = FALSE;
	r.watchFg = GetWindowThreadProcessId(GetForegroundWindow(), NULL) == GetCurrentThreadId();
	r.pendLevel = -1;

	w->menuOpen = openId;
	w->menuRun = &r;
	Redraw(w);
	UpdateWindow(w->hwnd);
	if( notify )
	{
		SendMessageW(w->hwnd, WM_ENTERMENULOOP, bar ? FALSE : TRUE, 0);
		SendMessageW(w->hwnd, WM_INITMENU, (WPARAM)(bar ? w->menu : menu), 0);
	}
	if( MOpen(&r, menu, bar ? openId : 0, -1, r.anchor, mode, selFirst) )
	{
		HWND root = r.lv[0].hwnd;
		SetCapture(root);
		SetTimer(root, MENU_TIMER_WATCH, 100, NULL);
		MSG m;
		while( !r.done )
		{
			BOOL got = GetMessageW(&m, NULL, 0, 0);
			if( got == 0 ) { PostQuitMessage((int)m.wParam); break; }
			if( got == -1 || !IsWindow(w->hwnd) ) break;
			if( MFilter(&r, m) ) continue;
			DispatchMessageW(&m);
		}
		r.ending = TRUE;
		KillTimer(root, MENU_TIMER_WATCH);
		if( GetCapture() == root ) ReleaseCapture();
		MCloseFrom(&r, 0);
	}
	if( notify ) SendMessageW(w->hwnd, WM_EXITMENULOOP, bar ? FALSE : TRUE, 0);
	w->menuRun = NULL;
	// ID 0 is valid: some hosts have commands with ID 0 (e.g.: Exit or About).
	if( r.exec && notify ) PostMessageW(w->hwnd, WM_COMMAND, MAKEWPARAM(r.cmd, 0), 0);
	if( cmd && r.exec ) *cmd = r.cmd;
	if( switchKbd ) *switchKbd = r.switchKbd;
	return r.switchTo;
}

// Bar menu: opens the submenu of item idx and keeps switching as the mouse or arrows direct.
void OpenBarMenu(ZuiWindow *w, int idx, BOOL kbd)
{
	BOOL selFirst = kbd;
	for( int guard=0; guard<256; guard++ )
	{
		const Hit *h = FindHit(w, H_MENU, idx);
		HMENU sub = GetSubMenu(w->menu, idx);
		if( h == NULL || sub == NULL ) break;
		RECT rc = h->rc;	// copy: painting rebuilds the hit list
		BOOL swKbd = FALSE;
		int next = RunMenu(w, sub, rc, idx, kbd, selFirst, TRUE, 0, TRUE, NULL, &swKbd);
		if( next < 0 || next == idx ) break;
		idx = next;
		if( swKbd ) kbd = TRUE;
		selFirst = swKbd;
	}
	w->menuOpen = -1;
	w->hotType = H_NONE;
	Redraw(w);
}

void OpenPopup(ZuiWindow *w, HMENU sub, const RECT &rc, int openId, BOOL kbd)
{
	RECT a = rc;
	// Top button: the menu aligns to the button's right edge (they sit in the right corner).
	RunMenu(w, sub, a, openId, kbd, kbd, FALSE, 1, TRUE, NULL, NULL);
	w->menuOpen = -1;
	w->hotType = H_NONE;
	Redraw(w);
}

void Activate(ZuiWindow *w, int type, int idx)
{
	const Hit *h = FindHit(w, type, idx);
	switch( type )
	{
	case H_MENU:
		if( h ) OpenBarMenu(w, idx, w->menuKbd);
		break;
	case H_ACTION:
		if( idx >= 0 && idx < (int)w->actions.size() )
		{
			const ActItem &a = w->actions[idx];
			if( a.popup && h ) OpenPopup(w, a.popup, h->rc, 1000 + idx, w->menuKbd);
			else if( a.cmd ) PostMessageW(w->hwnd, WM_COMMAND, MAKEWPARAM(a.cmd, 0), 0);
		}
		break;
	case H_SERVER:
		if( idx >= 0 && idx < (int)w->servers.size() )
		{
			const SrvItem &s = w->servers[idx];
			if( s.cmd ) { PostMessageW(w->hwnd, WM_COMMAND, MAKEWPARAM(s.cmd, 0), 0); break; }
			HWND other = FindWindowW(s.cls.empty() ? NULL : s.cls.c_str(), s.title.empty() ? NULL : s.title.c_str());
			if( other && other != w->hwnd )
			{
				if( IsIconic(other) ) ShowWindow(other, SW_RESTORE);
				SetForegroundWindow(other);
			}
		}
		break;
	case H_FILTER:
		w->filter = idx;
		w->scroll = 0;
		w->newCount = 0;
		w->sel.clear();
		w->anchorSeq = w->cursorSeq = 0;
		Redraw(w);
		break;
	case H_SEARCH:
		w->searchFocus = TRUE;
		Redraw(w);
		break;
	case H_TOEND:
		w->scroll = 0;
		w->newCount = 0;
		Redraw(w);
		break;
	}
}

BOOL Focusable(int type) { return type == H_MENU || type == H_ACTION || type == H_SERVER || type == H_SEARCH || type == H_FILTER; }

void MoveFocus(ZuiWindow *w, BOOL back)
{
	std::vector<const Hit *> list;
	for( size_t i=0; i<w->hits.size(); i++ ) if( Focusable(w->hits[i].type) ) list.push_back(&w->hits[i]);
	if( list.empty() ) return;
	int cur = -1;
	for( size_t i=0; i<list.size(); i++ ) if( list[i]->type == w->focusType && list[i]->idx == w->focusIdx ) cur = (int)i;
	int n = (int)list.size();
	int next = cur < 0 ? (back ? n - 1 : 0) : (cur + (back ? n - 1 : 1)) % n;
	w->focusType = list[next]->type;
	w->focusIdx = list[next]->idx;
	w->kbFocus = TRUE;
	w->logFocus = FALSE;
	w->searchFocus = (w->focusType == H_SEARCH);
	Redraw(w);
}

void ScrollBy(ZuiWindow *w, int lines)
{
	w->scroll += lines;
	if( w->scroll < 0 ) w->scroll = 0;
	int maxScroll = Max(0, w->total - w->rows);
	if( w->scroll > maxScroll ) w->scroll = maxScroll;
	if( w->scroll == 0 ) w->newCount = 0;
	Redraw(w);
}

void ClearSel(ZuiWindow *w)
{
	w->sel.clear();
	w->anchorSeq = w->cursorSeq = 0;
}

void SetSearch(ZuiWindow *w, const std::wstring &s)
{
	w->search = s;
	w->scroll = 0;
	w->newCount = 0;
	ClearSel(w);	// the selection is over the filtered lines: the filter changes, start over
	Redraw(w);
}

//----------------------------------------------------------------------------
// Log: selection and copy
//----------------------------------------------------------------------------

const UINT_PTR LOG_TIMER_DRAG = 0x5A10, LOG_TIMER_TOAST = 0x5A11;
const wchar_t *ZUI_PROP = L"ZoneUi.Window";

// The lines that pass the filter and the search, in log order (indices of w->log).
void BuildVis(ZuiWindow *w, std::vector<int> &vis)
{
	vis.clear();
	if( !w->notice.empty() ) return;
	for( size_t i=0; i<w->log.size(); i++ ) if( PassFilter(w, w->log[i]) ) vis.push_back((int)i);
}

int PosOfSeq(ZuiWindow *w, const std::vector<int> &vis, unsigned long long seq)
{
	if( seq == 0 ) return -1;
	for( size_t i=0; i<vis.size(); i++ ) if( vis[i] < (int)w->log.size() && w->log[vis[i]].seq == seq ) return (int)i;
	return -1;
}

// Line (position in w->vis) under the point, per the last paint. -1: outside the lines.
int LogRowAt(ZuiWindow *w, int x, int y)
{
	const RECT &a = w->logArea;
	if( x < a.left - 10 || x >= a.right + 4 || y < a.top ) return -1;
	if( w->vis.empty() || w->rows <= 0 ) return -1;
	int r = (y - a.top) / LOG_ROW_H;
	int shown = Min((int)w->vis.size() - w->viewFirst, w->rows);
	if( r >= shown ) return -1;
	return w->viewFirst + r;
}

// Selection of the range anchor..pos (positions in vis); additive keeps what was already there.
void SelectRange(ZuiWindow *w, const std::vector<int> &vis, int pos, BOOL additive)
{
	int a = PosOfSeq(w, vis, w->anchorSeq);
	if( a < 0 ) { a = pos; w->anchorSeq = w->log[vis[pos]].seq; }
	if( !additive ) w->sel.clear();
	for( int i=Min(a, pos); i<=Max(a, pos); i++ ) w->sel.insert(w->log[vis[i]].seq);
	w->cursorSeq = w->log[vis[pos]].seq;
}

void EnsureVisible(ZuiWindow *w, int pos, int total)
{
	if( w->rows <= 0 ) return;
	int first = Max(0, total - w->rows - w->scroll);
	if( pos < first ) w->scroll = total - w->rows - pos;
	else if( pos >= first + w->rows ) w->scroll = total - pos - 1;
	if( w->scroll < 0 ) w->scroll = 0;
	if( w->scroll == 0 ) w->newCount = 0;
}

VOID CALLBACK ToastTimer(HWND h, UINT, UINT_PTR id, DWORD)
{
	KillTimer(h, id);
	ZuiWindow *w = (ZuiWindow *)GetPropW(h, ZUI_PROP);
	if( w ) { w->toast.clear(); Redraw(w); }
}

// Text "HH:MM:SS text", one line per line, CRLF, on the clipboard (CF_UNICODETEXT).
void CopyLines(ZuiWindow *w, const std::vector<int> &lines)
{
	if( lines.empty() ) return;
	std::wstring s;
	for( size_t i=0; i<lines.size(); i++ )
	{
		const LogLine &l = w->log[lines[i]];
		if( i ) s += L"\r\n";
		s.append(l.time, 8);
		s += L' ';
		s += l.text;
	}
	if( !OpenClipboard(w->hwnd) ) return;
	EmptyClipboard();
	HGLOBAL g = GlobalAlloc(GMEM_MOVEABLE, (s.size() + 1) * sizeof(wchar_t));
	if( g )
	{
		wchar_t *p = (wchar_t *)GlobalLock(g);
		memcpy(p, s.c_str(), (s.size() + 1) * sizeof(wchar_t));
		GlobalUnlock(g);
		if( SetClipboardData(CF_UNICODETEXT, g) == NULL ) GlobalFree(g);
	}
	CloseClipboard();
	w->toast = Fmt(lines.size() == 1 ? STR.copiedOne : STR.copiedMany, (int)lines.size());
	w->toastUntil = GetTickCount() + 1500;
	SetTimer(w->hwnd, LOG_TIMER_TOAST, 1500, ToastTimer);	// with TIMERPROC: does not go through the host's WndProc
	Redraw(w);
}

void SelectedLines(ZuiWindow *w, std::vector<int> &out)
{
	out.clear();
	for( size_t i=0; i<w->log.size(); i++ ) if( w->sel.count(w->log[i].seq) ) out.push_back((int)i);
}

void CopySelected(ZuiWindow *w)
{
	std::vector<int> lines;
	SelectedLines(w, lines);
	CopyLines(w, lines);
}

void SelectAllVisible(ZuiWindow *w)
{
	std::vector<int> vis;
	BuildVis(w, vis);
	ClearSel(w);
	for( size_t i=0; i<vis.size(); i++ ) w->sel.insert(w->log[vis[i]].seq);
	if( !vis.empty() ) { w->anchorSeq = w->log[vis[0]].seq; w->cursorSeq = w->log[vis.back()].seq; }
	Redraw(w);
}

// Click on a line: plain selects one, Shift extends from the anchor, Ctrl toggles.
void LogClick(ZuiWindow *w, int pos, BOOL ctrl, BOOL shift)
{
	unsigned long long seq = w->log[w->vis[pos]].seq;
	if( shift && w->anchorSeq ) SelectRange(w, w->vis, pos, ctrl);
	else if( ctrl )
	{
		if( w->sel.count(seq) ) w->sel.erase(seq);
		else w->sel.insert(seq);
		w->anchorSeq = w->cursorSeq = seq;
	}
	else
	{
		w->sel.clear();
		w->sel.insert(seq);
		w->anchorSeq = w->cursorSeq = seq;
	}
	Redraw(w);
}

// Drag: the range from the anchor to the line under the mouse; at the edges, scrolls (timer).
void DragTo(ZuiWindow *w, int y)
{
	const RECT &a = w->logArea;
	int bottom = a.top + w->rows * LOG_ROW_H;
	if( y < a.top ) ScrollBy(w, 1);
	else if( y >= bottom ) ScrollBy(w, -1);
	std::vector<int> vis;
	BuildVis(w, vis);
	if( vis.empty() || w->rows <= 0 ) return;
	int total = (int)vis.size();
	int maxScroll = Max(0, total - w->rows);
	if( w->scroll > maxScroll ) w->scroll = maxScroll;
	int first = Max(0, total - w->rows - w->scroll);
	int r = y < a.top ? 0 : (y - a.top) / LOG_ROW_H;
	int shown = Min(total - first, w->rows);
	if( r >= shown ) r = shown - 1;
	SelectRange(w, vis, first + r, FALSE);
	w->vis = vis;
	w->viewFirst = first;
	Redraw(w);
}

VOID CALLBACK DragTimer(HWND h, UINT, UINT_PTR id, DWORD)
{
	ZuiWindow *w = (ZuiWindow *)GetPropW(h, ZUI_PROP);
	if( w == NULL || !w->dragSel ) { KillTimer(h, id); return; }
	POINT pt;
	GetCursorPos(&pt);
	ScreenToClient(h, &pt);
	if( pt.y < w->logArea.top || pt.y >= w->logArea.top + w->rows * LOG_ROW_H ) DragTo(w, pt.y);
}

// Up and down arrows: move the selection (Shift extends).
void MoveCursor(ZuiWindow *w, int dir, BOOL shift)
{
	std::vector<int> vis;
	BuildVis(w, vis);
	if( vis.empty() ) return;
	int total = (int)vis.size();
	int pos = PosOfSeq(w, vis, w->cursorSeq);
	if( pos < 0 )
	{
		int first = Max(0, total - w->rows - w->scroll);
		pos = dir < 0 ? Min(total, first + w->rows) - 1 : first;
	}
	else pos = Max(0, Min(total - 1, pos + dir));
	if( shift && w->anchorSeq ) SelectRange(w, vis, pos, FALSE);
	else
	{
		w->sel.clear();
		w->sel.insert(w->log[vis[pos]].seq);
		w->anchorSeq = w->cursorSeq = w->log[vis[pos]].seq;
	}
	EnsureVisible(w, pos, total);
	Redraw(w);
}

// Right-click on the log: the context menu, in the library's drawn menu.
void LogContextMenu(ZuiWindow *w, int x, int y, int pos)
{
	if( pos >= 0 && pos < (int)w->vis.size() )
	{
		unsigned long long seq = w->log[w->vis[pos]].seq;
		if( !w->sel.count(seq) )
		{
			w->sel.clear();
			w->sel.insert(seq);
			w->anchorSeq = w->cursorSeq = seq;
		}
	}
	else pos = -1;
	Redraw(w);
	UpdateWindow(w->hwnd);

	std::vector<int> vis, selLines, found;
	BuildVis(w, vis);
	SelectedLines(w, selLines);
	if( !w->search.empty() && w->notice.empty() )
	{
		// The current search: the lines with the searched text, under any type filter.
		std::wstring q = w->search;
		CharLowerBuffW(&q[0], (DWORD)q.size());
		for( size_t i=0; i<w->log.size(); i++ ) if( w->log[i].lower.find(q) != std::wstring::npos ) found.push_back((int)i);
	}
	unsigned long long rowSeq = pos >= 0 ? w->log[w->vis[pos]].seq : 0;

	HMENU m = CreatePopupMenu();
	AppendMenuW(m, rowSeq ? MF_STRING : MF_STRING | MF_GRAYED, 1, STR.ctxCopyLine);
	AppendMenuW(m, selLines.empty() ? MF_STRING | MF_GRAYED : MF_STRING, 2, Fmt(STR.ctxCopySelected, (int)selLines.size()).c_str());
	AppendMenuW(m, vis.empty() ? MF_STRING | MF_GRAYED : MF_STRING, 3,
		Fmt(vis.size() == 1 ? STR.ctxCopyVisibleOne : STR.ctxCopyVisibleMany, (int)vis.size()).c_str());
	if( !w->search.empty() )
		AppendMenuW(m, found.empty() ? MF_STRING | MF_GRAYED : MF_STRING, 4,
			Fmt(found.size() == 1 ? STR.ctxCopySearchOne : STR.ctxCopySearchMany, (int)found.size()).c_str());
	AppendMenuW(m, MF_SEPARATOR, 0, NULL);
	AppendMenuW(m, vis.empty() ? MF_STRING | MF_GRAYED : MF_STRING, 5, STR.ctxSelectAll);
	AppendMenuW(m, w->sel.empty() ? MF_STRING | MF_GRAYED : MF_STRING, 6, STR.ctxClearSelection);

	RECT a = { x, y, x, y };
	UINT cmd = 0;
	RunMenu(w, m, a, -2, FALSE, FALSE, FALSE, 3, FALSE, &cmd, NULL);
	w->menuOpen = -1;
	DestroyMenu(m);
	// The log may have moved with the menu open: the lines are found again by sequence number.
	std::vector<int> lines;
	switch( cmd )
	{
	case 1:
		for( size_t i=0; i<w->log.size(); i++ ) if( w->log[i].seq == rowSeq ) lines.push_back((int)i);
		CopyLines(w, lines);
		break;
	case 2: CopySelected(w); break;
	case 3: BuildVis(w, lines); CopyLines(w, lines); break;
	case 4:
		{
			std::wstring q = w->search;
			CharLowerBuffW(&q[0], (DWORD)q.size());
			for( size_t i=0; i<w->log.size(); i++ ) if( w->log[i].lower.find(q) != std::wstring::npos ) lines.push_back((int)i);
			CopyLines(w, lines);
		}
		break;
	case 5: SelectAllVisible(w); break;
	case 6: ClearSel(w); break;
	}
	Redraw(w);
}

void EnsureBuffer(ZuiWindow *w, HDC ref, int W, int H)
{
	if( w->memdc && w->bw == W && w->bh == H ) return;
	if( w->memdc )
	{
		SelectObject(w->memdc, w->oldBmp);
		DeleteObject(w->bmp);
		DeleteDC(w->memdc);
		w->memdc = NULL;
	}
	BITMAPINFO bi;
	ZeroMemory(&bi, sizeof(bi));
	bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
	bi.bmiHeader.biWidth = W;
	bi.bmiHeader.biHeight = -H;
	bi.bmiHeader.biPlanes = 1;
	bi.bmiHeader.biBitCount = 32;
	void *bits = NULL;
	w->memdc = CreateCompatibleDC(ref);
	w->bmp = CreateDIBSection(ref, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
	w->oldBmp = (HBITMAP)SelectObject(w->memdc, w->bmp);
	w->bw = W;
	w->bh = H;
}

void UpdateCollapsed(ZuiWindow *w)
{
	RECT rc;
	GetClientRect(w->hwnd, &rc);
	w->collapsed = (rc.right - rc.left) < w->collapseBelow;
}

// Dark mode: title bar (DWM, documented) and drop-down menus (uxtheme by ordinal,
// undocumented: only on Windows 10 1903+, and if missing nothing happens).
void DarkMode(HWND hWnd)
{
	typedef HRESULT (WINAPI *PDwmSetWindowAttribute)(HWND, DWORD, LPCVOID, DWORD);
	HMODULE dwm = LoadLibraryW(L"dwmapi.dll");
	if( dwm )
	{
		PDwmSetWindowAttribute set = (PDwmSetWindowAttribute)GetProcAddress(dwm, "DwmSetWindowAttribute");
		if( set )
		{
			BOOL on = TRUE;
			if( set(hWnd, 20, &on, sizeof(on)) != S_OK ) set(hWnd, 19, &on, sizeof(on));	// DWMWA_USE_IMMERSIVE_DARK_MODE
			COLORREF cap = C_LOG_BG, txt = C_TEXT;
			set(hWnd, 35, &cap, sizeof(cap));	// DWMWA_CAPTION_COLOR (Windows 11)
			set(hWnd, 36, &txt, sizeof(txt));	// DWMWA_TEXT_COLOR
		}
	}

	typedef LONG (WINAPI *PRtlGetVersion)(OSVERSIONINFOW *);
	HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
	PRtlGetVersion rtl = ntdll ? (PRtlGetVersion)GetProcAddress(ntdll, "RtlGetVersion") : NULL;
	OSVERSIONINFOW vi;
	ZeroMemory(&vi, sizeof(vi));
	vi.dwOSVersionInfoSize = sizeof(vi);
	if( rtl == NULL || rtl(&vi) != 0 || vi.dwMajorVersion < 10 || vi.dwBuildNumber < 18362 ) return;
	HMODULE ux = LoadLibraryW(L"uxtheme.dll");
	if( ux == NULL ) return;
	typedef int (WINAPI *PSetPreferredAppMode)(int);
	typedef void (WINAPI *PFlushMenuThemes)();
	typedef BOOL (WINAPI *PAllowDarkModeForWindow)(HWND, BOOL);
	PSetPreferredAppMode setMode = (PSetPreferredAppMode)GetProcAddress(ux, MAKEINTRESOURCEA(135));
	PFlushMenuThemes flush = (PFlushMenuThemes)GetProcAddress(ux, MAKEINTRESOURCEA(136));
	PAllowDarkModeForWindow allow = (PAllowDarkModeForWindow)GetProcAddress(ux, MAKEINTRESOURCEA(133));
	if( allow ) allow(hWnd, TRUE);
	if( setMode ) setMode(2);	// ForceDark
	if( flush ) flush();
}

//----------------------------------------------------------------------------
// Faixa legada
//----------------------------------------------------------------------------

// Font, colors and origin of the band's DC (CS_OWNDC: the DC keeps everything between one GetDC and the next).
void StripSetup(ZuiWindow *w)
{
	if( w->stripFont ) DeleteObject(w->stripFont);
	if( w->stripBrush ) DeleteObject(w->stripBrush);
	w->stripFont = FontMono(12);
	w->stripBrush = CreateSolidBrush(C_LOG_BG);
	HDC dc = GetDC(w->strip);
	SelectObject(dc, w->stripFont);
	SetTextColor(dc, C_SUBTEXT);
	SetBkColor(dc, C_LOG_BG);
	SetBkMode(dc, OPAQUE);
	SetWindowOrgEx(dc, w->stripOx, w->stripOy, NULL);
	ReleaseDC(w->strip, dc);
}

// The theme changed since the last paint: rebuilds fonts, brushes, the band and the title bar.
void ThemeRefresh(ZuiWindow *w)
{
	if( w->themeGen == Th().gen ) return;
	w->themeGen = Th().gen;
	FontsDestroy(w->f);
	FontsCreate(w->f);
	if( w->dotBrush ) DeleteObject(w->dotBrush);
	w->dotBrush = DotBrush();
	if( w->strip ) { StripSetup(w); InvalidateRect(w->strip, NULL, TRUE); }
	DarkMode(w->hwnd);
}

void StripClear(HWND h, HDC dc)
{
	ZuiWindow *w = (ZuiWindow *)GetWindowLongPtrW(h, GWLP_USERDATA);
	RECT rc;
	GetClientRect(h, &rc);
	POINT org = { 0, 0 };
	GetWindowOrgEx(dc, &org);
	OffsetRect(&rc, org.x, org.y);
	FillRect(dc, &rc, w && w->stripBrush ? w->stripBrush : (HBRUSH)GetStockObject(BLACK_BRUSH));
}

LRESULT CALLBACK StripProc(HWND h, UINT m, WPARAM wp, LPARAM lp)
{
	switch( m )
	{
	case WM_ERASEBKGND:
		return 1;
	case WM_PAINT:
		{
			PAINTSTRUCT ps;
			HDC dc = BeginPaint(h, &ps);
			StripClear(h, dc);
			ZuiWindow *w = (ZuiWindow *)GetWindowLongPtrW(h, GWLP_USERDATA);
			if( w && !w->stripPainted && !w->stripPlaceholder.empty() )
			{
				// Until the first legacy paint: the notice, in gray, in place of the text.
				COLORREF old = SetTextColor(dc, C_TIME);
				TextOutW(dc, w->stripOx + 12, w->stripOy + 6, w->stripPlaceholder.c_str(), (int)w->stripPlaceholder.size());
				SetTextColor(dc, old);
			}
			EndPaint(h, &ps);
		}
		return 0;
	}
	return DefWindowProcW(h, m, wp, lp);
}

} // namespace

//----------------------------------------------------------------------------
// API
//----------------------------------------------------------------------------

void ZuiThemeDefaults(ZuiTheme *t)
{
	ZeroMemory(t, sizeof(*t));
	t->brandLeft		= L"Zone";
	t->brandRight		= L"Emu";

	t->sidebar			= Hex(0x083575);	// Marine
	t->sideActive		= Hex(0x0F4593);
	t->sideHover		= Hex(0x0C3D84);
	t->sideCard			= Hex(0x0A3C83);
	t->sideText			= Hex(0xDCE6F5);
	t->sideMuted		= Hex(0xB9CDEB);
	t->sideCardText		= Hex(0xC7D8F2);
	t->sideLine			= Hex(0x2A5BA3);
	t->brandAccent		= Hex(0x7DB4F5);
	t->textStrong		= Hex(0xFFFFFF);

	t->bg				= Hex(0x1B1F28);	// Grafite escuro
	t->dot				= Hex(0x2E3442);
	t->border			= Hex(0x2E3442);
	t->shape			= Hex(0x3A4560);
	t->card				= Hex(0x232833);
	t->cardHover		= Hex(0x2B3140);
	t->cardBorder		= Hex(0x333A48);
	t->btnBorder		= Hex(0x3A4152);
	t->btnBorderHot		= Hex(0x566079);
	t->logBg			= Hex(0x171A22);
	t->scroll			= Hex(0x3A4152);

	t->accent			= Hex(0x4894EF);	// Azul
	t->accentHover		= Hex(0x62A3F2);
	t->primaryText		= Hex(0x0B1A33);
	t->pillOnBg			= Hex(0x1D2D47);
	t->pillOnText		= Hex(0xCFE2FB);

	t->text				= Hex(0xEEF1F6);
	t->subtext			= Hex(0xA9B1C1);
	t->time				= Hex(0x7F889A);
	t->logText			= Hex(0xCDD3DE);

	t->error			= Hex(0xF5A3A3);
	t->warning			= Hex(0xF0C987);
	t->event			= Hex(0x8DBDF6);
	t->okText			= Hex(0x9FE3C1);
	t->okDot			= Hex(0x3FC98A);

	t->symbolKind		= ZUI_SYMBOL_VECTOR;
	t->symbolColor		= Hex(0x4894EF);
	t->headerShapes		= TRUE;
}

namespace {

const wchar_t *Keep(std::wstring &store, const wchar_t *s)
{
	if( s == NULL ) return NULL;
	store = s;
	return store.c_str();
}

} // namespace

void ZuiSetTheme(const ZuiTheme *theme)
{
	ThemeStore &s = Th();
	ZuiTheme t;
	if( theme ) t = *theme;
	else ZuiThemeDefaults(&t);
	t.brandLeft = Keep(s.brandL, t.brandLeft);
	t.brandRight = Keep(s.brandR, t.brandRight);
	// A numeric ID (MAKEINTRESOURCE) is not text: passes straight through.
	if( t.symbolResName && !IS_INTRESOURCE(t.symbolResName) ) t.symbolResName = Keep(s.resName, t.symbolResName);
	if( t.symbolResType && !IS_INTRESOURCE(t.symbolResType) ) t.symbolResType = Keep(s.resType, t.symbolResType);
	t.symbolFile = Keep(s.file, t.symbolFile);
	t.fontBrand = Keep(s.fBrand, t.fontBrand);
	t.fontUi = Keep(s.fUi, t.fontUi);
	t.fontUiSemibold = Keep(s.fUiSB, t.fontUiSemibold);
	t.fontMono = Keep(s.fMono, t.fontMono);
	t.fontCjk = Keep(s.fCjk, t.fontCjk);
	if( t.symbolPolys && t.symbolPolyCount > 0 )
	{
		s.polys.assign(t.symbolPolys, t.symbolPolys + t.symbolPolyCount * 8);
		t.symbolPolys = &s.polys[0];
	}
	else
	{
		t.symbolPolys = NULL;
		t.symbolPolyCount = 0;
	}
	s.t = t;
	s.gen++;
	delete s.img;
	s.img = NULL;
	s.imgTried = FALSE;
	s.imgBytes.clear();
}

const ZuiTheme *ZuiGetTheme() { return &Th().t; }

//----------------------------------------------------------------------------
// Idioma
//----------------------------------------------------------------------------

namespace
{

int		g_lang = ZUI_LANG_EN;
BOOL	g_langLoaded = FALSE;
ZuiLanguageCallback	g_langCb = NULL;
void *	g_langCtx = NULL;
HMENU	g_langMenu = NULL;

const wchar_t *LANG_CODE[ZUI_LANG_COUNT] = { L"en", L"pt", L"es", L"vi" };
const wchar_t *LANG_LABEL[ZUI_LANG_COUNT] = { L"EN", L"PT", L"ES", L"VI" };
const wchar_t *LANG_NAME[ZUI_LANG_COUNT] = { L"English", L"Português", L"Español", L"Tiếng Việt" };

struct TrEntry { UINT key; BOOL popup; std::wstring t[ZUI_LANG_COUNT]; };

std::vector<TrEntry> &MenuTrs()
{
	static std::vector<TrEntry> *v = NULL;
	if( v == NULL ) v = new std::vector<TrEntry>();
	return *v;
}

std::vector<ZuiWindow *> &Wins()
{
	static std::vector<ZuiWindow *> *v = NULL;
	if( v == NULL ) v = new std::vector<ZuiWindow *>();
	return *v;
}

std::wstring LangIni()
{
	wchar_t path[MAX_PATH] = { 0 };
	GetModuleFileNameW(NULL, path, MAX_PATH);
	wchar_t *slash = wcsrchr(path, L'\\');
	if( slash ) *(slash + 1) = 0; else path[0] = 0;
	return std::wstring(path) + L"ZoneUi.ini";
}

void LangLoad()
{
	if( g_langLoaded ) return;
	g_langLoaded = TRUE;
	wchar_t v[16] = { 0 };
	GetPrivateProfileStringW(L"ZoneUi", L"Language", L"en", v, 15, LangIni().c_str());
	for( int i=0; i<ZUI_LANG_COUNT; i++ ) if( _wcsicmp(v, LANG_CODE[i]) == 0 ) g_lang = i;
}

HMENU LangMenu()
{
	if( g_langMenu == NULL )
	{
		g_langMenu = CreatePopupMenu();
		for( int i=0; i<ZUI_LANG_COUNT; i++ ) AppendMenuW(g_langMenu, MF_STRING, ZUI_CMD_LANG_FIRST + i, LANG_NAME[i]);
	}
	for( int i=0; i<ZUI_LANG_COUNT; i++ )
		CheckMenuItem(g_langMenu, ZUI_CMD_LANG_FIRST + i, MF_BYCOMMAND | (i == g_lang ? MF_CHECKED : MF_UNCHECKED));
	return g_langMenu;
}

// Regular item (not separator) with ID cmd? Separator also has ID 0, and some hosts have command 0.
BOOL IsItemId(HMENU menu, int pos, UINT cmd)
{
	if( GetMenuItemID(menu, pos) != cmd ) return FALSE;
	MENUITEMINFOW mi;
	ZeroMemory(&mi, sizeof(mi));
	mi.cbSize = sizeof(mi);
	mi.fMask = MIIM_FTYPE;
	if( !GetMenuItemInfoW(menu, pos, TRUE, &mi) ) return FALSE;
	return (mi.fType & MFT_SEPARATOR) == 0;
}

// Does the menu (or any submenu of it) have the item with ID cmd?
BOOL MenuHasId(HMENU menu, UINT cmd)
{
	int n = menu ? GetMenuItemCount(menu) : 0;
	for( int i=0; i<n; i++ )
	{
		HMENU sub = GetSubMenu(menu, i);
		if( sub ) { if( MenuHasId(sub, cmd) ) return TRUE; }
		else if( IsItemId(menu, i, cmd) ) return TRUE;
	}
	return FALSE;
}

// Changes the text of the item with ID cmd in menu and in any submenu of it.
BOOL SetMenuTextById(HMENU menu, UINT cmd, const wchar_t *text)
{
	int n = menu ? GetMenuItemCount(menu) : 0;
	BOOL any = FALSE;
	for( int i=0; i<n; i++ )
	{
		HMENU sub = GetSubMenu(menu, i);
		if( sub ) { if( SetMenuTextById(sub, cmd, text) ) any = TRUE; continue; }
		if( !IsItemId(menu, i, cmd) ) continue;
		MENUITEMINFOW mi;
		ZeroMemory(&mi, sizeof(mi));
		mi.cbSize = sizeof(mi);
		mi.fMask = MIIM_STRING;
		mi.dwTypeData = (LPWSTR)text;
		SetMenuItemInfoW(menu, i, TRUE, &mi);
		any = TRUE;
	}
	return any;
}

void ApplyMenuTr(ZuiWindow *w);
void RebuildActions(ZuiWindow *w);
UINT TileMsg();

} // namespace

const wchar_t *ZuiTr(const wchar_t *en, const wchar_t *pt, const wchar_t *es, const wchar_t *vi)
{
	const wchar_t *t[ZUI_LANG_COUNT] = { en, pt, es, vi };
	const wchar_t *r = t[g_lang];
	return (r && *r) ? r : (en ? en : L"");
}

int ZuiGetLanguage() { return g_lang; }

void ZuiSetLanguageCallback(ZuiLanguageCallback cb, void *ctx)
{
	g_langCb = cb;
	g_langCtx = ctx;
}

static void MenuTrAdd(UINT key, BOOL popup, const wchar_t *en, const wchar_t *pt, const wchar_t *es, const wchar_t *vi)
{
	std::vector<TrEntry> &v = MenuTrs();
	TrEntry *e = NULL;
	for( size_t i=0; i<v.size(); i++ ) if( v[i].key == key && v[i].popup == popup ) e = &v[i];
	if( e == NULL ) { v.push_back(TrEntry()); e = &v.back(); }
	e->key = key;
	e->popup = popup;
	const wchar_t *t[ZUI_LANG_COUNT] = { en, pt, es, vi };
	for( int i=0; i<ZUI_LANG_COUNT; i++ ) e->t[i] = (t[i] && *t[i]) ? t[i] : (en ? en : L"");
	for( size_t i=0; i<Wins().size(); i++ ) ApplyMenuTr(Wins()[i]);
}

void ZuiMenuTr(UINT cmd, const wchar_t *en, const wchar_t *pt, const wchar_t *es, const wchar_t *vi)
{
	MenuTrAdd(cmd, FALSE, en, pt, es, vi);
}

void ZuiMenuTrPopup(UINT cmdInside, const wchar_t *en, const wchar_t *pt, const wchar_t *es, const wchar_t *vi)
{
	MenuTrAdd(cmdInside, TRUE, en, pt, es, vi);
}

void ZuiStringsDefaults(ZuiStrings *s)
{
	ZeroMemory(s, sizeof(*s));
#define ZT(en, pt, es, vi)	ZuiTr(L##en, L##pt, L##es, L##vi)
	s->navCaption			= ZT("SERVERS", "SERVIDORES", "SERVIDORES", "MÁY CHỦ");
	s->title				= ZT("Overview", "Visão geral", "Resumen", "Tổng quan");
	s->logTitle				= ZT("Log", "Log", "Registro", "Nhật ký");
	s->filterAll			= ZT("All", "Tudo", "Todo", "Tất cả");
	s->filterErrors			= ZT("Errors %d", "Erros %d", "Errores %d", "Lỗi %d");
	s->filterWarnings		= ZT("Warnings %d", "Avisos %d", "Avisos %d", "Cảnh báo %d");
	s->searchPlaceholder	= ZT("Search the log", "Buscar no log", "Buscar en el registro", "Tìm trong nhật ký");
	s->logEmpty				= ZT("No log lines yet.", "Sem linhas no log ainda.", "Aún no hay líneas en el registro.", "Chưa có dòng nhật ký nào.");
	s->logNoMatch			= ZT("Nothing matches this filter.", "Nada encontrado com este filtro.", "Nada coincide con este filtro.", "Không có dòng nào khớp với bộ lọc này.");
	s->toEndOne				= ZT("Go to end · 1 new line", "Ir para o fim · 1 linha nova", "Ir al final · 1 línea nueva", "Xuống cuối · 1 dòng mới");
	s->toEndMany			= ZT("Go to end · %d new lines", "Ir para o fim · %d linhas novas", "Ir al final · %d líneas nuevas", "Xuống cuối · %d dòng mới");
	s->copiedOne			= ZT("1 line copied", "1 linha copiada", "1 línea copiada", "Đã sao chép 1 dòng");
	s->copiedMany			= ZT("%d lines copied", "%d linhas copiadas", "%d líneas copiadas", "Đã sao chép %d dòng");
	s->ctxCopyLine			= ZT("Copy line", "Copiar linha", "Copiar línea", "Sao chép dòng");
	s->ctxCopySelected		= ZT("Copy selected (%d)\tCtrl+C", "Copiar selecionadas (%d)\tCtrl+C", "Copiar seleccionadas (%d)\tCtrl+C", "Sao chép dòng đã chọn (%d)\tCtrl+C");
	s->ctxCopyVisibleOne	= ZT("Copy everything visible (1 line)", "Copiar tudo o que está visível (1 linha)", "Copiar todo lo visible (1 línea)", "Sao chép mọi dòng đang hiển thị (1 dòng)");
	s->ctxCopyVisibleMany	= ZT("Copy everything visible (%d lines)", "Copiar tudo o que está visível (%d linhas)", "Copiar todo lo visible (%d líneas)", "Sao chép mọi dòng đang hiển thị (%d dòng)");
	s->ctxCopySearchOne		= ZT("Copy current search (1 line)", "Copiar a busca atual (1 linha)", "Copiar la búsqueda actual (1 línea)", "Sao chép kết quả tìm kiếm (1 dòng)");
	s->ctxCopySearchMany	= ZT("Copy current search (%d lines)", "Copiar a busca atual (%d linhas)", "Copiar la búsqueda actual (%d líneas)", "Sao chép kết quả tìm kiếm (%d dòng)");
	s->ctxSelectAll			= ZT("Select all\tCtrl+A", "Selecionar tudo\tCtrl+A", "Seleccionar todo\tCtrl+A", "Chọn tất cả\tCtrl+A");
	s->ctxClearSelection	= ZT("Clear selection\tEsc", "Limpar seleção\tEsc", "Quitar selección\tEsc", "Bỏ chọn\tEsc");
	s->aboutCredits			= ZT("Credits", "Créditos", "Créditos", "Ghi công");
	s->aboutCopied			= ZT("Copied to clipboard", "Copiado para a área de transferência", "Copiado al portapapeles", "Đã sao chép vào bộ nhớ tạm");
	s->aboutOk				= L"OK";
	s->aboutWindowTitle		= L"About";	// seen only by automation: the same in all languages
#undef ZT
}

void ZuiSetStrings(const ZuiStrings *strings)
{
	StringsStore &st = Str();
	ZuiStrings def;
	ZuiStringsDefaults(&def);
	ZuiStrings in = strings ? *strings : def;
	// The fields are all const wchar_t *, in sequence: copies each one (NULL: the default).
	const size_t n = sizeof(ZuiStrings) / sizeof(const wchar_t *);
	const wchar_t **src = (const wchar_t **)&in;
	const wchar_t **dflt = (const wchar_t **)&def;
	const wchar_t **dst = (const wchar_t **)&st.s;
	std::vector<std::wstring> keep(n);
	for( size_t i=0; i<n; i++ ) keep[i] = src[i] ? src[i] : dflt[i];
	st.keep.swap(keep);
	for( size_t i=0; i<n; i++ ) dst[i] = st.keep[i].c_str();
	// Open windows repaint with the new texts on the next ZuiInvalidate.
}

BOOL ZuiInit(HINSTANCE hResInst)
{
	if( !g_gdipOk )
	{
		Gdiplus::GdiplusStartupInput in;
		g_gdipOk = Gdiplus::GdiplusStartup(&g_gdipToken, &in, NULL) == Gdiplus::Ok;
	}
	if( !g_langLoaded )
	{
		LangLoad();
		ZuiSetStrings(NULL);	// the default texts in the ZoneUi.ini language
	}
	LoadFontRes(hResInst, ZUI_IDR_FONT_POPPINS_SEMIBOLD, FONT_POPPINS_SB);
	LoadFontRes(hResInst, ZUI_IDR_FONT_PLEX_REGULAR, FONT_PLEX);
	LoadFontRes(hResInst, ZUI_IDR_FONT_PLEX_SEMIBOLD, FONT_PLEX_SB);
	LoadFontRes(hResInst, ZUI_IDR_FONT_JBMONO_REGULAR, FONT_MONO);
	return g_gdipOk;
}

void ZuiShutdown()
{
	for( int i=0; i<FONT_COUNT; i++ )
	{
		if( g_fontHandle[i] ) RemoveFontMemResourceEx(g_fontHandle[i]);
		g_fontHandle[i] = NULL;
		g_fontOk[i] = FALSE;
	}
	// The symbol image belongs to GDI+: goes away before it (and reloads if there is a new ZuiInit).
	delete Th().img;
	Th().img = NULL;
	Th().imgTried = FALSE;
	Th().imgBytes.clear();
	if( g_gdipOk ) Gdiplus::GdiplusShutdown(g_gdipToken);
	g_gdipOk = FALSE;
}

void ZuiConfigDefaults(ZuiConfig *cfg)
{
	ZeroMemory(cfg, sizeof(*cfg));
	cfg->brandLeft		= NULL;		// a marca do tema
	cfg->brandRight		= NULL;
	cfg->navCaption		= STR.navCaption;
	cfg->title			= STR.title;
	cfg->subtitle		= L"";
	cfg->logTitle		= STR.logTitle;
	cfg->detachMenu		= TRUE;
	cfg->minWidth		= 780;
	cfg->minHeight		= 540;
	cfg->collapseBelow	= 1040;
	cfg->showLanguage	= TRUE;
	cfg->tileSlot		= -1;
}

ZuiWindow *ZuiAttach(HWND hWnd, const ZuiConfig *cfg)
{
	if( hWnd == NULL || !g_gdipOk ) return NULL;
	ZuiConfig def;
	if( cfg == NULL ) { ZuiConfigDefaults(&def); cfg = &def; }

	ZuiWindow *w = new ZuiWindow();
	w->hwnd = hWnd;
	w->brandOwn = cfg->brandLeft != NULL || cfg->brandRight != NULL;
	w->brandL = cfg->brandLeft ? cfg->brandLeft : L"";
	w->brandR = cfg->brandRight ? cfg->brandRight : L"";
	w->navCaption = cfg->navCaption ? cfg->navCaption : L"";
	w->title = cfg->title ? cfg->title : L"";
	w->subtitle = cfg->subtitle ? cfg->subtitle : L"";
	w->logTitle = cfg->logTitle ? cfg->logTitle : STR.logTitle;
	w->minW = cfg->minWidth;
	w->minH = cfg->minHeight;
	w->collapseBelow = cfg->collapseBelow;
	w->menu = GetMenu(hWnd);
	w->menuDetached = FALSE;
	if( cfg->detachMenu && w->menu )
	{
		SetMenu(hWnd, NULL);
		w->menuDetached = TRUE;
	}
	else if( !cfg->detachMenu ) w->menu = NULL;
	w->nErr = w->nWarn = 0;
	w->filter = 0;
	w->scroll = 0;
	w->searchFocus = FALSE;
	w->hotType = w->pressType = w->focusType = H_NONE;
	w->hotIdx = w->pressIdx = w->focusIdx = -1;
	w->kbFocus = w->tracking = FALSE;
	w->menuOpen = -1;
	w->menuKbd = FALSE;
	w->menuRun = NULL;
	w->memdc = NULL;
	w->bmp = w->oldBmp = NULL;
	w->bw = w->bh = 0;
	w->themeGen = Th().gen;
	FontsCreate(w->f);
	w->dotBrush = DotBrush();
	w->strip = NULL;
	SetRectEmpty(&w->stripRc);
	w->stripFont = NULL;
	w->stripBrush = NULL;
	w->stripPainted = FALSE;
	w->rows = w->total = 0;
	w->dragThumb = FALSE;
	w->collapsed = FALSE;
	w->nextSeq = 1;
	w->anchorSeq = w->cursorSeq = 0;
	w->logFocus = w->dragSel = FALSE;
	w->viewFirst = 0;
	w->newCount = 0;
	w->toastUntil = 0;
	w->contentMode = ZUI_CONTENT_DEFAULT;
	w->contentLogH = 0;
	SetRectEmpty(&w->contentRc);
	w->contentCb = NULL;
	w->contentCtx = NULL;
	SetPropW(hWnd, ZUI_PROP, (HANDLE)w);

	// The legacy strip is a child window: the parent does not paint over it.
	SetWindowLongPtrW(hWnd, GWL_STYLE, GetWindowLongPtrW(hWnd, GWL_STYLE) | WS_CLIPCHILDREN);
	DarkMode(hWnd);
	if( THM.icon )
	{
		SendMessageW(hWnd, WM_SETICON, ICON_BIG, (LPARAM)THM.icon);
		SendMessageW(hWnd, WM_SETICON, ICON_SMALL, (LPARAM)(THM.iconSmall ? THM.iconSmall : THM.icon));
	}

	if( cfg->initialWidth > 0 && cfg->initialHeight > 0 )
	{
		RECT rc = { 0, 0, cfg->initialWidth, cfg->initialHeight };
		AdjustWindowRectEx(&rc, (DWORD)GetWindowLongPtrW(hWnd, GWL_STYLE), GetMenu(hWnd) != NULL, (DWORD)GetWindowLongPtrW(hWnd, GWL_EXSTYLE));
		RECT work;
		SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
		int ww = rc.right - rc.left, wh = rc.bottom - rc.top;
		if( ww <= work.right - work.left && wh <= work.bottom - work.top )
		{
			RECT cur;
			GetWindowRect(hWnd, &cur);
			int x = cur.left, y = cur.top;
			if( x + ww > work.right ) x = work.right - ww;
			if( y + wh > work.bottom ) y = work.bottom - wh;
			if( x < work.left ) x = work.left;
			if( y < work.top ) y = work.top;
			SetWindowPos(hWnd, NULL, x, y, ww, wh, SWP_NOZORDER | SWP_NOACTIVATE);
		}
	}
	w->showLang = cfg->showLanguage;
	w->tileSlot = cfg->tileSlot;
	if( w->tileSlot >= 0 ) PostMessageW(hWnd, TileMsg(), 0, 0);
	Wins().push_back(w);
	ApplyMenuTr(w);
	RebuildActions(w);
	UpdateCollapsed(w);
	return w;
}

void ZuiInvalidate(ZuiWindow *w)
{
	if( w ) Redraw(w);
}

namespace
{

void ApplyMenuTr(ZuiWindow *w)
{
	if( w == NULL || w->menu == NULL ) return;
	std::vector<TrEntry> &v = MenuTrs();
	for( size_t i=0; i<v.size(); i++ )
	{
		const wchar_t *text = v[i].t[g_lang].c_str();
		if( v[i].popup )
		{
			int n = GetMenuItemCount(w->menu);
			for( int k=0; k<n; k++ )
			{
				HMENU sub = GetSubMenu(w->menu, k);
				if( sub == NULL || !MenuHasId(sub, v[i].key) ) continue;
				MENUITEMINFOW mi;
				ZeroMemory(&mi, sizeof(mi));
				mi.cbSize = sizeof(mi);
				mi.fMask = MIIM_STRING;
				mi.dwTypeData = (LPWSTR)text;
				SetMenuItemInfoW(w->menu, k, TRUE, &mi);
				break;
			}
		}
		else SetMenuTextById(w->menu, v[i].key, text);
	}
}

// The host buttons and, last (the rightmost), the language one.
void RebuildActions(ZuiWindow *w)
{
	if( w == NULL ) return;
	w->actions = w->hostActions;
	if( w->showLang )
	{
		ActItem a;
		a.label = LANG_LABEL[g_lang];
		a.cmd = 0;
		a.popup = LangMenu();
		a.primary = FALSE;
		w->actions.push_back(a);
	}
}

} // namespace

void ZuiSetLanguage(int lang)
{
	if( lang < 0 || lang >= ZUI_LANG_COUNT ) return;
	g_langLoaded = TRUE;
	g_lang = lang;
	ZuiSetStrings(NULL);
	LangMenu();
	WritePrivateProfileStringW(L"ZoneUi", L"Language", LANG_CODE[lang], LangIni().c_str());
	for( size_t i=0; i<Wins().size(); i++ )
	{
		ApplyMenuTr(Wins()[i]);
		RebuildActions(Wins()[i]);
	}
	if( g_langCb ) g_langCb(lang, g_langCtx);
	for( size_t i=0; i<Wins().size(); i++ ) ZuiInvalidate(Wins()[i]);
}

void ZuiSetNavCaption(ZuiWindow *w, const wchar_t *s) { if( w ) w->navCaption = s ? s : L""; }
void ZuiSetLogTitle(ZuiWindow *w, const wchar_t *s) { if( w ) w->logTitle = s ? s : L""; }

void ZuiSetSubtitle(ZuiWindow *w, const wchar_t *s) { if( w ) w->subtitle = s ? s : L""; }
void ZuiSetTitle(ZuiWindow *w, const wchar_t *s) { if( w ) w->title = s ? s : L""; }

void ZuiSetServers(ZuiWindow *w, const ZuiServerItem *items, int count)
{
	if( !w ) return;
	w->servers.clear();
	for( int i=0; i<count; i++ )
	{
		SrvItem s;
		s.name = items[i].name ? items[i].name : L"";
		s.status = items[i].status ? items[i].status : L"";
		s.cls = items[i].wndClass ? items[i].wndClass : L"";
		s.title = items[i].wndTitle ? items[i].wndTitle : L"";
		s.state = items[i].state;
		s.level = items[i].level;
		s.current = items[i].current;
		s.cmd = items[i].cmd;
		w->servers.push_back(s);
	}
}

void ZuiSetCards(ZuiWindow *w, const ZuiCard *cards, int count)
{
	if( !w ) return;
	w->cards.clear();
	for( int i=0; i<count && i<ZUI_MAX_CARDS; i++ )
	{
		CardItem c;
		c.label = cards[i].label ? cards[i].label : L"";
		c.value = cards[i].value ? cards[i].value : L"";
		c.accent = cards[i].accent ? cards[i].accent : L"";
		c.smallTxt = cards[i].smallValue;
		if( cards[i].spark && cards[i].sparkCount > 0 ) c.spark.assign(cards[i].spark, cards[i].spark + cards[i].sparkCount);
		w->cards.push_back(c);
	}
	UpdateContent(w);
}

void ZuiSetActions(ZuiWindow *w, const ZuiAction *actions, int count)
{
	if( !w ) return;
	w->hostActions.clear();
	for( int i=0; i<count; i++ )
	{
		ActItem a;
		a.label = actions[i].label ? actions[i].label : L"";
		a.cmd = actions[i].cmd;
		a.popup = actions[i].popup;
		a.primary = actions[i].primary;
		w->hostActions.push_back(a);
	}
	RebuildActions(w);
}

void ZuiSetFooter(ZuiWindow *w, const wchar_t *label, const wchar_t *value, const wchar_t *line2)
{
	if( !w ) return;
	w->footLabel = label ? label : L"";
	w->footValue = value ? value : L"";
	w->footLine2 = line2 ? line2 : L"";
}

void ZuiSetMenu(ZuiWindow *w, HMENU menu) { if( w ) { w->menu = menu; UpdateContent(w); } }
HMENU ZuiGetMenu(ZuiWindow *w) { return w ? w->menu : NULL; }

void ZuiSetContent(ZuiWindow *w, int mode, int logHeight)
{
	if( !w ) return;
	w->contentMode = (mode == ZUI_CONTENT_HOST) ? ZUI_CONTENT_HOST : ZUI_CONTENT_DEFAULT;
	w->contentLogH = logHeight > 0 ? logHeight : 0;
	UpdateContent(w);
	Redraw(w);
}

BOOL ZuiGetContentRect(ZuiWindow *w, RECT *rc)
{
	if( rc ) SetRectEmpty(rc);
	if( !w || !rc ) return FALSE;
	ContentRect(w, rc);
	return !IsRectEmpty(rc);
}

void ZuiSetContentCallback(ZuiWindow *w, ZuiContentCallback cb, void *ctx)
{
	if( !w ) return;
	w->contentCb = cb;
	w->contentCtx = ctx;
	if( cb && !IsRectEmpty(&w->contentRc) ) cb(w, &w->contentRc, ctx);
}

void ZuiLogAdd(ZuiWindow *w, int kind, const SYSTEMTIME *time, const wchar_t *text)
{
	if( !w || !text ) return;
	SYSTEMTIME now;
	if( time == NULL ) { GetLocalTime(&now); time = &now; }
	LogLine l;
	swprintf_s(l.time, L"%02d:%02d:%02d", time->wHour, time->wMinute, time->wSecond);
	l.text = text;
	for( size_t i=0; i<l.text.size(); i++ ) if( l.text[i] < 32 ) l.text[i] = L' ';
	l.lower = l.text;
	if( !l.lower.empty() ) CharLowerBuffW(&l.lower[0], (DWORD)l.lower.size());
	l.kind = kind;
	l.seq = w->nextSeq++;
	if( kind == ZUI_LOG_ERROR ) w->nErr++;
	if( kind == ZUI_LOG_WARNING ) w->nWarn++;
	// Keeps the view still if the user scrolled up or has lines selected.
	if( (w->scroll > 0 || !w->sel.empty()) && w->notice.empty() && PassFilter(w, l) )
	{
		w->scroll++;
		w->newCount++;
	}
	w->log.push_back(l);
	while( w->log.size() > ZUI_LOG_MAX )
	{
		if( w->log.front().kind == ZUI_LOG_ERROR ) w->nErr--;
		if( w->log.front().kind == ZUI_LOG_WARNING ) w->nWarn--;
		w->log.pop_front();
	}
	// The selection of lines that left the start of the log goes with them.
	if( !w->sel.empty() && !w->log.empty() ) w->sel.erase(w->sel.begin(), w->sel.lower_bound(w->log.front().seq));
}

void ZuiLogAddA(ZuiWindow *w, int kind, const SYSTEMTIME *time, const char *text, UINT codePage)
{
	if( !w || !text ) return;
	// Long lines are cut (with "..."), not dropped: the old fixed 1024 buffer made
	// MultiByteToWideChar fail and the whole line vanished.
	const size_t kMax = 4096;
	size_t len = strlen(text);
	const bool cortada = len > kMax;
	if( cortada ) len = kMax;
	std::wstring buf;
	UINT cp = codePage;
	int n = MultiByteToWideChar(cp, 0, text, (int)len, nullptr, 0);
	if( n <= 0 ) { cp = CP_ACP; n = MultiByteToWideChar(cp, 0, text, (int)len, nullptr, 0); }
	if( n <= 0 ) return;
	buf.resize((size_t)n);
	n = MultiByteToWideChar(cp, 0, text, (int)len, &buf[0], n);
	if( n <= 0 ) return;
	buf.resize((size_t)n);
	if( cortada ) buf += L"...";
	ZuiLogAdd(w, kind, time, buf.c_str());
}

void ZuiLogClear(ZuiWindow *w)
{
	if( !w ) return;
	w->log.clear();
	w->nErr = w->nWarn = 0;
	w->scroll = 0;
	w->newCount = 0;
	ClearSel(w);
}

void ZuiLogSetNotice(ZuiWindow *w, const wchar_t *notice)
{
	if( w ) w->notice = notice ? notice : L"";
}

HWND ZuiCreateLegacyStrip(ZuiWindow *w, int originX, int originY)
{
	if( !w ) return NULL;
	if( w->strip ) return w->strip;
	HINSTANCE hi = (HINSTANCE)GetWindowLongPtrW(w->hwnd, GWLP_HINSTANCE);
	WNDCLASSW wc;
	if( !GetClassInfoW(hi, L"ZoneUiLegacyStrip", &wc) )
	{
		ZeroMemory(&wc, sizeof(wc));
		wc.style = CS_OWNDC;
		wc.lpfnWndProc = StripProc;
		wc.hInstance = hi;
		wc.hCursor = LoadCursor(NULL, IDC_ARROW);
		wc.lpszClassName = L"ZoneUiLegacyStrip";
		RegisterClassW(&wc);
	}
	w->strip = CreateWindowExW(0, L"ZoneUiLegacyStrip", L"", WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS, 0, 0, 10, STRIP_H, w->hwnd, NULL, hi, NULL);
	if( w->strip == NULL ) return NULL;
	SetWindowLongPtrW(w->strip, GWLP_USERDATA, (LONG_PTR)w);
	w->stripOx = originX;
	w->stripOy = originY;
	StripSetup(w);
	return w->strip;
}

void ZuiLegacyStripSetPlaceholder(ZuiWindow *w, const wchar_t *text)
{
	if( !w ) return;
	w->stripPlaceholder = text ? text : L"";
	if( w->strip ) InvalidateRect(w->strip, NULL, FALSE);
}

void ZuiLegacyStripClear(ZuiWindow *w)
{
	if( !w || !w->strip ) return;
	w->stripPainted = TRUE;
	HDC dc = GetDC(w->strip);
	StripClear(w->strip, dc);
	ReleaseDC(w->strip, dc);
}

//----------------------------------------------------------------------------
// About desenhado (no lugar do DialogBox/MessageBox de "About")
//----------------------------------------------------------------------------

namespace {

const int ABOUT_W			= 460;
const int ABOUT_BANNER_H	= 124;
const float ABOUT_RADIUS	= 12.0f;
const int ABOUT_SHADOW		= 18;
const UINT_PTR ABOUT_TIMER_WATCH = 0x5A20;

struct AboutRun
{
	HWND			owner, hwnd;
	RECT			rc;				// window (body) on screen
	RECT			ok;				// OK button, in the body
	int				W, H;
	std::wstring	title, credTitle, credits;
	std::vector<std::wstring>	lines, names;
	BOOL			hot, pressed, done, ending, copied, watchFg;
	HFONT			fBrand, fTitle, fText, fCap, fCred, fBtn, fNote;
};

AboutRun *g_about = NULL;

LRESULT CALLBACK AboutWndProc(HWND h, UINT m, WPARAM wp, LPARAM lp)
{
	switch( m )
	{
	case WM_MOUSEACTIVATE:
		return MA_NOACTIVATE;
	case WM_NCHITTEST:
		return HTCLIENT;
	case WM_CAPTURECHANGED:
		if( g_about && g_about->hwnd == h && !g_about->ending && (HWND)lp != h )
		{
			g_about->done = TRUE;
			PostMessageW(g_about->owner, WM_NULL, 0, 0);
		}
		return 0;
	}
	return DefWindowProcW(h, m, wp, lp);
}

void SplitLines(const wchar_t *s, std::vector<std::wstring> &out)
{
	out.clear();
	if( s == NULL ) return;
	std::wstring cur;
	for( ; *s; s++ )
	{
		if( *s == L'\r' ) continue;
		if( *s == L'\n' ) { out.push_back(cur); cur.clear(); continue; }
		cur += *s;
	}
	if( !cur.empty() ) out.push_back(cur);
}

// The credits go in two columns, 18 px per line.
int CreditRows(const AboutRun &a) { return ((int)a.names.size() + 1) / 2; }

// Returns the height and stores the OK rectangle.
int AboutLayout(AboutRun &a)
{
	int y = ABOUT_BANNER_H + 26;
	y += 28 + 8;							// title
	y += (int)a.lines.size() * 20;			// copyright
	if( !a.names.empty() )
	{
		y += 18 + 1 + 16;					// separador
		y += 16 + 6;						// credits title
		y += CreditRows(a) * 18;
	}
	y += 26;
	SetRect(&a.ok, a.W - 28 - 104, y, a.W - 28, y + 40);
	return y + 40 + 24;
}

void AboutPaint(AboutRun &a)
{
	int W = a.W, H = a.H;
	HDC scr = GetDC(NULL);
	void *bits = NULL;
	HDC dc = CreateCompatibleDC(scr);
	HBITMAP bmp = MDib(scr, W, H, &bits);
	HGDIOBJ old = SelectObject(dc, bmp);

	// Top band in Marine, with the dot grid and the parallelograms from the main window top.
	Fill(dc, 0, 0, W, H, C_BG);
	Fill(dc, 0, 0, W, ABOUT_BANNER_H, C_SIDEBAR);
	COLORREF dot = RGB((GetRValue(C_SIDEBAR) + GetRValue(C_SIDE_LINE) * 3) / 4, (GetGValue(C_SIDEBAR) + GetGValue(C_SIDE_LINE) * 3) / 4,
		(GetBValue(C_SIDEBAR) + GetBValue(C_SIDE_LINE) * 3) / 4);
	for( int gy=6; gy<ABOUT_BANNER_H; gy+=14 )
		for( int gx=6; gx<W; gx+=14 )
			Fill(dc, gx, gy, gx + 2, gy + 2, dot);
	if( THM.headerShapes )
	{
		Gdiplus::Graphics g(dc);
		Prep(g);
		g.SetClip(Gdiplus::RectF(0, 0, (float)W, (float)ABOUT_BANNER_H));
		float sx = (float)(W + 20 - 420), sy = -38.0f;
		for( int i=0; i<4; i++ )
		{
			Gdiplus::Pen pen(i == 3 ? GC(C_ACCENT, 170) : GC(C_SIDE_LINE), 1.2f);
			Gdiplus::PointF p[4];
			for( int k=0; k<4; k++ ) p[k] = Gdiplus::PointF(sx + HEADER_SHAPES[i][k*2], sy + HEADER_SHAPES[i][k*2+1]);
			g.DrawPolygon(&pen, p, 4);
		}
	}
	RECT sym = { 30, (ABOUT_BANNER_H - 60) / 2, 30 + 46, (ABOUT_BANNER_H - 60) / 2 + 60 };
	DrawSymbol(dc, sym, THM.symbolColor);
	RECT br = { HasSymbol() ? sym.right + 14 : 30, 0, W - 20, ABOUT_BANNER_H };
	std::wstring bl = THM.brandLeft ? THM.brandLeft : L"", brr = THM.brandRight ? THM.brandRight : L"";
	int wl = TextW(dc, a.fBrand, bl);
	Text(dc, a.fBrand, C_WHITE, bl, br, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
	br.left += wl;
	Text(dc, a.fBrand, C_BRAND_EMU, brr, br, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

	// Corpo
	int y = ABOUT_BANNER_H + 26;
	RECT tr = { 28, y, W - 28, y + 28 };
	Text(dc, a.fTitle, C_TEXT, a.title, tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
	y += 28 + 8;
	for( size_t i=0; i<a.lines.size(); i++ )
	{
		RECT lr = { 28, y, W - 28, y + 20 };
		Text(dc, a.fText, C_SUBTEXT, a.lines[i], lr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
		y += 20;
	}
	if( !a.names.empty() )
	{
		y += 18;
		Fill(dc, 28, y, W - 28, y + 1, C_BORDER);
		y += 1 + 16;
		RECT cr = { 28, y, W - 28, y + 16 };
		Text(dc, a.fCap, C_TIME, a.credTitle, cr, DT_LEFT | DT_VCENTER | DT_SINGLELINE, 1);
		y += 16 + 6;
		int rows = CreditRows(a), colW = (W - 56) / 2;
		for( size_t i=0; i<a.names.size(); i++ )
		{
			int col = (int)i / rows, row = (int)i % rows;
			RECT nr = { 28 + col * colW, y + row * 18, 28 + (col + 1) * colW - 8, y + row * 18 + 18 };
			Text(dc, a.fCred, C_SUBTEXT, a.names[i], nr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
		}
	}

	// Footer: the Ctrl+C notice and the OK (primary, with the focus ring: it is the only control).
	if( a.copied )
	{
		RECT nr = { 28, a.ok.top, a.ok.left - 12, a.ok.bottom };
		Check(dc, 29.0f, (float)(nr.top + nr.bottom) / 2, C_ON_TEXT);
		nr.left += 16;
		Text(dc, a.fNote, C_ON_TEXT, STR.aboutCopied, -1, nr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
	}
	COLORREF bc = a.hot ? C_ACCENT_HOVER : C_ACCENT;
	RRect(dc, a.ok, 8, &bc, NULL);
	Text(dc, a.fBtn, C_PRIMARY_TEXT, STR.aboutOk, -1, a.ok, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
	RECT ring = a.ok;
	InflateRect(&ring, 4, 4);
	RRect(dc, ring, 12, NULL, &C_ACCENT, 2.0f);

	RECT all = { 0, 0, W, H };
	RRect(dc, all, ABOUT_RADIUS, NULL, &C_BORDER);
	GdiFlush();
	PresentLayered(a.hwnd, scr, (const DWORD *)bits, W, H, a.rc.left, a.rc.top, ABOUT_RADIUS, ABOUT_SHADOW);

	SelectObject(dc, old);
	DeleteObject(bmp);
	DeleteDC(dc);
	ReleaseDC(NULL, scr);
}

void AboutCopy(AboutRun &a)
{
	std::wstring s = std::wstring(THM.brandLeft ? THM.brandLeft : L"") + (THM.brandRight ? THM.brandRight : L"") + L"\r\n" + a.title + L"\r\n";
	for( size_t i=0; i<a.lines.size(); i++ ) s += a.lines[i] + L"\r\n";
	if( !a.names.empty() )
	{
		s += L"\r\n" + a.credTitle + L"\r\n";
		for( size_t i=0; i<a.names.size(); i++ ) s += a.names[i] + L"\r\n";
	}
	if( !OpenClipboard(a.owner) ) return;
	EmptyClipboard();
	HGLOBAL g = GlobalAlloc(GMEM_MOVEABLE, (s.size() + 1) * sizeof(wchar_t));
	if( g )
	{
		memcpy(GlobalLock(g), s.c_str(), (s.size() + 1) * sizeof(wchar_t));
		GlobalUnlock(g);
		if( SetClipboardData(CF_UNICODETEXT, g) == NULL ) GlobalFree(g);
	}
	CloseClipboard();
	a.copied = TRUE;
	AboutPaint(a);
}

// What the About loop eats (TRUE) or dispatches (FALSE). As in the menu: the host keeps running.
BOOL AboutFilter(AboutRun &a, MSG &m)
{
	if( m.message == WM_TIMER && m.hwnd == a.hwnd )
	{
		if( a.watchFg && GetWindowThreadProcessId(GetForegroundWindow(), NULL) != GetCurrentThreadId() ) a.done = TRUE;
		if( GetCapture() != a.hwnd ) a.done = TRUE;
		return TRUE;
	}
	if( (m.message >= WM_MOUSEFIRST && m.message <= WM_MOUSELAST) || (m.message >= WM_NCMOUSEMOVE && m.message <= WM_NCXBUTTONDBLCLK) )
	{
		if( m.message == WM_MOUSEWHEEL || m.message == WM_MOUSEHWHEEL ) return TRUE;
		POINT pt = { GET_X_LPARAM(m.lParam), GET_Y_LPARAM(m.lParam) };
		if( m.message >= WM_MOUSEFIRST ) ClientToScreen(m.hwnd, &pt);
		BOOL inside = PtInRect(&a.rc, pt);
		RECT ok = a.ok;
		OffsetRect(&ok, a.rc.left, a.rc.top);
		BOOL onOk = PtInRect(&ok, pt);
		switch( m.message )
		{
		case WM_MOUSEMOVE:
		case WM_NCMOUSEMOVE:
			if( onOk != a.hot ) { a.hot = onOk; AboutPaint(a); }
			break;
		case WM_LBUTTONDOWN:
		case WM_NCLBUTTONDOWN:
			if( onOk ) a.pressed = TRUE;
			else if( !inside ) a.done = TRUE;		// a click outside closes (and is swallowed)
			break;
		case WM_RBUTTONDOWN:
		case WM_NCRBUTTONDOWN:
		case WM_MBUTTONDOWN:
			if( !inside ) a.done = TRUE;
			break;
		case WM_LBUTTONUP:
		case WM_NCLBUTTONUP:
			if( a.pressed && onOk ) a.done = TRUE;
			a.pressed = FALSE;
			break;
		}
		return TRUE;
	}
	switch( m.message )
	{
	case WM_KEYDOWN:
	case WM_SYSKEYDOWN:
		if( m.wParam == VK_RETURN || m.wParam == VK_ESCAPE || m.wParam == VK_SPACE ) a.done = TRUE;
		else if( m.wParam == 'C' && GetKeyState(VK_CONTROL) < 0 ) AboutCopy(a);
		return TRUE;
	case WM_CHAR:
		if( m.wParam == 3 ) AboutCopy(a);	// Ctrl+C
		return TRUE;
	case WM_KEYUP:
	case WM_SYSKEYUP:
	case WM_SYSCHAR:
	case WM_DEADCHAR:
	case WM_SYSDEADCHAR:
		return TRUE;
	case WM_CANCELMODE:
		a.done = TRUE;
		return TRUE;
	}
	return FALSE;
}

} // namespace

BOOL ZuiShowAbout(HWND owner, const ZuiAboutInfo *info)
{
	if( owner == NULL || info == NULL || !g_gdipOk || g_about != NULL ) return FALSE;
	AboutRun a;
	a.owner = owner;
	a.hwnd = NULL;
	a.W = ABOUT_W;
	a.title = info->title ? info->title : L"";
	SplitLines(info->lines, a.lines);
	SplitLines(info->credits, a.names);
	a.credTitle = info->creditsTitle ? info->creditsTitle : STR.aboutCredits;
	a.hot = a.pressed = a.done = a.ending = a.copied = FALSE;
	a.fBrand = FontBrand(30);
	a.fTitle = FontPlexSB(18);
	a.fText = FontPlex(13);
	a.fCap = FontPlexSB(11);
	a.fCred = FontPlex(12);
	a.fBtn = FontPlexSB(13);
	a.fNote = FontPlex(12);

	a.H = AboutLayout(a);

	// Centered over the owner, inside its monitor's work area.
	RECT orc;
	GetWindowRect(owner, &orc);
	MONITORINFO mi;
	ZeroMemory(&mi, sizeof(mi));
	mi.cbSize = sizeof(mi);
	GetMonitorInfoW(MonitorFromWindow(owner, MONITOR_DEFAULTTONEAREST), &mi);
	int x = (orc.left + orc.right - a.W) / 2, y = (orc.top + orc.bottom - a.H) / 2;
	if( x + a.W > mi.rcWork.right ) x = mi.rcWork.right - a.W;
	if( y + a.H > mi.rcWork.bottom ) y = mi.rcWork.bottom - a.H;
	if( x < mi.rcWork.left ) x = mi.rcWork.left;
	if( y < mi.rcWork.top ) y = mi.rcWork.top;
	SetRect(&a.rc, x, y, x + a.W, y + a.H);

	HINSTANCE hi = (HINSTANCE)GetWindowLongPtrW(owner, GWLP_HINSTANCE);
	WNDCLASSW wc;
	if( !GetClassInfoW(hi, L"ZoneUiAbout", &wc) )
	{
		ZeroMemory(&wc, sizeof(wc));
		wc.lpfnWndProc = AboutWndProc;
		wc.hInstance = hi;
		wc.hCursor = LoadCursor(NULL, IDC_ARROW);
		wc.lpszClassName = L"ZoneUiAbout";
		RegisterClassW(&wc);
	}
	a.hwnd = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, L"ZoneUiAbout", STR.aboutWindowTitle,
		WS_POPUP, x, y, a.W, a.H, owner, NULL, hi, NULL);
	BOOL shown = a.hwnd != NULL;
	if( shown )
	{
		g_about = &a;
		a.watchFg = GetWindowThreadProcessId(GetForegroundWindow(), NULL) == GetCurrentThreadId();
		AboutPaint(a);
		SetWindowPos(a.hwnd, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
		SetCapture(a.hwnd);
		SetTimer(a.hwnd, ABOUT_TIMER_WATCH, 100, NULL);
		MSG m;
		while( !a.done )
		{
			BOOL got = GetMessageW(&m, NULL, 0, 0);
			if( got == 0 ) { PostQuitMessage((int)m.wParam); break; }
			if( got == -1 || !IsWindow(owner) ) break;
			if( AboutFilter(a, m) ) continue;
			DispatchMessageW(&m);
		}
		a.ending = TRUE;
		KillTimer(a.hwnd, ABOUT_TIMER_WATCH);
		if( GetCapture() == a.hwnd ) ReleaseCapture();
		DestroyWindow(a.hwnd);
		g_about = NULL;
	}
	HFONT *fs[] = { &a.fBrand, &a.fTitle, &a.fText, &a.fCap, &a.fCred, &a.fBtn, &a.fNote };
	for( size_t i=0; i<sizeof(fs)/sizeof(fs[0]); i++ ) if( *fs[i] ) DeleteObject(*fs[i]);
	return shown;
}

namespace
{

// Snap message: posted in ZuiAttach, handled after the window appears (the invisible border
// is only known with the window visible).
UINT TileMsg()
{
	static UINT m = 0;
	if( m == 0 ) m = RegisterWindowMessageW(L"ZoneUi.Tile");
	return m;
}

void TileNow(ZuiWindow *w)
{
	std::wstring ini = LangIni();
	if( GetPrivateProfileIntW(L"ZoneUi", L"Tile", 1, ini.c_str()) == 0 ) return;
	int slot = (int)GetPrivateProfileIntW(L"ZoneUi", L"TileSlot", w->tileSlot, ini.c_str());
	if( slot < 0 || slot > 3 ) return;
	HWND h = w->hwnd;
	if( IsIconic(h) || IsZoomed(h) ) ShowWindow(h, SW_RESTORE);

	MONITORINFO mi;
	mi.cbSize = sizeof(mi);
	if( !GetMonitorInfoW(MonitorFromWindow(h, MONITOR_DEFAULTTOPRIMARY), &mi) ) return;
	RECT wa = mi.rcWork;
	// TileArea=left,top,right,bottom: another area for the grid (part of the screen, or a smaller
	// simulated monitor).
	wchar_t area[64] = { 0 };
	GetPrivateProfileStringW(L"ZoneUi", L"TileArea", L"", area, 63, ini.c_str());
	RECT custom;
	if( swscanf_s(area, L"%d,%d,%d,%d", &custom.left, &custom.top, &custom.right, &custom.bottom) == 4 &&
		custom.right > custom.left && custom.bottom > custom.top ) wa = custom;
	int halfW = (wa.right - wa.left) / 2, halfH = (wa.bottom - wa.top) / 2;
	int col = slot % 2, row = slot / 2;
	RECT t;
	t.left = wa.left + col * halfW;
	t.top = wa.top + row * halfH;
	t.right = col ? wa.right : wa.left + halfW;
	t.bottom = row ? wa.bottom : wa.top + halfH;

	// The invisible border (Windows 10/11): the difference between the window rectangle and what DWM draws.
	RECT wr, fb;
	GetWindowRect(h, &wr);
	fb = wr;
	typedef HRESULT (WINAPI *DwmAttr)(HWND, DWORD, PVOID, DWORD);
	HMODULE dwm = GetModuleHandleW(L"dwmapi.dll");
	if( dwm == NULL ) dwm = LoadLibraryW(L"dwmapi.dll");
	DwmAttr get = dwm ? (DwmAttr)GetProcAddress(dwm, "DwmGetWindowAttribute") : NULL;
	if( get == NULL || get(h, 9 /*DWMWA_EXTENDED_FRAME_BOUNDS*/, &fb, sizeof(fb)) != S_OK ) fb = wr;
	int dl = fb.left - wr.left, dt = fb.top - wr.top, dr = wr.right - fb.right, db = wr.bottom - fb.bottom;
	int nw = (t.right - t.left) + dl + dr, nh = (t.bottom - t.top) + dt + db;

	// Smaller monitor: the window minimum goes down to a quarter, so the four do not overlap. The client
	// area is the new size minus what the frame takes today.
	RECT cr;
	GetClientRect(h, &cr);
	int cw = nw - ((wr.right - wr.left) - (cr.right - cr.left));
	int ch = nh - ((wr.bottom - wr.top) - (cr.bottom - cr.top));
	if( cw > 0 && cw < w->minW ) w->minW = cw;
	if( ch > 0 && ch < w->minH ) w->minH = ch;

	SetWindowPos(h, NULL, t.left - dl, t.top - dt, nw, nh, SWP_NOZORDER | SWP_NOACTIVATE);
}

} // namespace

BOOL ZuiHandleMessage(ZuiWindow *w, HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam, LRESULT *result)
{
	if( w == NULL || hWnd != w->hwnd ) return FALSE;
	*result = 0;
	if( msg == TileMsg() )
	{
		if( IsWindowVisible(hWnd) ) TileNow(w);
		else PostMessageW(hWnd, msg, 0, 0);	// has not appeared yet: try again
		return TRUE;
	}
	switch( msg )
	{
	case WM_ERASEBKGND:
		*result = 1;
		return TRUE;

	case WM_PAINT:
		{
			PAINTSTRUCT ps;
			HDC dc = BeginPaint(hWnd, &ps);
			RECT rc;
			GetClientRect(hWnd, &rc);
			int W = rc.right - rc.left, H = rc.bottom - rc.top;
			if( W > 0 && H > 0 )
			{
				ThemeRefresh(w);
				EnsureBuffer(w, dc, W, H);
				PaintAll(w, w->memdc, W, H);
				BitBlt(dc, 0, 0, W, H, w->memdc, 0, 0, SRCCOPY);
			}
			EndPaint(hWnd, &ps);
		}
		return TRUE;

	case WM_SIZE:
		UpdateCollapsed(w);
		UpdateContent(w);
		Redraw(w);
		return FALSE;

	case WM_GETMINMAXINFO:
		{
			MINMAXINFO *mm = (MINMAXINFO *)lParam;
			RECT rc = { 0, 0, w->minW, w->minH };
			AdjustWindowRectEx(&rc, (DWORD)GetWindowLongPtrW(hWnd, GWL_STYLE), GetMenu(hWnd) != NULL, (DWORD)GetWindowLongPtrW(hWnd, GWL_EXSTYLE));
			mm->ptMinTrackSize.x = rc.right - rc.left;
			mm->ptMinTrackSize.y = rc.bottom - rc.top;
		}
		return TRUE;

	case WM_MOUSEMOVE:
		{
			int x = GET_X_LPARAM(lParam), y = GET_Y_LPARAM(lParam);
			if( w->dragThumb )
			{
				int th = w->track.bottom - w->track.top;
				int thumbH = w->thumb.bottom - w->thumb.top;
				int range = Max(1, th - thumbH);
				int maxScroll = Max(0, w->total - w->rows);
				int firstAtDrag = maxScroll - w->dragScroll;
				int first = firstAtDrag + (y - w->dragY) * maxScroll / range;
				if( first < 0 ) first = 0;
				if( first > maxScroll ) first = maxScroll;
				w->scroll = maxScroll - first;
				Redraw(w);
				return TRUE;
			}
			if( w->dragSel ) { DragTo(w, y); return TRUE; }
			const Hit *h = HitAt(w, x, y);
			int t = h ? h->type : H_NONE, i = h ? h->idx : -1;
			if( t != w->hotType || i != w->hotIdx )
			{
				w->hotType = t;
				w->hotIdx = i;
				Redraw(w);
			}
			if( !w->tracking )
			{
				TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, hWnd, 0 };
				w->tracking = TrackMouseEvent(&tme);
			}
		}
		return TRUE;

	case WM_MOUSELEAVE:
		w->tracking = FALSE;
		if( w->hotType != H_NONE ) { w->hotType = H_NONE; w->hotIdx = -1; Redraw(w); }
		return TRUE;

	case WM_LBUTTONDOWN:
		{
			SetFocus(hWnd);
			int x = GET_X_LPARAM(lParam), y = GET_Y_LPARAM(lParam);
			const Hit *h = HitAt(w, x, y);
			w->kbFocus = FALSE;
			BOOL wasSearch = w->searchFocus;
			w->searchFocus = (h && h->type == H_SEARCH);
			if( wasSearch != w->searchFocus ) Redraw(w);
			BOOL wasLog = w->logFocus;
			w->logFocus = FALSE;
			POINT cp = { x, y };
			if( h == NULL && PtInRect(&w->logArea, cp) && w->notice.empty() )
			{
				// Log lines: selection (click, Shift, Ctrl) and drag.
				w->logFocus = TRUE;
				int pos = LogRowAt(w, x, y);
				if( pos >= 0 )
				{
					LogClick(w, pos, (wParam & MK_CONTROL) != 0, (wParam & MK_SHIFT) != 0);
					w->dragSel = TRUE;
					SetCapture(hWnd);
					SetTimer(hWnd, LOG_TIMER_DRAG, 50, DragTimer);
				}
				else if( !(wParam & (MK_CONTROL | MK_SHIFT)) ) { ClearSel(w); Redraw(w); }
				return TRUE;
			}
			// The "Go to end" button and the scroll bar belong to the log: focus (Ctrl+C, Esc...) stays on it.
			if( h && (h->type == H_TOEND || h->type == H_THUMB || h->type == H_TRACK) ) w->logFocus = wasLog || !w->sel.empty();
			if( wasLog && !w->logFocus ) Redraw(w);
			if( h == NULL ) return TRUE;
			w->focusType = h->type;
			w->focusIdx = h->idx;
			if( h->type == H_MENU ) { Activate(w, H_MENU, h->idx); return TRUE; }
			if( h->type == H_THUMB )
			{
				w->dragThumb = TRUE;
				w->dragY = y;
				w->dragScroll = w->scroll;
				SetCapture(hWnd);
				return TRUE;
			}
			if( h->type == H_TRACK )
			{
				ScrollBy(w, y < w->thumb.top ? w->rows : -w->rows);
				return TRUE;
			}
			w->pressType = h->type;
			w->pressIdx = h->idx;
			SetCapture(hWnd);
		}
		return TRUE;

	case WM_LBUTTONUP:
		{
			if( GetCapture() == hWnd ) ReleaseCapture();
			if( w->dragThumb ) { w->dragThumb = FALSE; Redraw(w); return TRUE; }
			if( w->dragSel ) { w->dragSel = FALSE; KillTimer(hWnd, LOG_TIMER_DRAG); return TRUE; }
			const Hit *h = HitAt(w, GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
			int pt = w->pressType, pi = w->pressIdx;
			w->pressType = H_NONE;
			w->pressIdx = -1;
			if( h && h->type == pt && h->idx == pi ) Activate(w, pt, pi);
		}
		return TRUE;

	case WM_CAPTURECHANGED:
		w->dragThumb = FALSE;
		if( w->dragSel ) { w->dragSel = FALSE; KillTimer(hWnd, LOG_TIMER_DRAG); }
		return FALSE;

	case WM_RBUTTONDOWN:
		{
			POINT cp = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
			if( !PtInRect(&w->logArea, cp) || !w->notice.empty() ) return FALSE;
			SetFocus(hWnd);
			w->logFocus = TRUE;
			w->searchFocus = FALSE;
		}
		return TRUE;

	case WM_RBUTTONUP:
		{
			POINT cp = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
			if( !PtInRect(&w->logArea, cp) || !w->notice.empty() ) return FALSE;
			LogContextMenu(w, cp.x, cp.y, LogRowAt(w, cp.x, cp.y));
		}
		return TRUE;

	case WM_MOUSEWHEEL:
		ScrollBy(w, GET_WHEEL_DELTA_WPARAM(wParam) / WHEEL_DELTA * 3);
		return TRUE;

	case WM_SETCURSOR:
		// In the host area, each child window owns its cursor (the I-beam of the text field, for example).
		if( LOWORD(lParam) == HTCLIENT && ((HWND)wParam == hWnd || w->contentMode != ZUI_CONTENT_HOST) )
		{
			POINT pt;
			GetCursorPos(&pt);
			ScreenToClient(hWnd, &pt);
			const Hit *h = HitAt(w, pt.x, pt.y);
			LPCTSTR cur = IDC_ARROW;
			if( h && h->type == H_SEARCH ) cur = IDC_IBEAM;
			else if( h && h->type != H_TRACK && h->type != H_THUMB ) cur = IDC_HAND;
			SetCursor(LoadCursor(NULL, cur));
			*result = TRUE;
			return TRUE;
		}
		return FALSE;

	case WM_KEYDOWN:
		switch( wParam )
		{
		case VK_TAB:
			MoveFocus(w, GetKeyState(VK_SHIFT) < 0);
			return TRUE;
		case VK_RETURN:
		case VK_SPACE:
			if( w->searchFocus ) return wParam == VK_RETURN;
			if( w->kbFocus && w->focusType != H_NONE )
			{
				w->menuKbd = TRUE;
				Activate(w, w->focusType, w->focusIdx);
				w->menuKbd = FALSE;
				return TRUE;
			}
			return FALSE;
		case VK_UP:
		case VK_DOWN:
			if( w->logFocus && !w->searchFocus ) { MoveCursor(w, wParam == VK_UP ? -1 : 1, GetKeyState(VK_SHIFT) < 0); return TRUE; }
			return FALSE;
		case VK_APPS:
			if( w->logFocus && !w->searchFocus )
			{
				int pos = PosOfSeq(w, w->vis, w->cursorSeq);
				int r = pos - w->viewFirst;
				if( pos < 0 || r < 0 || r >= w->rows ) pos = -1;
				int y = pos >= 0 ? w->logArea.top + r * LOG_ROW_H + LOG_ROW_H - 4 : w->logArea.top + 8;
				LogContextMenu(w, w->logArea.left + 80, y, pos);
				return TRUE;
			}
			return FALSE;
		case VK_ESCAPE:
			if( w->logFocus && !w->searchFocus && !w->sel.empty() ) { ClearSel(w); Redraw(w); return TRUE; }
			if( w->searchFocus )
			{
				if( !w->search.empty() ) SetSearch(w, L"");
				else { w->searchFocus = FALSE; w->kbFocus = FALSE; w->focusType = H_NONE; Redraw(w); }
				return TRUE;
			}
			return FALSE;
		case VK_PRIOR:	ScrollBy(w, Max(1, w->rows - 1)); return TRUE;
		case VK_NEXT:	ScrollBy(w, -Max(1, w->rows - 1)); return TRUE;
		case VK_HOME:	if( w->searchFocus ) return FALSE; ScrollBy(w, w->total); return TRUE;
		case VK_END:	if( w->searchFocus ) return FALSE; w->scroll = 0; w->newCount = 0; Redraw(w); return TRUE;
		}
		return FALSE;

	case WM_CHAR:
		if( w->searchFocus )
		{
			wchar_t c = (wchar_t)wParam;
			if( c == 8 ) { if( !w->search.empty() ) SetSearch(w, w->search.substr(0, w->search.size() - 1)); }
			else if( c == 0x16 )
			{
				if( OpenClipboard(hWnd) )
				{
					HANDLE hd = GetClipboardData(CF_UNICODETEXT);
					const wchar_t *p = hd ? (const wchar_t *)GlobalLock(hd) : NULL;
					if( p )
					{
						std::wstring s = w->search;
						for( ; *p && s.size() < 200; p++ ) if( *p >= 32 ) s += *p;
						GlobalUnlock(hd);
						SetSearch(w, s);
					}
					CloseClipboard();
				}
			}
			else if( c >= 32 && w->search.size() < 200 ) SetSearch(w, w->search + c);
			return TRUE;
		}
		if( w->logFocus && wParam == 3 ) { CopySelected(w); return TRUE; }		// Ctrl+C
		if( w->logFocus && wParam == 1 ) { SelectAllVisible(w); return TRUE; }	// Ctrl+A
		if( wParam == 6 )	// Ctrl+F
		{
			w->searchFocus = TRUE;
			w->focusType = H_SEARCH;
			w->focusIdx = 0;
			w->kbFocus = TRUE;
			Redraw(w);
			return TRUE;
		}
		if( wParam == 9 || wParam == 13 || wParam == 27 || wParam == 32 ) return TRUE;	// no beep
		return FALSE;

	case WM_SYSCHAR:
		if( w->menu )
		{
			// Alt + menu letter (the item's "&") opens the submenu, as in the native bar.
			wchar_t key = (wchar_t)(ULONG_PTR)CharUpperW((LPWSTR)(ULONG_PTR)(wchar_t)wParam);
			int n = GetMenuItemCount(w->menu);
			for( int i=0; i<n; i++ )
			{
				wchar_t mn = 0;
				MenuLabel(w->menu, i, &mn);
				if( mn && mn == key )
				{
					const Hit *h = FindHit(w, H_MENU, i);
					if( h ) { w->menuKbd = TRUE; Activate(w, H_MENU, i); w->menuKbd = FALSE; return TRUE; }
				}
			}
		}
		return FALSE;

	case WM_CANCELMODE:
		MenuCancel((MenuRun *)w->menuRun);
		return FALSE;

	case WM_KILLFOCUS:
		w->kbFocus = FALSE;
		Redraw(w);
		return FALSE;

	case WM_COMMAND:
		// The language menu (top button): does not go to the host.
		if( HIWORD(wParam) == 0 && LOWORD(wParam) >= ZUI_CMD_LANG_FIRST && LOWORD(wParam) < ZUI_CMD_LANG_FIRST + ZUI_LANG_COUNT )
		{
			ZuiSetLanguage(LOWORD(wParam) - ZUI_CMD_LANG_FIRST);
			return TRUE;
		}
		return FALSE;

	case WM_NCDESTROY:
		for( size_t i=0; i<Wins().size(); i++ ) if( Wins()[i] == w ) { Wins().erase(Wins().begin() + i); break; }
		RemovePropW(hWnd, ZUI_PROP);
		if( w->menuDetached && w->menu ) DestroyMenu(w->menu);
		w->menu = NULL;
		if( w->memdc )
		{
			SelectObject(w->memdc, w->oldBmp);
			DeleteObject(w->bmp);
			DeleteDC(w->memdc);
			w->memdc = NULL;
		}
		FontsDestroy(w->f);
		if( w->dotBrush ) DeleteObject(w->dotBrush);
		w->dotBrush = NULL;
		if( w->stripFont ) DeleteObject(w->stripFont);
		if( w->stripBrush ) DeleteObject(w->stripBrush);
		w->stripFont = NULL;
		w->stripBrush = NULL;
		return FALSE;
	}
	return FALSE;
}
