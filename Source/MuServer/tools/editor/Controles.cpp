// Controles.cpp: the editor controls with the colors and fonts of the zoneui theme.

#include "Controles.h"

#include <windowsx.h>
#include <uxtheme.h>
#include <objidl.h>

#include <algorithm>
namespace Gdiplus { using std::min; using std::max; }
#include <gdiplus.h>

#include <cwchar>

#include "zoneui.h"
#include "Render.h"

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "uxtheme.lib")

namespace ui {

namespace {

HINSTANCE g_inst;
HWND g_principal;
Fontes g_f;
HBRUSH g_brBg, g_brCard, g_brLogBg;
HWND g_popup;			// the selector popup, while open

const wchar_t* kPainel = L"ZoneEditor.Painel";
const wchar_t* kSeletor = L"ZoneEditor.Seletor";
const wchar_t* kPopup = L"ZoneEditor.Popup";
const wchar_t* kGrade = L"ZoneEditor.Grade";
const wchar_t* kDica = L"ZoneEditor.Dica";
const wchar_t* kDialogo = L"ZoneEditor.Dialogo";
const wchar_t* kPropCampo = L"ZoneEditor.Campo";
const wchar_t* kPropEstado = L"ZoneEditor.ColunaEstado";

// Button style (GWLP_USERDATA of the owner-draw BUTTON).
enum : LONG_PTR { B_PRIMARIO = 1, B_PERIGO = 2, B_MARCA = 4, B_MARCADO = 8, B_HOVER = 16 };

const ZuiTheme& T() { return *ZuiGetTheme(); }

HFONT CriaFonte(int px, const wchar_t* face, int peso)
{
	return CreateFontW(-px, 0, 0, 0, peso, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
		CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, face);
}

// Does the zoneui embedded font exist in the process? (registered by ZuiInit)
bool TemFonte(const wchar_t* face)
{
	LOGFONTW lf{};
	lf.lfCharSet = DEFAULT_CHARSET;
	wcscpy_s(lf.lfFaceName, face);
	bool achou = false;
	HDC dc = GetDC(nullptr);
	EnumFontFamiliesExW(dc, &lf, [](const LOGFONTW*, const TEXTMETRICW*, DWORD, LPARAM p) -> int {
		*reinterpret_cast<bool*>(p) = true;
		return 0;
	}, reinterpret_cast<LPARAM>(&achou), 0);
	ReleaseDC(nullptr, dc);
	return achou;
}

Gdiplus::Color GC(COLORREF c, BYTE a = 255) { return Gdiplus::Color(a, GetRValue(c), GetGValue(c), GetBValue(c)); }

COLORREF Mistura(COLORREF a, COLORREF b, int pct)
{
	return RGB(GetRValue(a) + (GetRValue(b) - GetRValue(a)) * pct / 100,
		GetGValue(a) + (GetGValue(b) - GetGValue(a)) * pct / 100,
		GetBValue(a) + (GetBValue(b) - GetBValue(a)) * pct / 100);
}

void Caminho(Gdiplus::GraphicsPath& p, float x, float y, float w, float h, float r)
{
	const float d = r * 2;
	if (d > w) r = w / 2;
	if (d > h) r = h / 2;
	const float dd = r * 2;
	p.AddArc(x, y, dd, dd, 180, 90);
	p.AddArc(x + w - dd, y, dd, dd, 270, 90);
	p.AddArc(x + w - dd, y + h - dd, dd, dd, 0, 90);
	p.AddArc(x, y + h - dd, dd, dd, 90, 90);
	p.CloseFigure();
}

// Rounded rectangle with antialiasing (like the zoneui one).
void Arredondado(HDC dc, const RECT& rc, float r, const COLORREF* fundo, const COLORREF* borda, float espessura = 1.0f)
{
	Gdiplus::Graphics g(dc);
	g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
	g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
	const float x = (float)rc.left, y = (float)rc.top, w = (float)(rc.right - rc.left), h = (float)(rc.bottom - rc.top);
	if (fundo)
	{
		Gdiplus::GraphicsPath p;
		Caminho(p, x, y, w, h, r);
		Gdiplus::SolidBrush b(GC(*fundo));
		g.FillPath(&b, &p);
	}
	if (borda)
	{
		const float m = espessura / 2;
		Gdiplus::GraphicsPath p;
		Caminho(p, x + m, y + m, w - espessura, h - espessura, r - m);
		Gdiplus::Pen pen(GC(*borda), espessura);
		g.DrawPath(&pen, &p);
	}
}

void Preenche(HDC dc, const RECT& rc, COLORREF c)
{
	SetBkColor(dc, c);
	ExtTextOutW(dc, 0, 0, ETO_OPAQUE, &rc, nullptr, 0, nullptr);
}

void Escreve(HDC dc, HFONT f, COLORREF c, const std::wstring& s, RECT rc, UINT fmt)
{
	HGDIOBJ old = SelectObject(dc, f);
	SetTextColor(dc, c);
	SetBkMode(dc, TRANSPARENT);
	DrawTextW(dc, s.c_str(), (int)s.size(), &rc, fmt | DT_NOPREFIX);
	SelectObject(dc, old);
}

bool TemHangul(const std::wstring& s)
{
	for (wchar_t c : s)
		if ((c >= 0xAC00 && c <= 0xD7A3) || (c >= 0x1100 && c <= 0x11FF) || (c >= 0x3130 && c <= 0x318F))
			return true;
	return false;
}

// Double buffer for WM_PAINT.
struct Buffer
{
	HDC alvo, dc;
	HBITMAP bmp, old;
	RECT rc;
	Buffer(HDC d, const RECT& r) : alvo(d), rc(r)
	{
		dc = CreateCompatibleDC(d);
		bmp = CreateCompatibleBitmap(d, std::max(1, (int)(r.right - r.left)), std::max(1, (int)(r.bottom - r.top)));
		old = (HBITMAP)SelectObject(dc, bmp);
	}
	~Buffer()
	{
		BitBlt(alvo, 0, 0, rc.right - rc.left, rc.bottom - rc.top, dc, 0, 0, SRCCOPY);
		SelectObject(dc, old);
		DeleteObject(bmp);
		DeleteDC(dc);
	}
};

HWND Raiz(HWND h)
{
	HWND r = GetAncestor(h, GA_ROOT);
	return r ? r : h;
}

bool MostraFoco(HWND h)
{
	return (SendMessageW(h, WM_QUERYUISTATE, 0, 0) & UISF_HIDEFOCUS) == 0;
}

//---------------------------------------------------------------------------------------------
// What panel and dialog have in common: child colors, field frames and buttons.

void PintaMolduras(HWND pai, HDC dc)
{
	HWND foco = GetFocus();
	for (HWND c = GetWindow(pai, GW_CHILD); c; c = GetWindow(c, GW_HWNDNEXT))
	{
		if (!IsWindowVisible(c) || !GetPropW(c, kPropCampo))
			continue;
		RECT r;
		GetWindowRect(c, &r);
		MapWindowPoints(nullptr, pai, reinterpret_cast<POINT*>(&r), 2);
		InflateRect(&r, 8, 7);
		const bool ro = (GetWindowLongW(c, GWL_STYLE) & ES_READONLY) != 0 || !IsWindowEnabled(c);
		const COLORREF fundo = ro ? T().logBg : T().bg;
		const COLORREF borda = (foco == c) ? T().accent : (ro ? T().border : T().btnBorder);
		Arredondado(dc, r, 8, &fundo, &borda, foco == c ? 1.5f : 1.0f);
	}
}

void Check(HDC dc, const RECT& box, COLORREF c)
{
	Gdiplus::Graphics g(dc);
	g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
	Gdiplus::Pen pen(GC(c), 2.0f);
	pen.SetLineJoin(Gdiplus::LineJoinRound);
	pen.SetStartCap(Gdiplus::LineCapRound);
	pen.SetEndCap(Gdiplus::LineCapRound);
	const float x = (float)box.left, y = (float)box.top, w = (float)(box.right - box.left);
	Gdiplus::PointF p[3] = { { x + w * 0.24f, y + w * 0.52f }, { x + w * 0.43f, y + w * 0.70f }, { x + w * 0.76f, y + w * 0.32f } };
	g.DrawLines(&pen, p, 3);
}

void PintaBotao(const DRAWITEMSTRUCT* d, COLORREF fundoPai)
{
	HWND b = d->hwndItem;
	const LONG_PTR st = GetWindowLongPtrW(b, GWLP_USERDATA);
	const bool hover = (st & B_HOVER) != 0;
	const bool foco = (d->itemState & ODS_FOCUS) && !(d->itemState & ODS_NOFOCUSRECT);
	const bool desligado = (d->itemState & ODS_DISABLED) != 0;
	const bool apertado = (d->itemState & ODS_SELECTED) != 0;
	RECT rc = d->rcItem;
	Buffer buf(d->hDC, rc);
	HDC dc = buf.dc;
	Preenche(dc, rc, fundoPai);
	wchar_t texto[256];
	GetWindowTextW(b, texto, ARRAYSIZE(texto));

	if (st & B_MARCA)
	{
		const bool marcado = (st & B_MARCADO) != 0;
		const int lado = 16;
		RECT box = { rc.left + 2, (rc.top + rc.bottom - lado) / 2, rc.left + 2 + lado, (rc.top + rc.bottom - lado) / 2 + lado };
		const COLORREF fundo = marcado ? T().pillOnBg : T().bg;
		const COLORREF borda = desligado ? T().border : (marcado || foco ? T().accent : (hover ? T().btnBorderHot : T().btnBorder));
		Arredondado(dc, box, 4, &fundo, &borda);
		if (marcado)
			Check(dc, box, desligado ? T().time : T().accent);
		RECT tr = { box.right + 8, rc.top, rc.right, rc.bottom };
		Escreve(dc, g_f.texto, desligado ? T().time : T().text, texto, tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
		if (foco)
		{
			RECT fr = rc;
			Arredondado(dc, fr, 6, nullptr, &T().accent, 1.0f);
		}
		return;
	}

	COLORREF fundo, borda, cor;
	HFONT fonte = g_f.texto;
	if (desligado)
	{
		fundo = T().card;
		borda = T().border;
		cor = T().time;
	}
	else if (st & B_PRIMARIO)
	{
		fundo = apertado ? T().accent : (hover ? T().accentHover : T().accent);
		borda = fundo;
		cor = T().primaryText;
		fonte = g_f.textoSB;
	}
	else if (st & B_PERIGO)
	{
		fundo = apertado ? Mistura(T().card, T().error, 25) : (hover ? Mistura(T().card, T().error, 12) : T().card);
		borda = T().error;
		cor = T().error;
	}
	else
	{
		fundo = apertado ? T().pillOnBg : (hover ? T().cardHover : T().card);
		borda = hover ? T().btnBorderHot : T().btnBorder;
		cor = T().text;
	}
	RECT br = rc;
	if (foco)
	{
		Arredondado(dc, br, 10, nullptr, &T().accent, 2.0f);
		InflateRect(&br, -3, -3);
	}
	Arredondado(dc, br, 8, &fundo, &borda);
	Escreve(dc, fonte, cor, texto, br, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
}

void PintaCabecalho(NMCUSTOMDRAW* cd)
{
	HWND h = cd->hdr.hwndFrom;
	RECT rc = cd->rc;
	Preenche(cd->hdc, rc, T().logBg);
	wchar_t texto[128] = {};
	HDITEMW it{};
	it.mask = HDI_TEXT | HDI_FORMAT;
	it.pszText = texto;
	it.cchTextMax = ARRAYSIZE(texto);
	Header_GetItem(h, (int)cd->dwItemSpec, &it);
	RECT tr = rc;
	tr.left += 10;
	tr.right -= 6;
	const UINT al = (it.fmt & HDF_RIGHT) ? DT_RIGHT : DT_LEFT;
	Escreve(cd->hdc, g_f.textoSB, T().subtext, texto, tr, al | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
	RECT linha = { rc.right - 1, rc.top + 6, rc.right, rc.bottom - 6 };
	Preenche(cd->hdc, linha, T().border);
	RECT base = { rc.left, rc.bottom - 1, rc.right, rc.bottom };
	Preenche(cd->hdc, base, T().border);
}

// The list draws whole rows (background, selection and text of each column): this way the
// vertical column lines that the Windows dark theme paints in report mode do not appear.
LRESULT DesenhoLista(NMLVCUSTOMDRAW* cd)
{
	HWND lv = cd->nmcd.hdr.hwndFrom;
	HDC dc = cd->nmcd.hdc;
	switch (cd->nmcd.dwDrawStage)
	{
	case CDDS_PREPAINT:
		return CDRF_NOTIFYITEMDRAW | CDRF_NOTIFYPOSTPAINT;
	case CDDS_ITEMPREPAINT:
	{
		const int i = (int)cd->nmcd.dwItemSpec;
		const bool sel = ListView_GetItemState(lv, i, LVIS_SELECTED) != 0;
		RECT cli, linha;
		GetClientRect(lv, &cli);
		ListView_GetItemRect(lv, i, &linha, LVIR_BOUNDS);
		linha.left = cli.left;
		linha.right = cli.right;
		Preenche(dc, linha, T().card);
		if (sel)
		{
			RECT s = linha;
			InflateRect(&s, -2, 0);
			Arredondado(dc, s, 5, &T().pillOnBg, nullptr);
			RECT barra = { s.left, s.top + 5, s.left + 3, s.bottom - 5 };
			Arredondado(dc, barra, 1.5f, &T().accent, nullptr);
		}
		HWND hd = ListView_GetHeader(lv);
		const int colunas = hd ? Header_GetItemCount(hd) : 1;
		const int colEstado = (int)(INT_PTR)GetPropW(lv, kPropEstado) - 1;
		HFONT f = reinterpret_cast<HFONT>(SendMessageW(lv, WM_GETFONT, 0, 0));
		for (int c = 0; c < colunas; ++c)
		{
			RECT r;
			ListView_GetSubItemRect(lv, i, c, LVIR_BOUNDS, &r);
			if (c == 0 && colunas > 1)
			{
				RECT r1;
				ListView_GetSubItemRect(lv, i, 1, LVIR_BOUNDS, &r1);
				r.right = r1.left;
			}
			wchar_t texto[256] = {};
			ListView_GetItemText(lv, i, c, texto, ARRAYSIZE(texto));
			COLORREF cor = sel ? T().pillOnText : T().text;
			if (c == colEstado)
			{
				switch (cd->nmcd.lItemlParam)
				{
				case 1: cor = T().okText; break;
				case 2: cor = T().warning; break;
				case 3: cor = T().error; break;
				default: cor = sel ? T().pillOnText : T().subtext; break;
				}
			}
			r.left += 10;
			r.right -= 4;
			Escreve(dc, f ? f : g_f.texto, cor, texto, r, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
		}
		return CDRF_SKIPDEFAULT;
	}
	case CDDS_POSTPAINT:
	{
		// The space below the last row.
		RECT cli;
		GetClientRect(lv, &cli);
		const int n = ListView_GetItemCount(lv);
		int topo = cli.top;
		if (HWND hd = ListView_GetHeader(lv))
		{
			RECT rh;
			GetWindowRect(hd, &rh);
			topo = rh.bottom - rh.top;
		}
		if (n > 0)
		{
			RECT ult;
			ListView_GetItemRect(lv, n - 1, &ult, LVIR_BOUNDS);
			topo = std::max(topo, (int)ult.bottom);
		}
		if (topo < cli.bottom)
		{
			RECT resto = { cli.left, topo, cli.right, cli.bottom };
			Preenche(dc, resto, T().card);
		}
		return CDRF_DODEFAULT;
	}
	}
	return CDRF_DODEFAULT;
}

// Messages that panel and dialog handle the same way. true: handled, result in r.
bool TrataComum(HWND h, UINT msg, WPARAM wp, LPARAM lp, LRESULT& r)
{
	switch (msg)
	{
	case WM_CTLCOLOREDIT:
		SetTextColor(reinterpret_cast<HDC>(wp), T().text);
		SetBkColor(reinterpret_cast<HDC>(wp), T().bg);
		r = reinterpret_cast<LRESULT>(g_brBg);
		return true;
	case WM_CTLCOLORBTN:
		// The background the owner-draw button erases before WM_DRAWITEM (without the system white).
		SetBkColor(reinterpret_cast<HDC>(wp), T().card);
		r = reinterpret_cast<LRESULT>(g_brCard);
		return true;
	case WM_CTLCOLORSTATIC:
	{
		HWND c = reinterpret_cast<HWND>(lp);
		wchar_t cls[16];
		GetClassNameW(c, cls, ARRAYSIZE(cls));
		HDC dc = reinterpret_cast<HDC>(wp);
		if (_wcsicmp(cls, L"Edit") == 0)
		{
			// Read-only field.
			SetTextColor(dc, T().subtext);
			SetBkColor(dc, T().logBg);
			r = reinterpret_cast<LRESULT>(g_brLogBg);
			return true;
		}
		SetTextColor(dc, T().subtext);
		SetBkColor(dc, T().card);
		r = reinterpret_cast<LRESULT>(g_brCard);
		return true;
	}
	case WM_DRAWITEM:
	{
		const DRAWITEMSTRUCT* d = reinterpret_cast<const DRAWITEMSTRUCT*>(lp);
		if (d->CtlType == ODT_BUTTON)
		{
			PintaBotao(d, T().card);
			r = TRUE;
			return true;
		}
		return false;
	}
	case WM_COMMAND:
	{
		HWND c = reinterpret_cast<HWND>(lp);
		const WORD code = HIWORD(wp);
		if (c && code == BN_CLICKED && (GetWindowLongPtrW(c, GWLP_USERDATA) & B_MARCA))
		{
			LONG_PTR st = GetWindowLongPtrW(c, GWLP_USERDATA) ^ B_MARCADO;
			SetWindowLongPtrW(c, GWLP_USERDATA, st);
			InvalidateRect(c, nullptr, FALSE);
		}
		if (c && (code == EN_SETFOCUS || code == EN_KILLFOCUS))
			InvalidateRect(h, nullptr, FALSE);
		return false;
	}
	case WM_NOTIFY:
	{
		NMHDR* n = reinterpret_cast<NMHDR*>(lp);
		if (n->code == NM_CUSTOMDRAW)
		{
			wchar_t cls[32];
			GetClassNameW(n->hwndFrom, cls, ARRAYSIZE(cls));
			if (wcscmp(cls, WC_LISTVIEWW) == 0)
			{
				r = DesenhoLista(reinterpret_cast<NMLVCUSTOMDRAW*>(lp));
				return true;
			}
			if (wcscmp(cls, WC_HEADERW) == 0)
			{
				NMCUSTOMDRAW* cd = reinterpret_cast<NMCUSTOMDRAW*>(lp);
				if (cd->dwDrawStage == CDDS_PREPAINT)
				{
					RECT rc;
					GetClientRect(n->hwndFrom, &rc);
					Preenche(cd->hdc, rc, T().logBg);
					RECT base = { rc.left, rc.bottom - 1, rc.right, rc.bottom };
					Preenche(cd->hdc, base, T().border);
					r = CDRF_NOTIFYITEMDRAW;
				}
				else if (cd->dwDrawStage == CDDS_ITEMPREPAINT)
				{
					PintaCabecalho(cd);
					r = CDRF_SKIPDEFAULT;
				}
				else
					r = CDRF_DODEFAULT;
				return true;
			}
		}
		return false;
	}
	}
	return false;
}

//---------------------------------------------------------------------------------------------
// Panel

struct DadosPainel
{
	std::wstring titulo;
	std::wstring aviso;
};

LRESULT CALLBACK ProcPainel(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
	DadosPainel* d = reinterpret_cast<DadosPainel*>(GetWindowLongPtrW(h, GWLP_USERDATA));
	LRESULT r = 0;
	if (TrataComum(h, msg, wp, lp, r))
		return r;
	switch (msg)
	{
	case WM_NCCREATE:
		SetWindowLongPtrW(h, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(new DadosPainel()));
		break;
	case WM_NCDESTROY:
		delete d;
		SetWindowLongPtrW(h, GWLP_USERDATA, 0);
		break;
	case WM_ERASEBKGND:
		return 1;
	case WM_PAINT:
	{
		PAINTSTRUCT ps;
		HDC tela = BeginPaint(h, &ps);
		RECT rc;
		GetClientRect(h, &rc);
		{
			Buffer buf(tela, rc);
			Preenche(buf.dc, rc, T().bg);
			Arredondado(buf.dc, rc, 12, &T().card, &T().cardBorder);
			if (d && !d->titulo.empty())
			{
				RECT tr = { 18, 12, rc.right - 18, 36 };
				Escreve(buf.dc, g_f.titulo, T().text, d->titulo, tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
			}
			if (d && !d->aviso.empty())
			{
				RECT ar = { 18, rc.bottom - 30, rc.right - 18, rc.bottom - 8 };
				Escreve(buf.dc, g_f.texto, T().warning, d->aviso, ar, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
			}
			PintaMolduras(h, buf.dc);
		}
		EndPaint(h, &ps);
		return 0;
	}
	case WM_SIZE:
		InvalidateRect(h, nullptr, FALSE);
		break;
	case WM_COMMAND:
		return SendMessageW(g_principal, WM_COMMAND, wp, lp);
	case WM_NOTIFY:
		return SendMessageW(g_principal, WM_NOTIFY, wp, lp);
	}
	return DefWindowProcW(h, msg, wp, lp);
}

// Hover of the owner-draw buttons.
LRESULT CALLBACK SubBotao(HWND h, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR)
{
	switch (msg)
	{
	case WM_MOUSEMOVE:
		if (!(GetWindowLongPtrW(h, GWLP_USERDATA) & B_HOVER))
		{
			SetWindowLongPtrW(h, GWLP_USERDATA, GetWindowLongPtrW(h, GWLP_USERDATA) | B_HOVER);
			TRACKMOUSEEVENT t = { sizeof(t), TME_LEAVE, h, 0 };
			TrackMouseEvent(&t);
			InvalidateRect(h, nullptr, FALSE);
		}
		break;
	case WM_MOUSELEAVE:
		SetWindowLongPtrW(h, GWLP_USERDATA, GetWindowLongPtrW(h, GWLP_USERDATA) & ~B_HOVER);
		InvalidateRect(h, nullptr, FALSE);
		break;
	case WM_LBUTTONDBLCLK:
		// A double click on the checkbox counts as two clicks (owner-draw sends only one).
		SendMessageW(h, WM_LBUTTONDOWN, wp, lp);
		return 0;
	case WM_ERASEBKGND:
		return 1;	// WM_DRAWITEM paints everything
	}
	return DefSubclassProc(h, msg, wp, lp);
}

//---------------------------------------------------------------------------------------------
// Selector and the popup with search

struct DadosSeletor
{
	std::vector<Opcao> itens;
	int sel = -1;
	HFONT fonte = nullptr;
	bool hover = false;
};

struct DadosPopup
{
	HWND seletor = nullptr;
	HWND busca = nullptr;
	HWND lista = nullptr;
	std::vector<int> filtro;	// indexes into itens
};

DadosSeletor* DS(HWND s) { return reinterpret_cast<DadosSeletor*>(GetWindowLongPtrW(s, GWLP_USERDATA)); }

void Notifica(HWND c, WORD code)
{
	SendMessageW(GetParent(c), WM_COMMAND, MAKEWPARAM(GetDlgCtrlID(c), code), reinterpret_cast<LPARAM>(c));
}

void FechaPopup(bool devolveFoco)
{
	if (!g_popup)
		return;
	HWND p = g_popup;
	DadosPopup* d = reinterpret_cast<DadosPopup*>(GetWindowLongPtrW(p, GWLP_USERDATA));
	HWND s = d ? d->seletor : nullptr;
	g_popup = nullptr;
	DestroyWindow(p);
	if (devolveFoco && s && IsWindow(s))
		SetFocus(s);
}

void Filtra(DadosPopup* d)
{
	DadosSeletor* s = DS(d->seletor);
	std::wstring q = Texto(d->busca);
	CharLowerBuffW(&q[0], (DWORD)q.size());
	d->filtro.clear();
	SendMessageW(d->lista, WM_SETREDRAW, FALSE, 0);
	SendMessageW(d->lista, LB_RESETCONTENT, 0, 0);
	int alvo = 0;
	for (int i = 0; i < (int)s->itens.size(); ++i)
	{
		std::wstring t = s->itens[i].texto;
		CharLowerBuffW(&t[0], (DWORD)t.size());
		if (!q.empty() && t.find(q) == std::wstring::npos)
			continue;
		if (i == s->sel)
			alvo = (int)d->filtro.size();
		d->filtro.push_back(i);
		SendMessageW(d->lista, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(s->itens[i].texto.c_str()));
	}
	if (!d->filtro.empty())
		SendMessageW(d->lista, LB_SETCURSEL, q.empty() ? alvo : 0, 0);
	SendMessageW(d->lista, WM_SETREDRAW, TRUE, 0);
	InvalidateRect(d->lista, nullptr, TRUE);
}

void Escolhe(DadosPopup* d)
{
	const int i = (int)SendMessageW(d->lista, LB_GETCURSEL, 0, 0);
	HWND s = d->seletor;
	if (i >= 0 && i < (int)d->filtro.size())
	{
		DadosSeletor* ds = DS(s);
		const int novo = d->filtro[i];
		FechaPopup(true);
		if (novo != ds->sel)
		{
			ds->sel = novo;
			InvalidateRect(s, nullptr, FALSE);
			Notifica(s, ZN_MUDOU);
		}
		return;
	}
	FechaPopup(true);
}

LRESULT CALLBACK SubBusca(HWND h, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR ref)
{
	DadosPopup* d = reinterpret_cast<DadosPopup*>(ref);
	switch (msg)
	{
	case WM_GETDLGCODE:
		return DLGC_WANTALLKEYS | DefSubclassProc(h, msg, wp, lp);
	case WM_KEYDOWN:
		if (wp == VK_DOWN || wp == VK_UP || wp == VK_PRIOR || wp == VK_NEXT)
		{
			SendMessageW(d->lista, WM_KEYDOWN, wp, lp);
			return 0;
		}
		if (wp == VK_RETURN)
		{
			Escolhe(d);
			return 0;
		}
		if (wp == VK_ESCAPE || wp == VK_TAB)
		{
			FechaPopup(true);
			return 0;
		}
		break;
	case WM_CHAR:
		if (wp == VK_RETURN || wp == VK_ESCAPE || wp == VK_TAB)
			return 0;
		break;
	}
	return DefSubclassProc(h, msg, wp, lp);
}

LRESULT CALLBACK ProcPopup(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
	DadosPopup* d = reinterpret_cast<DadosPopup*>(GetWindowLongPtrW(h, GWLP_USERDATA));
	switch (msg)
	{
	case WM_NCCREATE:
		SetWindowLongPtrW(h, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(reinterpret_cast<CREATESTRUCTW*>(lp)->lpCreateParams));
		break;
	case WM_NCDESTROY:
		delete d;
		SetWindowLongPtrW(h, GWLP_USERDATA, 0);
		if (g_popup == h)
			g_popup = nullptr;
		break;
	case WM_ERASEBKGND:
		return 1;
	case WM_PAINT:
	{
		PAINTSTRUCT ps;
		HDC tela = BeginPaint(h, &ps);
		RECT rc;
		GetClientRect(h, &rc);
		{
			Buffer buf(tela, rc);
			Preenche(buf.dc, rc, T().card);
			RECT b = rc;
			FrameRect(buf.dc, &b, g_brLogBg);
			HBRUSH acc = CreateSolidBrush(T().btnBorderHot);
			FrameRect(buf.dc, &b, acc);
			DeleteObject(acc);
			if (d && d->busca)
			{
				RECT r;
				GetWindowRect(d->busca, &r);
				MapWindowPoints(nullptr, h, reinterpret_cast<POINT*>(&r), 2);
				InflateRect(&r, 8, 6);
				Arredondado(buf.dc, r, 6, &T().bg, &T().accent);
			}
		}
		EndPaint(h, &ps);
		return 0;
	}
	case WM_CTLCOLOREDIT:
		SetTextColor(reinterpret_cast<HDC>(wp), T().text);
		SetBkColor(reinterpret_cast<HDC>(wp), T().bg);
		return reinterpret_cast<LRESULT>(g_brBg);
	case WM_CTLCOLORLISTBOX:
		SetTextColor(reinterpret_cast<HDC>(wp), T().text);
		SetBkColor(reinterpret_cast<HDC>(wp), T().card);
		return reinterpret_cast<LRESULT>(g_brCard);
	case WM_MEASUREITEM:
		reinterpret_cast<MEASUREITEMSTRUCT*>(lp)->itemHeight = 26;
		return TRUE;
	case WM_DRAWITEM:
	{
		const DRAWITEMSTRUCT* di = reinterpret_cast<const DRAWITEMSTRUCT*>(lp);
		if (!d || di->itemID == (UINT)-1)
			return TRUE;
		RECT rc = di->rcItem;
		const bool sel = (di->itemState & ODS_SELECTED) != 0;
		Preenche(di->hDC, rc, T().card);
		if (sel)
		{
			RECT s = rc;
			InflateRect(&s, -3, -1);
			Arredondado(di->hDC, s, 5, &T().pillOnBg, nullptr);
			RECT barra = { s.left, s.top + 6, s.left + 3, s.bottom - 6 };
			Arredondado(di->hDC, barra, 1.5f, &T().accent, nullptr);
		}
		DadosSeletor* ds = DS(d->seletor);
		const int idx = (int)di->itemID < (int)d->filtro.size() ? d->filtro[di->itemID] : -1;
		if (idx >= 0)
		{
			RECT tr = rc;
			tr.left += 12;
			tr.right -= 8;
			const std::wstring& t = ds->itens[idx].texto;
			HFONT f = (ds->fonte && TemHangul(t)) ? ds->fonte : g_f.texto;
			Escreve(di->hDC, f, sel ? T().pillOnText : T().text, t, tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
		}
		return TRUE;
	}
	case WM_COMMAND:
		if (d && reinterpret_cast<HWND>(lp) == d->busca && HIWORD(wp) == EN_CHANGE)
			Filtra(d);
		else if (d && reinterpret_cast<HWND>(lp) == d->lista && (HIWORD(wp) == LBN_SELCHANGE || HIWORD(wp) == LBN_DBLCLK))
		{
			if (HIWORD(wp) == LBN_DBLCLK || (GetKeyState(VK_LBUTTON) & 0x8000))
				Escolhe(d);
		}
		return 0;
	case WM_ACTIVATE:
		if (LOWORD(wp) == WA_INACTIVE && g_popup == h)
			PostMessageW(h, WM_CLOSE, 0, 0);
		return 0;
	case WM_CLOSE:
		if (g_popup == h)
			FechaPopup(false);
		return 0;
	}
	return DefWindowProcW(h, msg, wp, lp);
}

void AbrePopup(HWND s, const std::wstring& inicial)
{
	FechaPopup(false);
	DadosSeletor* ds = DS(s);
	if (!ds || ds->itens.empty() || !IsWindowEnabled(s))
		return;
	RECT r;
	GetWindowRect(s, &r);
	const int linhas = std::min(12, (int)ds->itens.size());
	const int w = std::max(280, (int)(r.right - r.left));
	const int h = 8 + 34 + 8 + linhas * 26 + 6;
	MONITORINFO mi = { sizeof(mi) };
	GetMonitorInfoW(MonitorFromRect(&r, MONITOR_DEFAULTTONEAREST), &mi);
	int x = r.left, y = r.bottom + 4;
	if (y + h > mi.rcWork.bottom)
		y = r.top - 4 - h;
	if (x + w > mi.rcWork.right)
		x = mi.rcWork.right - w;
	DadosPopup* d = new DadosPopup();
	d->seletor = s;
	HWND p = CreateWindowExW(WS_EX_TOOLWINDOW, kPopup, L"", WS_POPUP | WS_CLIPCHILDREN, x, y, w, h, Raiz(s), nullptr, g_inst, d);
	if (!p)
		return;
	g_popup = p;
	d->busca = CreateWindowExW(0, L"EDIT", inicial.c_str(), WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, 18, 8 + 8, w - 36, 18, p, nullptr, g_inst, nullptr);
	SendMessageW(d->busca, WM_SETFONT, reinterpret_cast<WPARAM>(g_f.texto), FALSE);
	SendMessageW(d->busca, EM_SETCUEBANNER, TRUE, reinterpret_cast<LPARAM>(ZuiTr(L"Type to search", L"Digite para buscar", L"Escribe para buscar", L"Nhập để tìm")));
	SetWindowSubclass(d->busca, SubBusca, 1, reinterpret_cast<DWORD_PTR>(d));
	d->lista = CreateWindowExW(0, L"LISTBOX", L"", WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_OWNERDRAWFIXED | LBS_HASSTRINGS | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT,
		4, 8 + 34 + 8, w - 8, h - (8 + 34 + 8) - 4, p, nullptr, g_inst, nullptr);
	Escuro(d->lista);
	Filtra(d);
	ShowWindow(p, SW_SHOW);
	SetFocus(d->busca);
	SendMessageW(d->busca, EM_SETSEL, inicial.size(), inicial.size());
}

LRESULT CALLBACK ProcSeletor(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
	DadosSeletor* d = DS(h);
	switch (msg)
	{
	case WM_NCCREATE:
		SetWindowLongPtrW(h, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(new DadosSeletor()));
		break;
	case WM_NCDESTROY:
		delete d;
		SetWindowLongPtrW(h, GWLP_USERDATA, 0);
		break;
	case WM_GETDLGCODE:
		return DLGC_WANTARROWS | DLGC_WANTCHARS;
	case WM_SETFOCUS:
	case WM_KILLFOCUS:
	case WM_ENABLE:
		InvalidateRect(h, nullptr, FALSE);
		return 0;
	case WM_MOUSEMOVE:
		if (d && !d->hover)
		{
			d->hover = true;
			TRACKMOUSEEVENT t = { sizeof(t), TME_LEAVE, h, 0 };
			TrackMouseEvent(&t);
			InvalidateRect(h, nullptr, FALSE);
		}
		return 0;
	case WM_MOUSELEAVE:
		if (d)
			d->hover = false;
		InvalidateRect(h, nullptr, FALSE);
		return 0;
	case WM_LBUTTONDOWN:
		SetFocus(h);
		AbrePopup(h, L"");
		return 0;
	case WM_SYSKEYDOWN:
		if (wp == VK_DOWN)
		{
			AbrePopup(h, L"");
			return 0;
		}
		break;
	case WM_KEYDOWN:
		if (!d)
			break;
		if (wp == VK_F4 || wp == VK_RETURN || wp == VK_SPACE)
		{
			AbrePopup(h, L"");
			return 0;
		}
		if ((wp == VK_DOWN || wp == VK_UP) && !d->itens.empty())
		{
			int n = d->sel + (wp == VK_DOWN ? 1 : -1);
			n = std::max(0, std::min((int)d->itens.size() - 1, n));
			if (n != d->sel)
			{
				d->sel = n;
				InvalidateRect(h, nullptr, FALSE);
				Notifica(h, ZN_MUDOU);
			}
			return 0;
		}
		break;
	case WM_CHAR:
		if (wp > 32 && wp != 127)
		{
			AbrePopup(h, std::wstring(1, (wchar_t)wp));
			return 0;
		}
		return 0;
	case WM_ERASEBKGND:
		return 1;
	case WM_PAINT:
	{
		PAINTSTRUCT ps;
		HDC tela = BeginPaint(h, &ps);
		RECT rc;
		GetClientRect(h, &rc);
		{
			Buffer buf(tela, rc);
			Preenche(buf.dc, rc, T().card);
			const bool foco = GetFocus() == h;
			const bool ligado = IsWindowEnabled(h) != FALSE;
			const COLORREF fundo = ligado ? T().bg : T().logBg;
			const COLORREF borda = foco ? T().accent : (d && d->hover && ligado ? T().btnBorderHot : (ligado ? T().btnBorder : T().border));
			Arredondado(buf.dc, rc, 8, &fundo, &borda, foco ? 1.5f : 1.0f);
			if (d && d->sel >= 0 && d->sel < (int)d->itens.size())
			{
				RECT tr = { rc.left + 10, rc.top, rc.right - 28, rc.bottom };
				const std::wstring& t = d->itens[d->sel].texto;
				HFONT f = (d->fonte && TemHangul(t)) ? d->fonte : g_f.texto;
				Escreve(buf.dc, f, ligado ? T().text : T().subtext, t, tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
			}
			// Chevron
			Gdiplus::Graphics g(buf.dc);
			g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
			Gdiplus::Pen pen(GC(ligado ? T().subtext : T().time), 1.6f);
			const float cx = (float)rc.right - 16, cy = (float)(rc.top + rc.bottom) / 2;
			Gdiplus::PointF p[3] = { { cx - 4, cy - 2 }, { cx, cy + 2 }, { cx + 4, cy - 2 } };
			g.DrawLines(&pen, p, 3);
		}
		EndPaint(h, &ps);
		return 0;
	}
	}
	return DefWindowProcW(h, msg, wp, lp);
}

//---------------------------------------------------------------------------------------------
// Item grid

struct DadosGrade
{
	itens::Grade* g = nullptr;
	const itens::Catalogo* cat = nullptr;
	Descreve descreve;
	int sel = -1, alvo = -1, hover = -1;
	bool somenteLeitura = false;
	int u = 32;
	// drag
	bool apertou = false, arrastando = false;
	POINT inicio{};
	int origem = -1, pegaX = 0, pegaY = 0, destino = -1;
	bool destinoOk = false;
	HWND dica = nullptr;
	std::wstring textoDica;
	// 3D mode (the item as in the game) and the game's tooltip
	bool modo3d = false;
	DicaJogo dicaJogo;
	itens::Item itemDica;
	bool dicaDoJogo = false;
};

DadosGrade* DG(HWND h) { return reinterpret_cast<DadosGrade*>(GetWindowLongPtrW(h, GWLP_USERDATA)); }

bool EhBau(const DadosGrade* d) { return d->g && d->g->bau; }

// The equipment block is 160 x 146 client units (8 x 7.3 cells); the grid sits one cell after it.
int OrigemX(const DadosGrade* d) { return EhBau(d) ? 0 : d->u * 9; }

// Margin around everything, one cell (20 client units): in 3D mode the item leaves its box and goes past
// the edges (RenderInterface3D draws on the whole screen, with no clipping), and the grid window would cut
// what goes past the first and last row or column (wings in the wing slot, 2 x 3 armors).
int Folga(const DadosGrade* d) { return d->u; }

// The 12 slots in the client's inventory layout (RenderEquipmentBox): helper, helm and wing on top;
// weapon, pendant, armor and shield in the middle; gloves, ring, pants, ring and boots at the bottom.
RECT RetEquip(const DadosGrade* d, int pos)
{
	const POINT p = render::PosicaoLugar(pos, d->u);
	const SIZE t = render::TamanhoLugar(pos, d->u);
	RECT r = { p.x, p.y, p.x + t.cx, p.y + t.cy };
	OffsetRect(&r, Folga(d) + 1, Folga(d) + 1);
	return r;
}

RECT RetCelulas(const DadosGrade* d, int x, int y, int w, int h)
{
	const int ox = Folga(d) + OrigemX(d) + 1, oy = Folga(d) + 1;
	RECT r = { ox + x * d->u, oy + y * d->u, ox + (x + w) * d->u, oy + (y + h) * d->u };
	return r;
}

RECT RetItem(const DadosGrade* d, int pos)
{
	if (!EhBau(d) && pos < itens::kEquipamento)
		return RetEquip(d, pos);
	int w = 1, h = 1;
	if (d->cat && pos >= 0 && pos < (int)d->g->slots.size() && !d->g->slots[pos].Vazio())
		d->cat->Tamanho(d->g->slots[pos].tipo, w, h);
	return RetCelulas(d, d->g->X(pos), d->g->Y(pos), w, h);
}

// What is under the point: item (slot) and, if there is no item, the empty slot (target).
void Acerta(const DadosGrade* d, POINT pt, int& item, int& lugar, int& cx, int& cy)
{
	item = lugar = -1;
	cx = cy = -1;
	if (!d->g)
		return;
	if (!EhBau(d))
		for (int pos = 0; pos < itens::kEquipamento; ++pos)
		{
			RECT r = RetEquip(d, pos);
			if (PtInRect(&r, pt))
			{
				lugar = pos;
				if (!d->g->slots[pos].Vazio())
					item = pos;
				return;
			}
		}
	const int ox = Folga(d) + OrigemX(d) + 1, oy = Folga(d) + 1;
	if (pt.x < ox || pt.y < oy)
		return;
	cx = (pt.x - ox) / d->u;
	cy = (pt.y - oy) / d->u;
	if (cx >= itens::kColunas || cy >= d->g->Linhas())
	{
		cx = cy = -1;
		return;
	}
	if (d->cat)
		item = d->g->Dono(*d->cat, cx, cy);
	lugar = d->g->Indice(cx, cy);
}

void Notif(HWND h, WORD code)
{
	SendMessageW(GetParent(h), WM_COMMAND, MAKEWPARAM(GetDlgCtrlID(h), code), reinterpret_cast<LPARAM>(h));
}

bool DestinoValido(const DadosGrade* d, int destino)
{
	if (destino < 0 || d->origem < 0 || !d->cat)
		return false;
	const itens::Item& it = d->g->slots[d->origem];
	if (!EhBau(d) && destino < itens::kEquipamento)
	{
		if (!d->g->slots[destino].Vazio() && destino != d->origem)
			return false;
		int outra = -1;
		const int outraPos = destino == itens::EQ_ARMA_DIREITA ? itens::EQ_ARMA_ESQUERDA : (destino == itens::EQ_ARMA_ESQUERDA ? itens::EQ_ARMA_DIREITA : -1);
		if (outraPos >= 0 && outraPos != d->origem)
			outra = d->g->slots[outraPos].tipo;
		return itens::CabeNoEquipamento(*d->cat, it.tipo, destino, outra);
	}
	return d->g->Cabe(*d->cat, it, destino, d->origem);
}

void EscondeDica(DadosGrade* d)
{
	if (d->dica && IsWindowVisible(d->dica))
		ShowWindow(d->dica, SW_HIDE);
	d->textoDica.clear();
}

void MostraDica(HWND h, DadosGrade* d, const std::wstring& texto, const itens::Item* item)
{
	if (!d->dica)
	{
		d->dica = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_TOPMOST | WS_EX_NOACTIVATE, kDica, L"", WS_POPUP, 0, 0, 10, 10, h, nullptr, g_inst, nullptr);
		if (d->dica)
			SetWindowLongPtrW(d->dica, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(d));
	}
	if (!d->dica)
		return;
	POINT pt;
	GetCursorPos(&pt);
	// 3D mode with the client: the game's tooltip (lines, order and colors of the client).
	if (item && d->modo3d && d->dicaJogo.pode && d->dicaJogo.pode(*item))
	{
		d->dicaDoJogo = true;
		d->itemDica = *item;
		d->textoDica = texto;
		HDC dc = GetDC(d->dica);
		const SIZE t = d->dicaJogo.mede(dc, *item);
		ReleaseDC(d->dica, dc);
		MONITORINFO mi = { sizeof(mi) };
		GetMonitorInfoW(MonitorFromPoint(pt, MONITOR_DEFAULTTONEAREST), &mi);
		int x = pt.x + 18, y = pt.y + 20;
		if (x + t.cx > mi.rcWork.right) x = pt.x - t.cx - 8;
		if (y + t.cy > mi.rcWork.bottom) y = pt.y - t.cy - 8;
		SetWindowPos(d->dica, HWND_TOPMOST, x, y, t.cx, t.cy, SWP_NOACTIVATE | SWP_SHOWWINDOW);
		InvalidateRect(d->dica, nullptr, FALSE);
		return;
	}
	d->dicaDoJogo = false;
	if (texto != d->textoDica)
	{
		d->textoDica = texto;
		SetWindowTextW(d->dica, texto.c_str());
	}
	HDC dc = GetDC(d->dica);
	HGDIOBJ old = SelectObject(dc, g_f.coreano);
	RECT m = { 0, 0, 420, 0 };
	DrawTextW(dc, texto.c_str(), (int)texto.size(), &m, DT_CALCRECT | DT_NOPREFIX | DT_WORDBREAK);
	SelectObject(dc, old);
	ReleaseDC(d->dica, dc);
	const int w = m.right + 28, hh = m.bottom + 20;
	MONITORINFO mi = { sizeof(mi) };
	GetMonitorInfoW(MonitorFromPoint(pt, MONITOR_DEFAULTTONEAREST), &mi);
	int x = pt.x + 18, y = pt.y + 20;
	if (x + w > mi.rcWork.right) x = pt.x - w - 8;
	if (y + hh > mi.rcWork.bottom) y = pt.y - hh - 8;
	SetWindowPos(d->dica, HWND_TOPMOST, x, y, w, hh, SWP_NOACTIVATE | SWP_SHOWWINDOW);
	InvalidateRect(d->dica, nullptr, FALSE);
}

LRESULT CALLBACK ProcDica(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
	if (msg == WM_PAINT)
	{
		PAINTSTRUCT ps;
		HDC tela = BeginPaint(h, &ps);
		RECT rc;
		GetClientRect(h, &rc);
		{
			Buffer buf(tela, rc);
			Preenche(buf.dc, rc, T().logBg);
			HBRUSH b = CreateSolidBrush(T().btnBorderHot);
			FrameRect(buf.dc, &rc, b);
			DeleteObject(b);
			DadosGrade* d = reinterpret_cast<DadosGrade*>(GetWindowLongPtrW(h, GWLP_USERDATA));
			if (d && d->dicaDoJogo && d->dicaJogo.desenha)
				d->dicaJogo.desenha(buf.dc, 0, 0, d->itemDica);
			else
			{
				wchar_t texto[2048];
				GetWindowTextW(h, texto, ARRAYSIZE(texto));
				RECT tr = rc;
				InflateRect(&tr, -14, -10);
				Escreve(buf.dc, g_f.coreano, T().text, texto, tr, DT_LEFT | DT_WORDBREAK);
			}
		}
		EndPaint(h, &ps);
		return 0;
	}
	if (msg == WM_ERASEBKGND)
		return 1;
	if (msg == WM_NCHITTEST)
		return HTTRANSPARENT;
	return DefWindowProcW(h, msg, wp, lp);
}

void PintaItem(HDC dc, const DadosGrade* d, int pos, RECT r, bool fantasma)
{
	if (pos < 0 || pos >= (int)d->g->slots.size())
		return;
	const itens::Item& it = d->g->slots[pos];
	InflateRect(&r, -2, -2);
	const bool conhecido = d->cat && (*d->cat)[it.tipo].existe;
	COLORREF fundo = it.exc ? Mistura(T().card, T().okDot, 22) : Mistura(T().card, T().accent, 14);
	if (pos == d->hover && !fantasma)
		fundo = Mistura(fundo, T().text, 8);
	COLORREF borda = !conhecido ? T().error : (it.exc ? Mistura(T().okDot, T().card, 35) : T().btnBorderHot);
	float esp = 1.0f;
	if (pos == d->sel)
	{
		borda = T().accent;
		esp = 2.0f;
	}
	Arredondado(dc, r, 5, &fundo, &borda, esp);
	RECT tr = r;
	InflateRect(&tr, -3, -2);
	const std::wstring nome = d->cat ? d->cat->Nome(it.tipo) : L"?";
	if (it.nivel > 0)
	{
		wchar_t nv[8];
		swprintf_s(nv, L"+%d", it.nivel);
		RECT nr = tr;
		Escreve(dc, g_f.pequeno, T().accent, nv, nr, DT_LEFT | DT_TOP | DT_SINGLELINE);
		tr.top += 11;
	}
	if (tr.bottom - tr.top >= 11)
		Escreve(dc, g_f.coreanoP, it.exc ? T().okText : T().text, nome, tr, DT_CENTER | DT_WORDBREAK | DT_END_ELLIPSIS | DT_EDITCONTROL);
}

const wchar_t* NomeLugar(int pos)
{
	switch (pos)
	{
	case 0: return ZuiTr(L"Weapon", L"Arma", L"Arma", L"Vũ khí");
	case 1: return ZuiTr(L"Shield", L"Escudo", L"Escudo", L"Khiên");
	case 2: return ZuiTr(L"Helm", L"Elmo", L"Yelmo", L"Mũ");
	case 3: return ZuiTr(L"Armor", L"Armadura", L"Armadura", L"Giáp");
	case 4: return ZuiTr(L"Pants", L"Calça", L"Pantalón", L"Quần");
	case 5: return ZuiTr(L"Gloves", L"Luvas", L"Guantes", L"Găng");
	case 6: return ZuiTr(L"Boots", L"Botas", L"Botas", L"Giày");
	case 7: return ZuiTr(L"Wings", L"Asa", L"Alas", L"Cánh");
	case 8: return ZuiTr(L"Pet", L"Ajudante", L"Mascota", L"Thú");
	case 9: return ZuiTr(L"Pendant", L"Colar", L"Collar", L"Dây chuyền");
	default: return ZuiTr(L"Ring", L"Anel", L"Anillo", L"Nhẫn");
	}
}

// The cached image in the rectangle (same size; otherwise stretched). alpha < 255: half transparent.
void Copia(HDC dc, HBITMAP b, const RECT& r, BYTE alfa = 255)
{
	BITMAP bm;
	if (!GetObjectW(b, sizeof(bm), &bm))
		return;
	HDC m = CreateCompatibleDC(dc);
	HGDIOBJ old = SelectObject(m, b);
	if (alfa == 255)
	{
		SetStretchBltMode(dc, HALFTONE);
		StretchBlt(dc, r.left, r.top, r.right - r.left, r.bottom - r.top, m, 0, 0, bm.bmWidth, bm.bmHeight, SRCCOPY);
	}
	else
	{
		BLENDFUNCTION bf = { AC_SRC_OVER, 0, alfa, 0 };
		GdiAlphaBlend(dc, r.left, r.top, r.right - r.left, r.bottom - r.top, m, 0, 0, bm.bmWidth, bm.bmHeight, bf);
	}
	SelectObject(m, old);
	DeleteDC(m);
}

// The potion stack (14,0 to 14,8) shows the quantity in the corner, like RenderGridItems (RenderNumber2D,
// color 1.0 / 0.9 / 0.7).
void Quantidade(HDC dc, const itens::Item& it, const RECT& r)
{
	if (it.tipo >= itens::Tipo(14, 0) && it.tipo <= itens::Tipo(14, 8) && it.dur > 1)
	{
		wchar_t n[8];
		swprintf_s(n, L"%d", it.dur);
		RECT t = r;
		InflateRect(&t, -3, -1);
		Escreve(dc, g_f.pequeno, RGB(255, 230, 179), n, t, DT_RIGHT | DT_TOP | DT_SINGLELINE);
	}
}

void PintaItem(HDC dc, const DadosGrade* d, int pos, RECT r, bool fantasma);

// The item image (premultiplied alpha) over what is already in the DC; alpha < 255: half transparent.
void CopiaItem(HDC dc, HBITMAP b, const RECT& r, BYTE alfa = 255)
{
	BITMAP bm;
	if (!GetObjectW(b, sizeof(bm), &bm))
		return;
	HDC m = CreateCompatibleDC(dc);
	HGDIOBJ old = SelectObject(m, b);
	BLENDFUNCTION bf = { AC_SRC_OVER, 0, alfa, AC_SRC_ALPHA };
	GdiAlphaBlend(dc, r.left, r.top, r.right - r.left, r.bottom - r.top, m, 0, 0, bm.bmWidth, bm.bmHeight, bf);
	SelectObject(m, old);
	DeleteDC(m);
}

// 3D mode: as in the client, first all the backgrounds (RenderEquipmentBox, RenderItemsBoxes) and then
// all the items (RenderInterface3D: RenderEqiupment3D in the order 8, 7, 2, 3, 4, 0, 1, 5, 6, 9, 10, 11 and
// the grid row by row), without clipping: an item bigger than its box goes over the neighboring edges. The
// item that has not arrived yet, or whose model failed, is drawn in simple mode.
void Pinta3D(HWND h, HDC dc, DadosGrade* d)
{
	RECT rc;
	GetClientRect(h, &rc);
	Preenche(dc, rc, T().card);
	auto estadoItem = [d](int pos) { return (pos == d->sel || pos == d->hover) ? render::E_SOB : render::E_OCUPADO; };
	// Drag target on the grid: blue cells (fits) or red cells (does not fit), as in the client.
	RECT dest = { -1, -1, -1, -1 };
	if (d->arrastando && d->destino >= 0 && d->g->NaGrade(d->destino) && d->cat)
	{
		int w = 1, hh = 1;
		d->cat->Tamanho(d->g->slots[d->origem].tipo, w, hh);
		dest = { d->g->X(d->destino), d->g->Y(d->destino), d->g->X(d->destino) + w, d->g->Y(d->destino) + hh };
	}
	const int estDest = d->destinoOk ? render::E_SOB : render::E_INVALIDO;
	auto ativo = [d](int pos) { const itens::Item& it = d->g->slots[pos]; return !it.Vazio() && !(d->arrastando && pos == d->origem); };

	// 1. Backgrounds
	if (!EhBau(d))
		for (int pos = 0; pos < itens::kEquipamento; ++pos)
		{
			render::Chave k;
			k.lugar = pos;
			k.u = d->u;
			k.estado = ativo(pos) ? estadoItem(pos) : render::E_VAZIO;
			if (d->arrastando && d->destino == pos)
				k.estado = estDest;
			else if (pos == d->alvo && d->sel < 0)
				k.estado = render::E_SOB;
			const RECT r = RetEquip(d, pos);
			HBITMAP b = render::Pega(k, h);
			if (b)
				Copia(dc, b, r);
			else
			{
				RECT f = r;
				InflateRect(&f, -1, -1);
				Arredondado(dc, f, 3, &T().logBg, &T().border);
			}
		}
	const int linhas = d->g->Linhas();
	for (int y = 0; y < linhas; ++y)
		for (int x = 0; x < itens::kColunas; ++x)
		{
			const int dono = d->cat ? d->g->Dono(*d->cat, x, y) : -1;
			render::Chave k;
			k.u = d->u;
			k.ocupado = dono >= 0 && ativo(dono);
			k.estado = k.ocupado ? estadoItem(dono) : render::E_VAZIO;
			if (x >= dest.left && x < dest.right && y >= dest.top && y < dest.bottom)
				k.estado = estDest;
			else if (!k.ocupado && d->alvo >= 0 && d->sel < 0 && d->g->NaGrade(d->alvo) && d->g->X(d->alvo) == x && d->g->Y(d->alvo) == y)
				k.estado = render::E_SOB;
			const RECT r = RetCelulas(d, x, y, 1, 1);
			HBITMAP b = render::Pega(k, h);
			if (b)
				Copia(dc, b, r);
			else
				Preenche(dc, r, T().logBg);
		}

	// 2. Items, in the client's order
	auto pintaItem = [&](int pos, const RECT& caixa, render::Chave k) {
		const itens::Item& it = d->g->slots[pos];
		k.tipo = it.tipo;
		k.nivel = it.nivel;
		k.exc = it.exc != 0;
		k.u = d->u;
		k.estado = render::E_OCUPADO;
		bool falhou = false;
		HBITMAP b = render::Pega(k, h, &falhou);
		if (b && !falhou)
			CopiaItem(dc, b, render::RetanguloItem(k, caixa));
		else
			PintaItem(dc, d, pos, caixa, false);
	};
	if (!EhBau(d))
	{
		static const int kOrdem[itens::kEquipamento] = { 8, 7, 2, 3, 4, 0, 1, 5, 6, 9, 10, 11 };
		for (int pos : kOrdem)
			if (ativo(pos))
			{
				render::Chave k;
				k.lugar = pos;
				pintaItem(pos, RetEquip(d, pos), k);
			}
	}
	for (int pos = d->g->Primeiro(); pos < (int)d->g->slots.size(); ++pos)
	{
		if (!ativo(pos))
			continue;
		int w = 1, hh = 1;
		if (d->cat)
			d->cat->Tamanho(d->g->slots[pos].tipo, w, hh);
		render::Chave k;
		k.celulasW = w;
		k.celulasH = hh;
		pintaItem(pos, RetItem(d, pos), k);
	}

	// 3. On top: potion quantity and the selection outline
	for (int pos = 0; pos < (int)d->g->slots.size(); ++pos)
	{
		if (!ativo(pos) || (!EhBau(d) && pos < itens::kEquipamento && pos != d->sel))
			continue;
		const RECT r = RetItem(d, pos);
		if (EhBau(d) || pos >= itens::kEquipamento)
			Quantidade(dc, d->g->slots[pos], r);
		if (pos == d->sel)
			Arredondado(dc, r, 2, nullptr, &T().accent, 1.0f);
	}

	// 4. The dragged item, half transparent, at the destination.
	if (d->arrastando && d->destino >= 0 && d->origem >= 0 && d->cat)
	{
		const itens::Item& it = d->g->slots[d->origem];
		render::Chave k;
		k.tipo = it.tipo;
		k.nivel = it.nivel;
		k.exc = it.exc != 0;
		k.u = d->u;
		RECT r;
		if (!EhBau(d) && d->destino < itens::kEquipamento)
		{
			k.lugar = d->destino;
			r = RetEquip(d, d->destino);
		}
		else
		{
			int w = 1, hh = 1;
			d->cat->Tamanho(it.tipo, w, hh);
			k.celulasW = w;
			k.celulasH = hh;
			r = RetCelulas(d, d->g->X(d->destino), d->g->Y(d->destino), w, hh);
		}
		HBITMAP b = render::Pega(k, h);
		if (b)
			CopiaItem(dc, b, render::RetanguloItem(k, r), 170);
	}
	if (GetFocus() == h && MostraFoco(h))
	{
		RECT f = rc;
		Arredondado(dc, f, 6, nullptr, &T().accent, 1.0f);
	}
}

void PintaGrade(HWND h, HDC dc, DadosGrade* d)
{
	if (d->g && d->modo3d && render::Ativo())
	{
		Pinta3D(h, dc, d);
		return;
	}

	RECT rc;
	GetClientRect(h, &rc);
	Preenche(dc, rc, T().card);
	if (!d->g)
		return;
	// Equipment
	if (!EhBau(d))
	{
		for (int pos = 0; pos < itens::kEquipamento; ++pos)
		{
			RECT r = RetEquip(d, pos);
			InflateRect(&r, -1, -1);
			const COLORREF fundo = (pos == d->alvo && d->sel < 0) ? T().pillOnBg : T().logBg;
			const COLORREF borda = (pos == d->alvo && d->sel < 0) ? T().accent : T().border;
			Arredondado(dc, r, 6, &fundo, &borda);
			if (d->g->slots[pos].Vazio())
				Escreve(dc, g_f.pequeno, T().time, NomeLugar(pos), r, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
		}
	}
	// Cells
	const int linhas = d->g->Linhas();
	RECT fundo = RetCelulas(d, 0, 0, itens::kColunas, linhas);
	InflateRect(&fundo, 1, 1);
	Arredondado(dc, fundo, 6, &T().logBg, &T().border);
	HPEN pen = CreatePen(PS_SOLID, 1, Mistura(T().logBg, T().border, 70));
	HGDIOBJ oldPen = SelectObject(dc, pen);
	for (int x = 1; x < itens::kColunas; ++x)
	{
		RECT a = RetCelulas(d, x, 0, 1, linhas);
		MoveToEx(dc, a.left, a.top + 1, nullptr);
		LineTo(dc, a.left, a.bottom - 1);
	}
	for (int y = 1; y < linhas; ++y)
	{
		RECT a = RetCelulas(d, 0, y, itens::kColunas, 1);
		MoveToEx(dc, a.left + 1, a.top, nullptr);
		LineTo(dc, a.right - 1, a.top);
	}
	SelectObject(dc, oldPen);
	DeleteObject(pen);
	if (d->alvo >= 0 && d->sel < 0 && d->g->NaGrade(d->alvo))
	{
		RECT a = RetCelulas(d, d->g->X(d->alvo), d->g->Y(d->alvo), 1, 1);
		Arredondado(dc, a, 4, &T().pillOnBg, &T().accent);
	}
	// Items
	for (int pos = 0; pos < (int)d->g->slots.size(); ++pos)
	{
		if (d->g->slots[pos].Vazio())
			continue;
		if (d->arrastando && pos == d->origem)
		{
			RECT r = RetItem(d, pos);
			InflateRect(&r, -2, -2);
			Arredondado(dc, r, 5, nullptr, &T().btnBorder);
			continue;
		}
		PintaItem(dc, d, pos, RetItem(d, pos), false);
	}
	// Drag: where the item will land (green fits, red does not).
	if (d->arrastando && d->destino >= 0)
	{
		RECT r;
		if (!EhBau(d) && d->destino < itens::kEquipamento)
			r = RetEquip(d, d->destino);
		else
		{
			int w = 1, hh = 1;
			d->cat->Tamanho(d->g->slots[d->origem].tipo, w, hh);
			r = RetCelulas(d, d->g->X(d->destino), d->g->Y(d->destino), w, hh);
		}
		const COLORREF c = d->destinoOk ? T().okDot : T().error;
		const COLORREF f = Mistura(T().logBg, c, 30);
		InflateRect(&r, -1, -1);
		Arredondado(dc, r, 5, &f, &c, 2.0f);
	}
	if (GetFocus() == h && MostraFoco(h))
	{
		RECT f = rc;
		Arredondado(dc, f, 6, nullptr, &T().accent, 1.0f);
	}
}

LRESULT CALLBACK ProcGrade(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
	DadosGrade* d = DG(h);
	switch (msg)
	{
	case WM_NCCREATE:
		SetWindowLongPtrW(h, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(new DadosGrade()));
		break;
	case WM_NCDESTROY:
		if (d && d->dica)
			DestroyWindow(d->dica);
		delete d;
		SetWindowLongPtrW(h, GWLP_USERDATA, 0);
		break;
	case WM_SIZE:
	{
		if (d)
		{
			RECT rc;
			GetClientRect(h, &rc);
			const SIZE s = GradeTamanho(h, rc.right, rc.bottom);
			(void)s;
		}
		InvalidateRect(h, nullptr, FALSE);
		break;
	}
	case WM_GETDLGCODE:
		return DLGC_WANTARROWS;
	case render::WM_RENDER_PRONTO:
	{
		// Several images arrive together: drops the repeated ones from the queue and paints once.
		MSG m;
		while (PeekMessageW(&m, h, render::WM_RENDER_PRONTO, render::WM_RENDER_PRONTO, PM_REMOVE))
		{
		}
		InvalidateRect(h, nullptr, FALSE);
		Notif(h, ZN_RENDER);
		return 0;
	}
	case WM_SETFOCUS:
	case WM_KILLFOCUS:
		InvalidateRect(h, nullptr, FALSE);
		return 0;
	case WM_ERASEBKGND:
		return 1;
	case WM_PAINT:
	{
		PAINTSTRUCT ps;
		HDC tela = BeginPaint(h, &ps);
		RECT rc;
		GetClientRect(h, &rc);
		{
			Buffer buf(tela, rc);
			if (d)
				PintaGrade(h, buf.dc, d);
		}
		EndPaint(h, &ps);
		return 0;
	}
	case WM_LBUTTONDOWN:
	{
		SetFocus(h);
		if (!d || !d->g)
			return 0;
		POINT pt = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
		int item, lugar, cx, cy;
		Acerta(d, pt, item, lugar, cx, cy);
		EscondeDica(d);
		if (item >= 0)
		{
			d->sel = item;
			d->alvo = -1;
			d->apertou = true;
			d->inicio = pt;
			d->origem = item;
			d->pegaX = (cx >= 0 && d->g->NaGrade(item)) ? cx - d->g->X(item) : 0;
			d->pegaY = (cy >= 0 && d->g->NaGrade(item)) ? cy - d->g->Y(item) : 0;
			SetCapture(h);
		}
		else
		{
			d->sel = -1;
			d->alvo = lugar;
		}
		InvalidateRect(h, nullptr, FALSE);
		Notif(h, ZN_SELECAO);
		return 0;
	}
	case WM_MOUSEMOVE:
	{
		if (!d || !d->g)
			return 0;
		POINT pt = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
		if (d->apertou && !d->arrastando && !d->somenteLeitura &&
			(abs(pt.x - d->inicio.x) > 4 || abs(pt.y - d->inicio.y) > 4))
		{
			d->arrastando = true;
			EscondeDica(d);
		}
		int item, lugar, cx, cy;
		Acerta(d, pt, item, lugar, cx, cy);
		if (d->arrastando)
		{
			int destino = -1;
			if (!EhBau(d) && lugar >= 0 && lugar < itens::kEquipamento)
				destino = lugar;
			else if (cx >= 0)
			{
				const int x = cx - d->pegaX, y = cy - d->pegaY;
				if (x >= 0 && y >= 0 && x < itens::kColunas && y < d->g->Linhas())
					destino = d->g->Indice(x, y);
			}
			if (destino != d->destino)
			{
				d->destino = destino;
				d->destinoOk = DestinoValido(d, destino);
				InvalidateRect(h, nullptr, FALSE);
			}
			return 0;
		}
		if (item != d->hover)
		{
			d->hover = item;
			InvalidateRect(h, nullptr, FALSE);
		}
		if (item >= 0 && d->descreve && !d->apertou)
			MostraDica(h, d, d->descreve(d->g->slots[item]), &d->g->slots[item]);
		else
			EscondeDica(d);
		TRACKMOUSEEVENT t = { sizeof(t), TME_LEAVE, h, 0 };
		TrackMouseEvent(&t);
		return 0;
	}
	case WM_MOUSELEAVE:
		if (d)
		{
			d->hover = -1;
			EscondeDica(d);
			InvalidateRect(h, nullptr, FALSE);
		}
		return 0;
	case WM_LBUTTONUP:
	{
		if (!d)
			return 0;
		// Move first (ReleaseCapture sends WM_CAPTURECHANGED, which cancels the drag).
		const bool move = d->arrastando && d->destinoOk && d->destino >= 0 && d->destino != d->origem;
		if (move)
		{
			d->g->slots[d->destino] = d->g->slots[d->origem];
			d->g->slots[d->origem] = itens::Item();
			d->sel = d->destino;
		}
		d->arrastando = false;
		d->apertou = false;
		d->origem = d->destino = -1;
		if (GetCapture() == h)
			ReleaseCapture();
		InvalidateRect(h, nullptr, FALSE);
		if (move)
		{
			Notif(h, ZN_MUDOU);
			Notif(h, ZN_SELECAO);
		}
		return 0;
	}
	case WM_CAPTURECHANGED:
		if (d && (d->arrastando || d->apertou))
		{
			d->arrastando = false;
			d->apertou = false;
			d->origem = d->destino = -1;
			InvalidateRect(h, nullptr, FALSE);
		}
		return 0;
	case WM_KEYDOWN:
		if (!d || !d->g)
			break;
		if (wp == VK_DELETE && d->sel >= 0 && !d->somenteLeitura)
		{
			Notif(h, ZN_APAGAR);
			return 0;
		}
		if (wp == VK_LEFT || wp == VK_RIGHT || wp == VK_UP || wp == VK_DOWN)
		{
			const int passo = (wp == VK_LEFT || wp == VK_UP) ? -1 : 1;
			const int n = (int)d->g->slots.size();
			int p = d->sel < 0 ? (passo > 0 ? -1 : n) : d->sel;
			for (int k = 0; k < n; ++k)
			{
				p += passo;
				if (p < 0 || p >= n)
					break;
				if (!d->g->slots[p].Vazio())
				{
					d->sel = p;
					d->alvo = -1;
					InvalidateRect(h, nullptr, FALSE);
					Notif(h, ZN_SELECAO);
					break;
				}
			}
			return 0;
		}
		break;
	}
	return DefWindowProcW(h, msg, wp, lp);
}

//---------------------------------------------------------------------------------------------
// Dialog

struct DadosDialogo
{
	std::wstring titulo, texto;
	std::vector<CampoDlg>* campos = nullptr;
	std::vector<HWND> controles;
	int escolha = -1, cancelar = 0, padrao = 0;
	bool fim = false;
	RECT textoRc{};
};

constexpr int kIdBotao = 2000;

LRESULT CALLBACK ProcDialogo(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
	DadosDialogo* d = reinterpret_cast<DadosDialogo*>(GetWindowLongPtrW(h, GWLP_USERDATA));
	LRESULT r = 0;
	if (msg != WM_COMMAND && TrataComum(h, msg, wp, lp, r))
		return r;
	switch (msg)
	{
	case WM_NCCREATE:
		SetWindowLongPtrW(h, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(reinterpret_cast<CREATESTRUCTW*>(lp)->lpCreateParams));
		break;
	case WM_ERASEBKGND:
		return 1;
	case WM_PAINT:
	{
		PAINTSTRUCT ps;
		HDC tela = BeginPaint(h, &ps);
		RECT rc;
		GetClientRect(h, &rc);
		{
			Buffer buf(tela, rc);
			Preenche(buf.dc, rc, T().card);
			RECT faixa = { 0, 0, rc.right, 4 };
			Preenche(buf.dc, faixa, T().accent);
			HBRUSH b = CreateSolidBrush(T().btnBorder);
			FrameRect(buf.dc, &rc, b);
			DeleteObject(b);
			if (d)
			{
				RECT tr = { 24, 18, rc.right - 24, 44 };
				Escreve(buf.dc, g_f.titulo, T().text, d->titulo, tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
				Escreve(buf.dc, g_f.texto, T().subtext, d->texto, d->textoRc, DT_LEFT | DT_WORDBREAK | DT_EDITCONTROL);
			}
			PintaMolduras(h, buf.dc);
		}
		EndPaint(h, &ps);
		return 0;
	}
	case DM_GETDEFID:
		return d ? MAKELONG(kIdBotao + d->padrao, DC_HASDEFID) : 0;
	case WM_COMMAND:
	{
		TrataComum(h, msg, wp, lp, r);
		if (!d)
			return 0;
		const int id = LOWORD(wp);
		if (id == IDCANCEL)
		{
			d->escolha = d->cancelar;
			d->fim = true;
		}
		else if (id >= kIdBotao && id < kIdBotao + 16 && HIWORD(wp) == BN_CLICKED)
		{
			d->escolha = id - kIdBotao;
			d->fim = true;
		}
		return 0;
	}
	case WM_CLOSE:
		if (d)
		{
			d->escolha = d->cancelar;
			d->fim = true;
		}
		return 0;
	}
	return DefWindowProcW(h, msg, wp, lp);
}

ATOM Registra(const wchar_t* nome, WNDPROC proc, UINT estilo = 0, HCURSOR cursor = nullptr)
{
	WNDCLASSEXW wc{};
	wc.cbSize = sizeof(wc);
	wc.style = estilo;
	wc.lpfnWndProc = proc;
	wc.hInstance = g_inst;
	wc.hCursor = cursor ? cursor : LoadCursorW(nullptr, IDC_ARROW);
	wc.lpszClassName = nome;
	return RegisterClassExW(&wc);
}

} // namespace

//---------------------------------------------------------------------------------------------
// API

void Inicia(HINSTANCE inst, HWND principal)
{
	g_inst = inst;
	g_principal = principal;
	INITCOMMONCONTROLSEX icc = { sizeof(icc), ICC_LISTVIEW_CLASSES | ICC_STANDARD_CLASSES };
	InitCommonControlsEx(&icc);
	const bool plex = TemFonte(L"IBM Plex Sans");
	const bool plexSB = TemFonte(L"IBM Plex Sans SmBld");
	const bool mono = TemFonte(L"JetBrains Mono");
	g_f.texto = CriaFonte(13, plex ? L"IBM Plex Sans" : L"Segoe UI", FW_NORMAL);
	g_f.textoSB = plexSB ? CriaFonte(13, L"IBM Plex Sans SmBld", FW_NORMAL) : CriaFonte(13, L"Segoe UI", FW_SEMIBOLD);
	g_f.titulo = plexSB ? CriaFonte(15, L"IBM Plex Sans SmBld", FW_NORMAL) : CriaFonte(15, L"Segoe UI", FW_SEMIBOLD);
	g_f.pequeno = CriaFonte(11, plex ? L"IBM Plex Sans" : L"Segoe UI", FW_NORMAL);
	g_f.mono = CriaFonte(12, mono ? L"JetBrains Mono" : L"Consolas", FW_NORMAL);
	g_f.coreano = CriaFonte(13, L"Malgun Gothic", FW_NORMAL);
	g_f.coreanoP = CriaFonte(11, L"Malgun Gothic", FW_NORMAL);
	g_brBg = CreateSolidBrush(T().bg);
	g_brCard = CreateSolidBrush(T().card);
	g_brLogBg = CreateSolidBrush(T().logBg);
	Registra(kPainel, ProcPainel);
	Registra(kSeletor, ProcSeletor, CS_DBLCLKS);
	Registra(kPopup, ProcPopup, CS_DROPSHADOW);
	Registra(kGrade, ProcGrade);
	Registra(kDica, ProcDica, CS_DROPSHADOW);
	Registra(kDialogo, ProcDialogo, CS_DROPSHADOW);
}

void Finaliza()
{
	HFONT* f = reinterpret_cast<HFONT*>(&g_f);
	for (size_t i = 0; i < sizeof(g_f) / sizeof(HFONT); ++i)
		if (f[i])
			DeleteObject(f[i]);
	DeleteObject(g_brBg);
	DeleteObject(g_brCard);
	DeleteObject(g_brLogBg);
}

const Fontes& F() { return g_f; }

void Escuro(HWND h, const wchar_t* tema)
{
	typedef BOOL(WINAPI * PAllow)(HWND, BOOL);
	static PAllow allow = []() {
		HMODULE ux = GetModuleHandleW(L"uxtheme.dll");
		return ux ? reinterpret_cast<PAllow>(GetProcAddress(ux, MAKEINTRESOURCEA(133))) : nullptr;
	}();
	if (allow)
		allow(h, TRUE);
	SetWindowTheme(h, tema, nullptr);
}

HWND Painel(HWND pai, const wchar_t* titulo)
{
	HWND p = CreateWindowExW(WS_EX_CONTROLPARENT, kPainel, L"", WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN, 0, 0, 10, 10, pai, nullptr, g_inst, nullptr);
	if (titulo)
		PainelTitulo(p, titulo);
	return p;
}

void PainelTitulo(HWND painel, const wchar_t* titulo)
{
	DadosPainel* d = reinterpret_cast<DadosPainel*>(GetWindowLongPtrW(painel, GWLP_USERDATA));
	if (d && d->titulo != (titulo ? titulo : L""))
	{
		d->titulo = titulo ? titulo : L"";
		InvalidateRect(painel, nullptr, FALSE);
	}
}

void PainelAviso(HWND painel, const std::wstring& texto)
{
	DadosPainel* d = reinterpret_cast<DadosPainel*>(GetWindowLongPtrW(painel, GWLP_USERDATA));
	if (d && d->aviso != texto)
	{
		d->aviso = texto;
		InvalidateRect(painel, nullptr, FALSE);
	}
}

HWND Rotulo(HWND pai, const wchar_t* texto)
{
	HWND h = CreateWindowExW(0, L"STATIC", texto, WS_CHILD | WS_VISIBLE | SS_LEFT | SS_NOPREFIX | SS_ENDELLIPSIS | SS_CENTERIMAGE,
		0, 0, 10, 10, pai, nullptr, g_inst, nullptr);
	SendMessageW(h, WM_SETFONT, reinterpret_cast<WPARAM>(g_f.texto), FALSE);
	return h;
}

HWND Campo(HWND pai, int id, DWORD estiloExtra, int limite)
{
	HWND h = CreateWindowExW(0, L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL | estiloExtra,
		0, 0, 10, 10, pai, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), g_inst, nullptr);
	SendMessageW(h, WM_SETFONT, reinterpret_cast<WPARAM>(g_f.texto), FALSE);
	SendMessageW(h, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, MAKELPARAM(0, 0));
	if (limite > 0)
		SendMessageW(h, EM_SETLIMITTEXT, limite, 0);
	SetPropW(h, kPropCampo, reinterpret_cast<HANDLE>(1));
	return h;
}

void PoeCampo(HWND campo, int x, int y, int w, int h)
{
	// The text is 18 px; the frame is drawn by the parent, 8 px outward in x and 7 in y.
	const int alt = 18;
	MoveWindow(campo, x + 8, y + (h - alt) / 2, w - 16, alt, TRUE);
}

HWND Botao(HWND pai, int id, const wchar_t* texto, bool primario, bool perigo)
{
	HWND h = CreateWindowExW(0, L"BUTTON", texto, WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
		0, 0, 10, 10, pai, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), g_inst, nullptr);
	SetWindowLongPtrW(h, GWLP_USERDATA, (primario ? B_PRIMARIO : 0) | (perigo ? B_PERIGO : 0));
	SetWindowSubclass(h, SubBotao, 1, 0);
	return h;
}

HWND Marca(HWND pai, int id, const wchar_t* texto)
{
	HWND h = CreateWindowExW(0, L"BUTTON", texto, WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
		0, 0, 10, 10, pai, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), g_inst, nullptr);
	SetWindowLongPtrW(h, GWLP_USERDATA, B_MARCA);
	SetWindowSubclass(h, SubBotao, 1, 0);
	return h;
}

bool Marcado(HWND marca)
{
	return (GetWindowLongPtrW(marca, GWLP_USERDATA) & B_MARCADO) != 0;
}

void Marca(HWND marca, bool marcado)
{
	LONG_PTR st = GetWindowLongPtrW(marca, GWLP_USERDATA);
	st = marcado ? (st | B_MARCADO) : (st & ~B_MARCADO);
	SetWindowLongPtrW(marca, GWLP_USERDATA, st);
	InvalidateRect(marca, nullptr, FALSE);
}

HWND Seletor(HWND pai, int id, HFONT fonte)
{
	HWND h = CreateWindowExW(0, kSeletor, L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP, 0, 0, 10, 10, pai,
		reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), g_inst, nullptr);
	if (DadosSeletor* d = DS(h))
		d->fonte = fonte;
	return h;
}

void SeletorItens(HWND s, const std::vector<Opcao>& itens)
{
	DadosSeletor* d = DS(s);
	if (!d)
		return;
	const int valor = SeletorValor(s);
	d->itens = itens;
	d->sel = -1;
	SeletorValor(s, valor);
	InvalidateRect(s, nullptr, FALSE);
}

void SeletorValor(HWND s, int valor)
{
	DadosSeletor* d = DS(s);
	if (!d)
		return;
	int sel = -1;
	for (int i = 0; i < (int)d->itens.size(); ++i)
		if (d->itens[i].valor == valor)
		{
			sel = i;
			break;
		}
	if (sel != d->sel)
	{
		d->sel = sel;
		InvalidateRect(s, nullptr, FALSE);
	}
}

int SeletorValor(HWND s)
{
	DadosSeletor* d = DS(s);
	if (!d || d->sel < 0 || d->sel >= (int)d->itens.size())
		return -1;
	return d->itens[d->sel].valor;
}

bool PopupAberto() { return g_popup != nullptr; }

void FechaPopupSeAberto() { FechaPopup(false); }

namespace {

// The list keeps the requested width of each column and, at each WM_SIZE, splits the usable width
// in the same proportion (no horizontal scroll bar).
LRESULT CALLBACK SubLista(HWND h, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR ref)
{
	std::vector<int>* pesos = reinterpret_cast<std::vector<int>*>(ref);
	if (msg == WM_NCDESTROY)
	{
		RemoveWindowSubclass(h, SubLista, 1);
		delete pesos;
	}
	else if (msg == WM_ERASEBKGND)
	{
		// The background is the card one, without the column lines that the dark theme draws.
		RECT rc;
		GetClientRect(h, &rc);
		Preenche(reinterpret_cast<HDC>(wp), rc, T().card);
		return 1;
	}
	else if (msg == WM_SIZE && pesos && !pesos->empty())
	{
		const LRESULT r = DefSubclassProc(h, msg, wp, lp);
		RECT rc;
		GetClientRect(h, &rc);
		const bool rolagem = (GetWindowLongW(h, GWL_STYLE) & WS_VSCROLL) != 0;
		const int util = std::max(40, (int)rc.right - (rolagem ? 0 : GetSystemMetrics(SM_CXVSCROLL)) - 2);
		int total = 0;
		for (int p : *pesos)
			total += p;
		int usado = 0;
		for (size_t i = 0; i < pesos->size(); ++i)
		{
			const int w = (i + 1 == pesos->size()) ? util - usado : util * (*pesos)[i] / std::max(1, total);
			ListView_SetColumnWidth(h, (int)i, w);
			usado += w;
		}
		return r;
	}
	return DefSubclassProc(h, msg, wp, lp);
}

} // namespace

HWND Lista(HWND pai, int id)
{
	HWND lv = CreateWindowExW(0, WC_LISTVIEWW, L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
		0, 0, 10, 10, pai, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), g_inst, nullptr);
	ListView_SetExtendedListViewStyle(lv, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
	SendMessageW(lv, WM_SETFONT, reinterpret_cast<WPARAM>(g_f.texto), FALSE);
	ListView_SetBkColor(lv, T().card);
	ListView_SetTextBkColor(lv, T().card);
	ListView_SetTextColor(lv, T().text);
	Escuro(lv);
	if (HWND hd = ListView_GetHeader(lv))
	{
		Escuro(hd, L"DarkMode_ItemsView");
		SendMessageW(hd, WM_SETFONT, reinterpret_cast<WPARAM>(g_f.textoSB), FALSE);
	}
	// No dotted focus rectangle (the selected row already shows where it is).
	SendMessageW(lv, WM_CHANGEUISTATE, MAKEWPARAM(UIS_SET, UISF_HIDEFOCUS), 0);
	SetWindowSubclass(lv, SubLista, 1, reinterpret_cast<DWORD_PTR>(new std::vector<int>()));
	return lv;
}

void ListaColunas(HWND lv, const std::vector<std::pair<std::wstring, int>>& colunas)
{
	DWORD_PTR ref = 0;
	if (GetWindowSubclass(lv, SubLista, 1, &ref) && ref)
	{
		std::vector<int>* pesos = reinterpret_cast<std::vector<int>*>(ref);
		pesos->clear();
		for (const auto& c : colunas)
			pesos->push_back(c.second);
	}
	while (ListView_DeleteColumn(lv, 0))
	{
	}
	for (size_t i = 0; i < colunas.size(); ++i)
	{
		LVCOLUMNW c{};
		c.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;
		c.pszText = const_cast<wchar_t*>(colunas[i].first.c_str());
		c.cx = colunas[i].second;
		c.iSubItem = (int)i;
		ListView_InsertColumn(lv, (int)i, &c);
	}
}

void ListaColunaEstado(HWND lv, int coluna)
{
	SetPropW(lv, kPropEstado, reinterpret_cast<HANDLE>(static_cast<INT_PTR>(coluna + 1)));
}

std::wstring Texto(HWND h)
{
	const int n = GetWindowTextLengthW(h);
	std::wstring s(n + 1, L'\0');
	GetWindowTextW(h, &s[0], n + 1);
	s.resize(n);
	return s;
}

void Texto(HWND h, const std::wstring& s)
{
	if (Texto(h) != s)
		SetWindowTextW(h, s.c_str());
}

long long Numero(HWND h, bool* ok)
{
	std::wstring s = Texto(h);
	// Accepts dots and thousands spaces.
	std::wstring limpo;
	for (wchar_t c : s)
		if (c != L'.' && c != L' ' && c != L',' && c != 0xA0)
			limpo += c;
	wchar_t* fim = nullptr;
	const long long v = limpo.empty() ? 0 : wcstoll(limpo.c_str(), &fim, 10);
	if (ok)
		*ok = !limpo.empty() && fim && *fim == 0;
	return v;
}

HWND Grade(HWND pai, int id)
{
	return CreateWindowExW(0, kGrade, L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP, 0, 0, 10, 10, pai,
		reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), g_inst, nullptr);
}

void GradeDados(HWND g, itens::Grade* grade, const itens::Catalogo* cat, Descreve descreve)
{
	DadosGrade* d = DG(g);
	if (!d)
		return;
	d->g = grade;
	d->cat = cat;
	d->descreve = std::move(descreve);
	d->sel = d->alvo = d->hover = -1;
	InvalidateRect(g, nullptr, FALSE);
}

int GradeSelecao(HWND g)
{
	DadosGrade* d = DG(g);
	return d ? d->sel : -1;
}

void GradeSelecao(HWND g, int slot)
{
	DadosGrade* d = DG(g);
	if (!d)
		return;
	d->sel = slot;
	if (slot >= 0)
		d->alvo = -1;
	InvalidateRect(g, nullptr, FALSE);
}

int GradeAlvo(HWND g)
{
	DadosGrade* d = DG(g);
	return d ? d->alvo : -1;
}

void GradeSomenteLeitura(HWND g, bool sim)
{
	if (DadosGrade* d = DG(g))
		d->somenteLeitura = sim;
}

void GradeModo3D(HWND g, bool sim)
{
	if (DadosGrade* d = DG(g))
	{
		d->modo3d = sim;
		InvalidateRect(g, nullptr, FALSE);
	}
}

void GradeDicaJogo(HWND g, const DicaJogo& dj)
{
	if (DadosGrade* d = DG(g))
		d->dicaJogo = dj;
}

SIZE GradeTamanho(HWND g, int w, int h)
{
	DadosGrade* d = DG(g);
	SIZE s = { 0, 0 };
	if (!d)
		return s;
	const bool bau = d->g ? d->g->bau : false;
	int u;
	// Two more cells, for the margin (Folga).
	if (bau)
		u = std::min((w - 2) / 10, (h - 2) / 17);
	else
		u = std::min((w - 2) / 19, (h - 2) / 10);
	u = std::max(18, std::min(40, u));
	d->u = u;
	s.cx = (bau ? 10 * u : 19 * u) + 2;
	s.cy = (bau ? 17 * u : 10 * u) + 2;
	return s;
}

int Dialogo(HWND dono, const std::wstring& titulo, const std::wstring& texto, std::vector<CampoDlg>& campos,
	const std::vector<std::wstring>& botoes, int padrao, int cancelar, bool perigo)
{
	FechaPopup(false);
	DadosDialogo d;
	d.titulo = titulo;
	d.texto = texto;
	d.campos = &campos;
	d.padrao = padrao;
	d.cancelar = cancelar;
	d.escolha = cancelar;

	const int W = 460;
	// Text height.
	HDC dc = GetDC(dono);
	HGDIOBJ old = SelectObject(dc, g_f.texto);
	RECT m = { 0, 0, W - 48, 0 };
	DrawTextW(dc, texto.c_str(), (int)texto.size(), &m, DT_CALCRECT | DT_WORDBREAK | DT_EDITCONTROL | DT_NOPREFIX);
	SelectObject(dc, old);
	ReleaseDC(dono, dc);
	int y = 54;
	d.textoRc = { 24, y, W - 24, y + m.bottom };
	y += texto.empty() ? 0 : m.bottom + 16;
	std::vector<int> ys;
	for (const CampoDlg& c : campos)
	{
		ys.push_back(y);
		y += (c.tipo == 2) ? 32 : 58;
	}
	const int yb = y + 8;
	const int H = yb + 34 + 22;

	RECT ro;
	GetWindowRect(dono, &ro);
	const int x = ro.left + ((ro.right - ro.left) - W) / 2;
	const int yy = ro.top + ((ro.bottom - ro.top) - H) / 2;
	HWND h = CreateWindowExW(WS_EX_CONTROLPARENT, kDialogo, titulo.c_str(), WS_POPUP | WS_CLIPCHILDREN,
		x, yy, W, H, dono, nullptr, g_inst, &d);
	if (!h)
		return cancelar;
	HWND primeiro = nullptr;
	for (size_t i = 0; i < campos.size(); ++i)
	{
		const CampoDlg& c = campos[i];
		HWND ctl;
		if (c.tipo == 2)
		{
			ctl = Marca(h, 1000 + (int)i, c.rotulo.c_str());
			Marca(ctl, c.marcado);
			MoveWindow(ctl, 24, ys[i] + 4, W - 48, 24, FALSE);
		}
		else
		{
			HWND rot = Rotulo(h, c.rotulo.c_str());
			MoveWindow(rot, 24, ys[i], W - 48, 18, FALSE);
			ctl = Campo(h, 1000 + (int)i, c.tipo == 1 ? ES_PASSWORD : 0, c.limite);
			SetWindowTextW(ctl, c.valor.c_str());
			PoeCampo(ctl, 24, ys[i] + 20, W - 48);
		}
		d.controles.push_back(ctl);
		if (!primeiro)
			primeiro = ctl;
	}
	int bx = W - 24;
	for (int i = (int)botoes.size() - 1; i >= 0; --i)
	{
		HDC tdc = GetDC(h);
		HGDIOBJ o = SelectObject(tdc, g_f.textoSB);
		SIZE ts;
		GetTextExtentPoint32W(tdc, botoes[i].c_str(), (int)botoes[i].size(), &ts);
		SelectObject(tdc, o);
		ReleaseDC(h, tdc);
		const int bw = std::max(96, (int)ts.cx + 40);
		HWND b = Botao(h, kIdBotao + i, botoes[i].c_str(), i == padrao && !perigo, i == padrao && perigo);
		MoveWindow(b, bx - bw, yb, bw, 34, FALSE);
		bx -= bw + 8;
		if (!primeiro && i == padrao)
			primeiro = b;
	}
	EnableWindow(dono, FALSE);
	ShowWindow(h, SW_SHOW);
	SetFocus(primeiro ? primeiro : h);
	if (primeiro)
		SendMessageW(primeiro, EM_SETSEL, 0, -1);
	MSG msg{};
	while (!d.fim && GetMessageW(&msg, nullptr, 0, 0) > 0)
	{
		if (!IsDialogMessageW(h, &msg))
		{
			TranslateMessage(&msg);
			DispatchMessageW(&msg);
		}
	}
	if (!d.fim && msg.message == WM_QUIT)
		PostQuitMessage((int)msg.wParam);
	for (size_t i = 0; i < campos.size(); ++i)
	{
		if (campos[i].tipo == 2)
			campos[i].marcado = Marcado(d.controles[i]);
		else
			campos[i].valor = Texto(d.controles[i]);
	}
	EnableWindow(dono, TRUE);
	SetActiveWindow(dono);
	DestroyWindow(h);
	return d.escolha;
}

//---------------------------------------------------------------------------------------------
// Editable table (ZoneTool): a virtual ListView inside a container that handles the notifications.

namespace {

const wchar_t* kTabela = L"ZoneEditor.Tabela";

struct DadosTabela
{
	HWND lv = nullptr;
	HWND edicao = nullptr;
	FonteTabela fonte;
	int colFoco = 0;
	int colClicada = -1;
	int linhaEd = -1, colEd = -1;
	bool fechando = false;
};

DadosTabela* DT(HWND t) { return reinterpret_cast<DadosTabela*>(GetWindowLongPtrW(t, GWLP_USERDATA)); }

void NotificaTabela(HWND t, WORD code)
{
	SendMessageW(GetParent(t), WM_COMMAND, MAKEWPARAM(GetDlgCtrlID(t), code), reinterpret_cast<LPARAM>(t));
}

void FechaEdicao(HWND t, bool grava)
{
	DadosTabela* d = DT(t);
	if (!d || !d->edicao || d->fechando)
		return;
	d->fechando = true;
	HWND e = d->edicao;
	const std::wstring texto = Texto(e);
	const int linha = d->linhaEd, col = d->colEd;
	d->edicao = nullptr;
	DestroyWindow(e);
	d->fechando = false;
	if (grava && d->fonte.edita && d->fonte.texto && d->fonte.texto(linha, col) != texto)
		d->fonte.edita(linha, col, texto);
	InvalidateRect(d->lv, nullptr, FALSE);
}

void AbreEdicao(HWND t, int linha, int col);

LRESULT CALLBACK SubEdicao(HWND h, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR ref)
{
	HWND t = reinterpret_cast<HWND>(ref);
	switch (msg)
	{
	case WM_GETDLGCODE:
		return DLGC_WANTALLKEYS | DefSubclassProc(h, msg, wp, lp);
	case WM_KEYDOWN:
		if (wp == VK_RETURN || wp == VK_TAB)
		{
			DadosTabela* d = DT(t);
			const int linha = d->linhaEd, col = d->colEd;
			FechaEdicao(t, true);
			SetFocus(d->lv);
			if (wp == VK_TAB)
			{
				const int n = Header_GetItemCount(ListView_GetHeader(d->lv));
				const int passo = (GetKeyState(VK_SHIFT) & 0x8000) ? -1 : 1;
				for (int c = col + passo; c >= 0 && c < n; c += passo)
					if (!d->fonte.editavel || d->fonte.editavel(linha, c))
					{
						AbreEdicao(t, linha, c);
						break;
					}
			}
			return 0;
		}
		if (wp == VK_ESCAPE)
		{
			DadosTabela* d = DT(t);
			FechaEdicao(t, false);
			SetFocus(d->lv);
			return 0;
		}
		break;
	case WM_CHAR:
		if (wp == VK_RETURN || wp == VK_TAB || wp == VK_ESCAPE)
			return 0;
		break;
	case WM_KILLFOCUS:
		PostMessageW(t, WM_APP + 1, 0, 0);
		break;
	case WM_NCDESTROY:
		RemoveWindowSubclass(h, SubEdicao, 1);
		break;
	}
	return DefSubclassProc(h, msg, wp, lp);
}

void AbreEdicao(HWND t, int linha, int col)
{
	DadosTabela* d = DT(t);
	if (!d || linha < 0 || col < 0)
		return;
	if (d->fonte.editavel && !d->fonte.editavel(linha, col))
		return;
	FechaEdicao(t, true);
	ListView_EnsureVisible(d->lv, linha, FALSE);
	RECT r;
	ListView_GetSubItemRect(d->lv, linha, col, LVIR_BOUNDS, &r);
	if (col == 0 && Header_GetItemCount(ListView_GetHeader(d->lv)) > 1)
	{
		RECT r1;
		ListView_GetSubItemRect(d->lv, linha, 1, LVIR_BOUNDS, &r1);
		r.right = r1.left;
	}
	RECT cli;
	GetClientRect(d->lv, &cli);
	int dx = 0;
	if (r.right > cli.right)
		dx = r.right - cli.right;
	if (r.left - dx < 0)
		dx = r.left;
	if (dx)
	{
		ListView_Scroll(d->lv, dx, 0);
		ListView_GetSubItemRect(d->lv, linha, col, LVIR_BOUNDS, &r);
	}
	d->colFoco = col;
	d->linhaEd = linha;
	d->colEd = col;
	const std::wstring v = d->fonte.texto ? d->fonte.texto(linha, col) : L"";
	d->edicao = CreateWindowExW(0, L"EDIT", v.c_str(), WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
		r.left, r.top, std::max(60, (int)(r.right - r.left)), r.bottom - r.top, d->lv, nullptr, g_inst, nullptr);
	SendMessageW(d->edicao, WM_SETFONT, reinterpret_cast<WPARAM>(g_f.texto), FALSE);
	SetWindowSubclass(d->edicao, SubEdicao, 1, reinterpret_cast<DWORD_PTR>(t));
	SendMessageW(d->edicao, EM_SETSEL, 0, -1);
	SetFocus(d->edicao);
}

COLORREF CorEstado(int e, bool sel)
{
	if (sel)
		return T().pillOnText;
	switch (e)
	{
	case 1: return T().warning;		// changed
	case 2: return T().error;		// server x client difference
	case 3: case 4: return T().subtext;
	default: return T().text;
	}
}

LRESULT DesenhoTabela(DadosTabela* d, NMLVCUSTOMDRAW* cd)
{
	HWND lv = d->lv;
	HDC dc = cd->nmcd.hdc;
	switch (cd->nmcd.dwDrawStage)
	{
	case CDDS_PREPAINT:
		return CDRF_NOTIFYITEMDRAW | CDRF_NOTIFYPOSTPAINT;
	case CDDS_ITEMPREPAINT:
	{
		const int i = (int)cd->nmcd.dwItemSpec;
		const bool sel = ListView_GetItemState(lv, i, LVIS_SELECTED) != 0;
		const bool foco = ListView_GetItemState(lv, i, LVIS_FOCUSED) != 0 && GetFocus() == lv;
		HWND hd = ListView_GetHeader(lv);
		const int colunas = hd ? Header_GetItemCount(hd) : 1;
		for (int c = 0; c < colunas; ++c)
		{
			RECT r;
			ListView_GetSubItemRect(lv, i, c, LVIR_BOUNDS, &r);
			if (c == 0 && colunas > 1)
			{
				RECT r1;
				ListView_GetSubItemRect(lv, i, 1, LVIR_BOUNDS, &r1);
				r.right = r1.left;
			}
			const int e = d->fonte.estado ? d->fonte.estado(i, c) : 0;
			COLORREF fundo = T().card;
			if (e == 5)
				fundo = Mistura(T().card, T().bg, 50);
			else if (e == 2)
				fundo = Mistura(T().card, T().error, 12);
			else if (e == 1)
				fundo = Mistura(T().card, T().warning, 12);
			if (sel)
				fundo = T().pillOnBg;
			Preenche(dc, r, fundo);
			RECT g = { r.right - 1, r.top, r.right, r.bottom };
			Preenche(dc, g, Mistura(T().card, T().border, 60));
			if (foco && c == d->colFoco)
			{
				RECT f = r;
				InflateRect(&f, -1, -1);
				Arredondado(dc, f, 3, nullptr, &T().accent, 1.5f);
			}
			const std::wstring s = d->fonte.texto ? d->fonte.texto(i, c) : L"";
			RECT tr = r;
			tr.left += 6;
			tr.right -= 4;
			Escreve(dc, TemHangul(s) ? g_f.coreano : g_f.texto, CorEstado(e, sel), s, tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
		}
		// What is left over to the right of the last column.
		RECT ult, cli;
		ListView_GetSubItemRect(lv, i, colunas - 1, LVIR_BOUNDS, &ult);
		GetClientRect(lv, &cli);
		if (ult.right < cli.right)
		{
			RECT resto = { ult.right, ult.top, cli.right, ult.bottom };
			Preenche(dc, resto, T().card);
		}
		return CDRF_SKIPDEFAULT;
	}
	case CDDS_POSTPAINT:
	{
		RECT cli;
		GetClientRect(lv, &cli);
		const int n = ListView_GetItemCount(lv);
		int topo = cli.top;
		if (HWND hd = ListView_GetHeader(lv))
		{
			RECT rh;
			GetWindowRect(hd, &rh);
			topo = rh.bottom - rh.top;
		}
		if (n > 0)
		{
			RECT ult;
			ListView_GetItemRect(lv, ListView_GetTopIndex(lv) + ListView_GetCountPerPage(lv) < n ? ListView_GetTopIndex(lv) + ListView_GetCountPerPage(lv) : n - 1, &ult, LVIR_BOUNDS);
			topo = std::max(topo, (int)ult.bottom);
		}
		if (topo < cli.bottom)
		{
			RECT resto = { cli.left, topo, cli.right, cli.bottom };
			Preenche(dc, resto, T().card);
		}
		return CDRF_DODEFAULT;
	}
	}
	return CDRF_DODEFAULT;
}

LRESULT CALLBACK SubTabelaLv(HWND h, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR ref)
{
	HWND t = reinterpret_cast<HWND>(ref);
	DadosTabela* d = DT(t);
	switch (msg)
	{
	case WM_NCDESTROY:
		RemoveWindowSubclass(h, SubTabelaLv, 1);
		break;
	case WM_ERASEBKGND:
	{
		RECT rc;
		GetClientRect(h, &rc);
		Preenche(reinterpret_cast<HDC>(wp), rc, T().card);
		return 1;
	}
	case WM_CTLCOLOREDIT:
		SetTextColor(reinterpret_cast<HDC>(wp), T().text);
		SetBkColor(reinterpret_cast<HDC>(wp), T().bg);
		return reinterpret_cast<LRESULT>(g_brBg);
	case WM_GETDLGCODE:
		return DLGC_WANTARROWS | DLGC_WANTCHARS | DefSubclassProc(h, msg, wp, lp);
	case WM_KEYDOWN:
		if (d)
		{
			const int n = Header_GetItemCount(ListView_GetHeader(h));
			const int linha = ListView_GetNextItem(h, -1, LVNI_FOCUSED);
			if (wp == VK_LEFT || wp == VK_RIGHT)
			{
				d->colFoco = std::clamp(d->colFoco + (wp == VK_LEFT ? -1 : 1), 0, std::max(0, n - 1));
				if (linha >= 0)
				{
					RECT r, cli;
					ListView_GetSubItemRect(h, linha, d->colFoco, LVIR_BOUNDS, &r);
					GetClientRect(h, &cli);
					if (r.right > cli.right)
						ListView_Scroll(h, r.right - cli.right, 0);
					else if (r.left < 0)
						ListView_Scroll(h, r.left, 0);
				}
				InvalidateRect(h, nullptr, FALSE);
				return 0;
			}
			if ((wp == VK_F2 || wp == VK_RETURN) && linha >= 0)
			{
				AbreEdicao(t, linha, d->colFoco);
				return 0;
			}
		}
		break;
	case WM_SETFOCUS:
	case WM_KILLFOCUS:
		InvalidateRect(h, nullptr, FALSE);
		break;
	}
	return DefSubclassProc(h, msg, wp, lp);
}

LRESULT CALLBACK ProcTabela(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
	DadosTabela* d = DT(h);
	switch (msg)
	{
	case WM_NCCREATE:
		SetWindowLongPtrW(h, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(new DadosTabela()));
		break;
	case WM_NCDESTROY:
		delete d;
		SetWindowLongPtrW(h, GWLP_USERDATA, 0);
		break;
	case WM_SIZE:
		if (d && d->lv)
			MoveWindow(d->lv, 0, 0, LOWORD(lp), HIWORD(lp), TRUE);
		return 0;
	case WM_ERASEBKGND:
		return 1;
	case WM_SETFOCUS:
		if (d && d->lv)
			SetFocus(d->lv);
		return 0;
	case WM_APP + 1:	// the edit lost focus
		if (d && d->edicao && GetFocus() != d->edicao)
			FechaEdicao(h, true);
		return 0;
	case WM_NOTIFY:
	{
		NMHDR* n = reinterpret_cast<NMHDR*>(lp);
		if (!d || n->hwndFrom != d->lv)
		{
			LRESULT r = 0;
			if (TrataComum(h, msg, wp, lp, r))		// dark header
				return r;
			break;
		}
		switch (n->code)
		{
		case NM_CUSTOMDRAW:
			return DesenhoTabela(d, reinterpret_cast<NMLVCUSTOMDRAW*>(lp));
		case LVN_GETDISPINFOW:
		{
			NMLVDISPINFOW* di = reinterpret_cast<NMLVDISPINFOW*>(lp);
			if ((di->item.mask & LVIF_TEXT) && di->item.pszText && di->item.cchTextMax > 0)
			{
				const std::wstring s = d->fonte.texto ? d->fonte.texto(di->item.iItem, di->item.iSubItem) : L"";
				wcsncpy_s(di->item.pszText, di->item.cchTextMax, s.c_str(), _TRUNCATE);
			}
			return 0;
		}
		case NM_CLICK:
		case NM_DBLCLK:
		{
			NMITEMACTIVATE* a = reinterpret_cast<NMITEMACTIVATE*>(lp);
			LVHITTESTINFO ht{};
			ht.pt = a->ptAction;
			ListView_SubItemHitTest(d->lv, &ht);
			if (ht.iSubItem >= 0)
				d->colFoco = ht.iSubItem;
			InvalidateRect(d->lv, nullptr, FALSE);
			if (n->code == NM_DBLCLK && ht.iItem >= 0)
				AbreEdicao(h, ht.iItem, ht.iSubItem);
			return 0;
		}
		case LVN_COLUMNCLICK:
			d->colClicada = reinterpret_cast<NMLISTVIEW*>(lp)->iSubItem;
			NotificaTabela(h, ZN_ORDENA);
			return 0;
		case LVN_ITEMCHANGED:
		{
			NMLISTVIEW* nl = reinterpret_cast<NMLISTVIEW*>(lp);
			if ((nl->uChanged & LVIF_STATE) && ((nl->uNewState ^ nl->uOldState) & LVIS_SELECTED))
				NotificaTabela(h, ZN_SELECAO);
			return 0;
		}
		case LVN_ODSTATECHANGED:
			NotificaTabela(h, ZN_SELECAO);
			return 0;
		case LVN_BEGINSCROLL:
			FechaEdicao(h, true);
			return 0;
		}
		break;
	}
	}
	return DefWindowProcW(h, msg, wp, lp);
}

} // namespace

HWND Tabela(HWND pai, int id)
{
	static bool registrada = false;
	if (!registrada)
	{
		Registra(kTabela, ProcTabela);
		registrada = true;
	}
	HWND t = CreateWindowExW(0, kTabela, L"", WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN, 0, 0, 10, 10, pai,
		reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), g_inst, nullptr);
	DadosTabela* d = DT(t);
	d->lv = CreateWindowExW(0, WC_LISTVIEWW, L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | LVS_REPORT | LVS_OWNERDATA | LVS_SHOWSELALWAYS,
		0, 0, 10, 10, t, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), g_inst, nullptr);
	ListView_SetExtendedListViewStyle(d->lv, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER | LVS_EX_HEADERDRAGDROP);
	SendMessageW(d->lv, WM_SETFONT, reinterpret_cast<WPARAM>(g_f.texto), FALSE);
	ListView_SetBkColor(d->lv, T().card);
	ListView_SetTextBkColor(d->lv, T().card);
	ListView_SetTextColor(d->lv, T().text);
	Escuro(d->lv);
	if (HWND hd = ListView_GetHeader(d->lv))
	{
		Escuro(hd, L"DarkMode_ItemsView");
		SendMessageW(hd, WM_SETFONT, reinterpret_cast<WPARAM>(g_f.textoSB), FALSE);
	}
	SendMessageW(d->lv, WM_CHANGEUISTATE, MAKEWPARAM(UIS_SET, UISF_HIDEFOCUS), 0);
	SetWindowSubclass(d->lv, SubTabelaLv, 1, reinterpret_cast<DWORD_PTR>(t));
	return t;
}

HWND TabelaLista(HWND t) { DadosTabela* d = DT(t); return d ? d->lv : nullptr; }

void TabelaColunas(HWND t, const std::vector<std::pair<std::wstring, int>>& colunas)
{
	DadosTabela* d = DT(t);
	if (!d)
		return;
	FechaEdicao(t, false);
	while (ListView_DeleteColumn(d->lv, 0))
	{
	}
	for (size_t i = 0; i < colunas.size(); ++i)
	{
		LVCOLUMNW c{};
		c.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;
		c.pszText = const_cast<wchar_t*>(colunas[i].first.c_str());
		c.cx = colunas[i].second;
		c.iSubItem = (int)i;
		ListView_InsertColumn(d->lv, (int)i, &c);
	}
	d->colFoco = 0;
}

void TabelaFonte(HWND t, const FonteTabela& f)
{
	if (DadosTabela* d = DT(t))
		d->fonte = f;
}

void TabelaAtualiza(HWND t)
{
	DadosTabela* d = DT(t);
	if (!d)
		return;
	FechaEdicao(t, false);
	const int n = d->fonte.linhas ? d->fonte.linhas() : 0;
	ListView_SetItemCountEx(d->lv, n, LVSICF_NOSCROLL | LVSICF_NOINVALIDATEALL);
	InvalidateRect(d->lv, nullptr, FALSE);
}

std::vector<int> TabelaSelecionadas(HWND t)
{
	std::vector<int> r;
	DadosTabela* d = DT(t);
	if (!d)
		return r;
	for (int i = ListView_GetNextItem(d->lv, -1, LVNI_SELECTED); i >= 0; i = ListView_GetNextItem(d->lv, i, LVNI_SELECTED))
		r.push_back(i);
	return r;
}

int TabelaLinha(HWND t)
{
	DadosTabela* d = DT(t);
	if (!d)
		return -1;
	const int f = ListView_GetNextItem(d->lv, -1, LVNI_FOCUSED);
	if (f >= 0 && ListView_GetItemState(d->lv, f, LVIS_SELECTED))
		return f;
	return ListView_GetNextItem(d->lv, -1, LVNI_SELECTED);
}

void TabelaSeleciona(HWND t, int linha)
{
	DadosTabela* d = DT(t);
	if (!d)
		return;
	ListView_SetItemState(d->lv, -1, 0, LVIS_SELECTED | LVIS_FOCUSED);
	if (linha >= 0)
	{
		ListView_SetItemState(d->lv, linha, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
		ListView_EnsureVisible(d->lv, linha, FALSE);
	}
}

int TabelaColunaClicada(HWND t) { DadosTabela* d = DT(t); return d ? d->colClicada : -1; }
int TabelaColunaFoco(HWND t) { DadosTabela* d = DT(t); return d ? d->colFoco : 0; }
bool TabelaEditando(HWND t) { DadosTabela* d = DT(t); return d && d->edicao; }

} // namespace ui
