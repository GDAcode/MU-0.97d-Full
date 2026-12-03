// ZoneTool.cpp: editor for the server data files (GameServer 0.96.40 txt) and the client 0.97d ones
// (.bmd and the Npcname), with the server <-> client pairs in a single table. The window is the zoneui one
// (version 3: sidebar as navigation, host area); the controls are the ZoneEditor ones
// (../editor/Controles). Formats and origin: Dados.cpp. Test command line: Teste.h.
//
// Folders: the GS Data (the one with lang\kor\item(Kor).txt) and Client\Data, found by going up to 4
// folders from the exe (in the repack: MuServer\tools\ZoneTool.exe) or chosen from the menu and saved
// in ZoneTool.ini next to the exe. They only give the initial files: each screen opens, saves as and
// closes the file of each side on its own (rows at the top, drag onto the window), and the
// last one opened by hand is kept in ZoneTool.ini ([Arquivos] <screen>.S / .C). Shops and bags: one file
// at a time, chosen in the selector. Backup in backup\<date-time>\ next to the exe; log in ZoneTool.log.

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <commctrl.h>
#include <shellapi.h>
#include <shlobj.h>
#include <shlwapi.h>

#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <memory>
#include <set>
#include <string>
#include <vector>

#include "zoneui.h"
#include "Controles.h"
#include "Dados.h"
#include "Dica.h"
#include "Render.h"
#include "Teste.h"
#include "resource.h"

#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "shlwapi.lib")
#pragma comment(lib, "ole32.lib")

namespace {

enum : UINT
{
	CMD_SALVAR = 100, CMD_SALVAR_TUDO, CMD_RECARREGAR, CMD_PASTA_SERVIDOR, CMD_PASTA_CLIENTE, CMD_PASTA_BACKUP, CMD_SAIR,
	CMD_DESFAZER, CMD_COPIAR, CMD_COLAR, CMD_DUPLICAR, CMD_APAGAR, CMD_S2C, CMD_C2S, CMD_NOME_S2C, CMD_NOME_C2S,
	CMD_TODAS_S2C, CMD_TODAS_C2S, CMD_BUSCAR, CMD_SOBRE,
	CMD_CP_1252, CMD_CP_949, CMD_CP_936, CMD_CP_1258, CMD_CP_1251, CMD_CP_874,
	CMD_CPS_949, CMD_CPS_936, CMD_CPS_1252, CMD_MODO3D,
	CMD_TELA = 300,			// + screen index
};
enum : int
{
	ID_TABELA = 10, ID_BUSCA, ID_FILTRO, ID_SODIF, ID_B_S2C, ID_B_C2S, ID_B_DUP, ID_B_APAGAR, ID_B_DESFAZER, ID_B_SALVAR,
	ID_TEXTO, ID_APLICAR,
	ID_ABRE_S = 40, ID_ABRE_C, ID_SALVACOMO_S, ID_SALVACOMO_C, ID_FECHA_S, ID_FECHA_C, ID_SELARQ, ID_SELITEM, ID_B_ADD,
	ID_B_SOBE, ID_B_DESCE, ID_GRADE, ID_M3D,
	ID_CAMPO0 = 100,
};
const int kCamposMax = 36;
const UINT_PTR TIMER_BUSCA = 1;

HINSTANCE g_inst;
HWND g_janela;
ZuiWindow* g_zui;
RECT g_area{};

std::wstring g_srv, g_cli;				// GS Data and Client\Data folders ("" = not found)
UINT g_cp = 1252;						// code page of the client texts
UINT g_cpS = 949;						// and of the server ones
std::vector<std::unique_ptr<dados::Doc>> g_docs;
int g_atual = 0;
std::vector<int> g_vis;					// the visible keys of the current screen, in order
int g_ordCol = -1;
bool g_ordAsc = true;
std::vector<std::wstring> g_copia;		// copied row (Ctrl+C)
std::wstring g_copiaDoc;

HWND g_pTab, g_tabela, g_busca, g_filtro, g_soDif, g_bS2C, g_bC2S, g_bDup, g_bApagar, g_bDesfazer, g_bSalvar;
HWND g_pDet, g_texto, g_contador, g_aplicar, g_rotKey;
HWND g_rot[kCamposMax], g_campo[kCamposMax];
int g_campoCol[kCamposMax];				// table column of each panel field (-1 hidden)
int g_detChave = -1;

// File open on each side (0 server, 1 client): path, Open, Save as, Close.
HWND g_rotArq[2], g_bAbre[2], g_bSalvaComo[2], g_bFecha[2];
// Shops and bags: the chosen file, what the GS says about it, the item to add, move up / down and the grid.
HWND g_selArq, g_rotInfo, g_selItem, g_bAdd, g_bSobe, g_bDesce, g_grade;
itens::Catalogo g_cat;					// sizes and names for drawing the grid (the open item(Kor).txt)
itens::Grade g_gradeLoja;
std::vector<int> g_posLoja;				// cell of each row (d->linhas), as the GS places it; -1 / -2
std::wstring g_infoLoja;				// summary of the shop / bag (occupied cells, items that do not fit)
// 3D items, as in the game (the drawing and tooltip of the ZoneEditor: Render, Modelo and Dica); saved in
// ZoneTool.ini ([ZoneTool] Modo3D). g_pasta3d: the Client\Data with the models; g_motivo3d: why it did not turn on.
HWND g_m3d;
bool g_modo3d = true;
std::wstring g_pasta3d, g_motivo3d;

const wchar_t* Tr(const wchar_t* en, const wchar_t* pt, const wchar_t* es, const wchar_t* vi) { return ZuiTr(en, pt, es, vi); }
int Lingua() { return ZuiGetLanguage(); }

std::wstring Fmt(const wchar_t* fmt, ...)
{
	wchar_t buf[2048];
	va_list ap;
	va_start(ap, fmt);
	_vsnwprintf_s(buf, _TRUNCATE, fmt, ap);
	va_end(ap);
	return buf;
}

std::wstring PastaDoPrograma()
{
	wchar_t buf[MAX_PATH * 2];
	GetModuleFileNameW(nullptr, buf, ARRAYSIZE(buf));
	PathRemoveFileSpecW(buf);
	return buf;
}
std::wstring Ini() { return PastaDoPrograma() + L"\\ZoneTool.ini"; }

// Goes up to 4 folders from the program's one looking for the relative path (like the ZoneEditor).
std::wstring Procura(const wchar_t* relativo)
{
	std::wstring pasta = PastaDoPrograma();
	for (int nivel = 0; nivel < 5; ++nivel)
	{
		wchar_t buf[MAX_PATH * 2];
		if (PathCombineW(buf, pasta.c_str(), relativo) && PathFileExistsW(buf))
			return buf;
		wchar_t pai[MAX_PATH * 2];
		wcscpy_s(pai, pasta.c_str());
		if (!PathRemoveFileSpecW(pai) || pasta == pai)
			break;
		pasta = pai;
	}
	return L"";
}

std::wstring Agora(bool arquivo)
{
	SYSTEMTIME t;
	GetLocalTime(&t);
	return arquivo ? Fmt(L"%04d%02d%02d-%02d%02d%02d-%03d", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond, t.wMilliseconds)
		: Fmt(L"%04d-%02d-%02d %02d:%02d:%02d", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
}

// Backup folder of one save: backup\<date-time with milliseconds>, with -2, -3... if it already exists (two
// saves in the same millisecond do not share the folder: Grava does not overwrite a backup that exists, so the
// second one would have no copy of its own previous file). The folder is created by Grava when it writes.
std::wstring PastaBackupNova()
{
	const std::wstring base = PastaDoPrograma() + L"\\backup\\" + Agora(true);
	std::wstring p = base;
	for (int n = 2; PathFileExistsW(p.c_str()); ++n)
		p = base + L"-" + std::to_wstring(n);
	CreateDirectoryW((PastaDoPrograma() + L"\\backup").c_str(), nullptr);
	return p;
}

void Log(int tipo, const std::wstring& texto)
{
	if (g_zui)
		ZuiLogAdd(g_zui, tipo, nullptr, texto.c_str());
	FILE* f = nullptr;
	if (_wfopen_s(&f, (PastaDoPrograma() + L"\\ZoneTool.log").c_str(), L"ab") == 0 && f)
	{
		std::string u;
		dados::ParaCp(Agora(false) + L"  " + texto, CP_UTF8, u);
		fwrite(u.data(), 1, u.size(), f);
		fwrite("\r\n", 1, 2, f);
		fclose(f);
	}
}

dados::Doc* D() { return (g_atual >= 0 && g_atual < (int)g_docs.size()) ? g_docs[(size_t)g_atual].get() : nullptr; }

const wchar_t* NomeDoc(const dados::Doc* d) { return Tr(d->en.c_str(), d->pt.c_str(), d->es.c_str(), d->vi.c_str()); }
std::wstring NomeCol(const dados::ColDef& c) { return Tr(c.en.c_str(), c.pt.c_str(), c.es.c_str(), c.vi.c_str()); }

// ---- Table columns: the key ones, the derived one (extra) and the Doc ones ----
int ColsChave(const dados::Doc* d) { return (int)d->chavePt.size(); }
bool EhLoja(const dados::Doc* d) { return d && d->id == L"lojas"; }
int ColsExtra(const dados::Doc* d) { return (d->extra ? 1 : 0) + (EhLoja(d) ? 1 : 0); }
int ColDoc(const dados::Doc* d, int c) { const int x = c - ColsChave(d) - ColsExtra(d); return x >= 0 ? x : -1; }
// Shops: the grid position column (after the item name).
bool ColPosicao(const dados::Doc* d, int c) { return EhLoja(d) && c == ColsChave(d) + 1; }

// Grid cell of a shop key (-1 did not fit, -2 item does not exist, -3 no grid).
int PosicaoLoja(const dados::Doc* d, int k)
{
	for (size_t i = 0; i < d->linhas.size() && i < g_posLoja.size(); ++i)
		if (d->linhas[i] == k)
			return g_posLoja[i];
	return -3;
}

std::wstring TextoPosicao(int p)
{
	if (p >= 0)
		return Fmt(L"%d, %d", p % 8, p / 8);
	if (p == -1)
		return Tr(L"does not fit", L"não cabe", L"no cabe", L"không vừa");
	if (p == -2)
		return Tr(L"no such item", L"item inexistente", L"objeto inexistente", L"không có vật phẩm");
	return L"";
}

std::wstring TextoCelula(int linha, int c)
{
	dados::Doc* d = D();
	if (!d || linha < 0 || linha >= (int)g_vis.size())
		return L"";
	const int k = g_vis[(size_t)linha];
	if (c < ColsChave(d))
		return d->chaveTexto(k, c);
	if (ColPosicao(d, c))
		return TextoPosicao(PosicaoLoja(d, k));
	if (c < ColsChave(d) + ColsExtra(d))
		return d->extra(k);
	return d->Valor(k, ColDoc(d, c));
}

int EstadoCelula(int linha, int c)
{
	dados::Doc* d = D();
	if (!d || linha < 0 || linha >= (int)g_vis.size())
		return 0;
	const int k = g_vis[(size_t)linha];
	if (ColPosicao(d, c))
	{
		const int p = PosicaoLoja(d, k);
		return (p == -1 || p == -2) ? 2 : 0;
	}
	if (ColDoc(d, c) < 0)
	{
		if (d->MudouLinha(k))
			return 1;
		if (d->s && d->c && d->s->carregado && d->c->carregado)
		{
			if (!d->TemC(k))
				return 3;
			if (!d->TemS(k))
				return 4;
			if (d->Diferente(k))
				return 2;
		}
		return 0;
	}
	switch (d->Estado(k, ColDoc(d, c)))
	{
	case dados::E_MUDOU: return 1;
	case dados::E_DIF: return 2;
	case dados::E_SO_S: return 3;
	case dados::E_SO_C: return 4;
	case dados::E_NA: return 5;
	default: return 0;
	}
}

void AtualizaBarra();
void MostraDetalhe();
void Layout();

void Aviso(const std::wstring& s)
{
	ui::PainelAviso(g_pTab, s);
}

void Erro(const std::wstring& s)
{
	Log(ZUI_LOG_WARNING, s);
	Aviso(s);
	MessageBeep(MB_ICONWARNING);
}

// ---- Shops and bags ----
dados::Doc* DocPorId(const wchar_t* id)
{
	for (auto& d : g_docs)
		if (d->id == id)
			return d.get();
	return nullptr;
}

int ColunaPorNome(const dados::Doc* d, const wchar_t* en)
{
	for (int c = 0; c < d->Colunas(); ++c)
		if (d->cols[(size_t)c].en == en)
			return c;
	return -1;
}

std::wstring NomeMonstro(int m)
{
	dados::Doc* d = DocPorId(L"monstros");
	if (!d || !d->TemS(m))
		return L"";
	for (int c = 0; c < d->Colunas(); ++c)
		if (d->cols[(size_t)c].nome && d->cols[(size_t)c].lado == 1)
			return d->ValorLado(m, c, false);
	return L"";
}

// The item(Kor).txt open on the items screen (the server side), or null.
dados::Fonte* ItemTxt()
{
	dados::Doc* it = DocPorId(L"itens");
	return (it && it->s && it->s->carregado) ? it->s.get() : nullptr;
}

void CarregaCatalogo()
{
	dados::Fonte* f = ItemTxt();
	if (f && !f->caminhos.empty())
		g_cat.Carrega(f->caminhos[0]);
	else
		g_cat = itens::Catalogo();
	// Two hands (TwoHand): weapon of width 2 or more, for the RenderItem3D angle (as in the ZoneEditor).
	std::set<int> duas;
	for (int t = 0; t < itens::Tipo(6, 0); ++t)
		if (g_cat[t].existe && g_cat[t].largura >= 2)
			duas.insert(t);
	render::DefineDuasMaos(duas);
}

// Position of each shop item (as the GS does: sizes from item(Kor).txt on the items screen, with whatever is
// edited), the drawn grid and the summary.
void AtualizaLoja()
{
	dados::Doc* d = D();
	g_posLoja.clear();
	g_gradeLoja.Limpa(true);
	g_infoLoja.clear();
	if (!d || !d->varios)
		return;
	const std::wstring arq = (d->s && d->s->carregado) ? d->s->nome : L"";
	const std::wstring info = arq.empty() ? L"" : dados::InfoArquivo(d->id, arq, NomeMonstro);
	if (!EhLoja(d))
	{
		if (!arq.empty())
			g_infoLoja = Fmt(Tr(L"%d of 100 items (the GS reads up to 100)", L"%d de 100 itens (o GS lê até 100)",
				L"%d de 100 objetos (el GS lee hasta 100)", L"%d / 100 vật phẩm (GS đọc tối đa 100)"), (int)d->linhas.size()) + L"   \x00B7   " + info;
		return;
	}
	dados::Doc* it = DocPorId(L"itens");
	const int cw = it ? ColunaPorNome(it, L"Width") : -1, ch = it ? ColunaPorNome(it, L"Height") : -1;
	const bool temItens = ItemTxt() && cw >= 0 && ch >= 0;
	if (temItens)
		g_posLoja = dados::PosicoesLoja(*d, [&](int t, int& w, int& h) {
			if (!it->TemS(t))
				return false;
			w = _wtoi(it->ValorLado(t, cw, false).c_str());
			h = _wtoi(it->ValorLado(t, ch, false).c_str());
			return true;
		});
	int ocupadas = 0, fora = 0, inexistentes = 0;
	for (size_t i = 0; i < g_posLoja.size(); ++i)
	{
		const int p = g_posLoja[i];
		const int k = d->linhas[i];
		if (p == -1)
			++fora;
		else if (p == -2)
			++inexistentes;
		if (p < 0)
			continue;
		const int g = _wtoi(d->ValorLado(k, 0, false).c_str()), x = _wtoi(d->ValorLado(k, 1, false).c_str());
		const int t = g * 32 + x;
		ocupadas += _wtoi(it->ValorLado(t, cw, false).c_str()) * _wtoi(it->ValorLado(t, ch, false).c_str());
		if (p < (int)g_gradeLoja.slots.size())
		{
			itens::Item& e = g_gradeLoja.slots[(size_t)p];
			e.tipo = t;
			e.nivel = _wtoi(d->ValorLado(k, 2, false).c_str());
			e.dur = _wtoi(d->ValorLado(k, 3, false).c_str());
			e.skill = _wtoi(d->ValorLado(k, 4, false).c_str()) != 0;
			e.sorte = _wtoi(d->ValorLado(k, 5, false).c_str()) != 0;
			e.opcao = _wtoi(d->ValorLado(k, 6, false).c_str());
		}
	}
	std::wstring r = info;
	if (!arq.empty())
	{
		if (!temItens)
			r += std::wstring(L"   \x00B7   ") + Tr(L"open the item(Kor).txt (Items) to see where the GS puts each item",
				L"abra o item(Kor).txt (Itens) para ver onde o GS põe cada item", L"abre el item(Kor).txt (Objetos) para ver dónde pone el GS cada objeto",
				L"mở item(Kor).txt (Vật phẩm) để xem GS đặt từng món ở đâu");
		else
		{
			r += L"   \x00B7   " + Fmt(Tr(L"%d of 120 cells taken", L"%d de 120 células ocupadas", L"%d de 120 celdas ocupadas", L"%d / 120 ô đã dùng"), ocupadas);
			if (fora)
				r += L"   \x00B7   " + Fmt(Tr(L"%d items do not fit (the GS warns and leaves them out)", L"%d itens não cabem (o GS avisa e deixa de fora)",
					L"%d objetos no caben (el GS avisa y los deja fuera)", L"%d món không vừa (GS cảnh báo và bỏ qua)"), fora);
			if (inexistentes)
				r += L"   \x00B7   " + Fmt(Tr(L"%d items not in the item(Kor).txt", L"%d itens fora do item(Kor).txt", L"%d objetos fuera del item(Kor).txt", L"%d món không có trong item(Kor).txt"), inexistentes);
		}
	}
	g_infoLoja = r;
}

// ---- Filter, search and order ----
bool Contem(const std::wstring& a, const std::wstring& q)
{
	if (q.empty())
		return true;
	auto it = std::search(a.begin(), a.end(), q.begin(), q.end(), [](wchar_t x, wchar_t y) { return towlower(x) == towlower(y); });
	return it != a.end();
}

void Filtra(bool manterSel = true)
{
	dados::Doc* d = D();
	int selChave = -1;
	if (manterSel)
	{
		const int l = ui::TabelaLinha(g_tabela);
		if (l >= 0 && l < (int)g_vis.size())
			selChave = g_vis[(size_t)l];
	}
	g_vis.clear();
	AtualizaLoja();
	if (d)
	{
		const std::wstring q = ui::Texto(g_busca);
		const int grupo = d->grupo ? ui::SeletorValor(g_filtro) : -1;
		const bool soDif = ui::Marcado(g_soDif);
		const int nc = ColsChave(d) + ColsExtra(d) + d->Colunas();
		for (int k : d->linhas)
		{
			if (grupo >= 0 && d->grupo(k) != grupo)
				continue;
			if (soDif && !d->Diferente(k) && !d->MudouLinha(k))
				continue;
			if (!q.empty())
			{
				bool achou = false;
				g_vis.push_back(k);
				for (int c = 0; c < nc && !achou; ++c)
					achou = Contem(TextoCelula((int)g_vis.size() - 1, c), q);
				g_vis.pop_back();
				if (!achou)
					continue;
			}
			g_vis.push_back(k);
		}
		if (g_ordCol >= 0)
		{
			std::vector<std::pair<std::wstring, int>> ch;
			std::vector<int> base = g_vis;
			for (size_t i = 0; i < base.size(); ++i)
				ch.push_back({ TextoCelula((int)i, g_ordCol), base[i] });
			auto num = [](const std::wstring& s, double& v) {
				if (s.empty())
					return false;
				wchar_t* e = nullptr;
				v = wcstod(s.c_str(), &e);
				return e && *e == 0;
			};
			std::stable_sort(ch.begin(), ch.end(), [&](const auto& a, const auto& b) {
				double x, y;
				const bool na = num(a.first, x), nb = num(b.first, y);
				bool menor;
				if (na && nb)
					menor = x < y;
				else if (na != nb)
					menor = na;
				else
					menor = _wcsicmp(a.first.c_str(), b.first.c_str()) < 0;
				bool maior;
				if (na && nb)
					maior = y < x;
				else if (na != nb)
					maior = nb;
				else
					maior = _wcsicmp(b.first.c_str(), a.first.c_str()) < 0;
				return g_ordAsc ? menor : maior;
			});
			g_vis.clear();
			for (auto& p : ch)
				g_vis.push_back(p.second);
		}
	}
	ui::TabelaAtualiza(g_tabela);
	int sel = -1;
	for (size_t i = 0; i < g_vis.size(); ++i)
		if (g_vis[i] == selChave)
			sel = (int)i;
	ui::TabelaSeleciona(g_tabela, sel);
	MostraDetalhe();
}

void Redesenha()
{
	AtualizaLoja();
	InvalidateRect(ui::TabelaLista(g_tabela), nullptr, FALSE);
	MostraDetalhe();
	AtualizaBarra();
}

// ---- Pair summary ----
void Resumo(dados::Doc* d)
{
	if (!d)
		return;
	const bool temS = d->s && d->s->carregado, temC = d->c && d->c->carregado;
	std::wstring lados;
	if (d->s)
		lados += d->s->nome + (temS ? L"" : Tr(L" (not found)", L" (não achado)", L" (no encontrado)", L" (không thấy)"));
	if (d->c)
		lados += (lados.empty() ? L"" : L"  \x2194  ") + d->c->nome + (temC ? L"" : Tr(L" (not found)", L" (não achado)", L" (no encontrado)", L" (không thấy)"));
	if (temS && temC)
	{
		int soS = 0, soC = 0, dif = 0;
		for (int k : d->linhas)
		{
			if (!d->TemC(k))
				++soS;
			else if (!d->TemS(k))
				++soC;
			else if (d->Diferente(k))
				++dif;
		}
		const std::wstring s = Fmt(Tr(L"%s: %d entries; %d only on the server, %d only on the client, %d with different fields.",
			L"%s: %d entradas; %d só no servidor, %d só no cliente, %d com campos diferentes.",
			L"%s: %d entradas; %d solo en el servidor, %d solo en el cliente, %d con campos distintos.",
			L"%s: %d mục; %d chỉ ở server, %d chỉ ở client, %d khác trường."), lados.c_str(), (int)d->linhas.size(), soS, soC, dif);
		Log(dif || soS || soC ? ZUI_LOG_WARNING : ZUI_LOG_NORMAL, s);
		Aviso(s);
	}
	else
	{
		const std::wstring s = Fmt(Tr(L"%s: %d entries.", L"%s: %d entradas.", L"%s: %d entradas.", L"%s: %d mục."), lados.c_str(), (int)d->linhas.size());
		Log(ZUI_LOG_NORMAL, s);
		Aviso(s);
	}
}

// ---- Screen ----
void MontaColunas()
{
	dados::Doc* d = D();
	std::vector<std::pair<std::wstring, int>> cols;
	if (d)
	{
		for (size_t i = 0; i < d->chavePt.size(); ++i)
		{
			// The es / vi titles fall back to the pt one if a screen does not have them.
			auto t = [](const std::vector<std::wstring>& v, size_t i, const std::wstring& alt) { return i < v.size() ? v[i] : alt; };
			cols.push_back({ Tr(d->chaveEn[i].c_str(), d->chavePt[i].c_str(), t(d->chaveEs, i, d->chavePt[i]).c_str(), t(d->chaveVi, i, d->chavePt[i]).c_str()),
				d->id == L"commonloc" ? (i == 0 ? 140 : 130) : d->varios ? 44 : 70 });
		}
		if (d->extra)
			cols.push_back({ Tr(d->extraEn.c_str(), d->extraPt.c_str(), (d->extraEs.empty() ? d->extraPt : d->extraEs).c_str(), (d->extraVi.empty() ? d->extraPt : d->extraVi).c_str()),
				d->id == L"commonloc" ? 420 : d->varios ? 220 : 170 });
		if (EhLoja(d))
			cols.push_back({ Tr(L"Cell (x, y)", L"Célula (x, y)", L"Celda (x, y)", L"Ô (x, y)"), 104 });
		for (auto& c : d->cols)
			cols.push_back({ NomeCol(c), c.largura });
	}
	ui::TabelaColunas(g_tabela, cols);
}

const wchar_t* kGrupos[16][2] = {
	{ L"Swords", L"Espadas" }, { L"Axes", L"Machados" }, { L"Maces", L"Maças" }, { L"Spears", L"Lanças" },
	{ L"Bows", L"Arcos" }, { L"Staffs", L"Cajados" }, { L"Shields", L"Escudos" }, { L"Helms", L"Elmos" },
	{ L"Armors", L"Armaduras" }, { L"Pants", L"Calças" }, { L"Gloves", L"Luvas" }, { L"Boots", L"Botas" },
	{ L"Wings / orbs", L"Asas / orbes" }, { L"Rings / pets", L"Anéis / pets" }, { L"Potions / jewels", L"Poções / joias" }, { L"Scrolls", L"Pergaminhos" },
};

void MontaFiltro()
{
	dados::Doc* d = D();
	std::vector<ui::Opcao> op;
	op.push_back({ Tr(L"All", L"Todos", L"Todos", L"Tất cả"), -1 });
	if (d && d->grupo)
	{
		std::vector<int> vistos;
		for (int k : d->linhas)
		{
			const int g = d->grupo(k);
			if (std::find(vistos.begin(), vistos.end(), g) != vistos.end())
				continue;
			vistos.push_back(g);
		}
		std::sort(vistos.begin(), vistos.end());
		for (int g : vistos)
		{
			std::wstring t;
			if (d->id == L"itens" && g >= 0 && g < 16)
				t = Fmt(L"%d  %s", g, Lingua() == ZUI_LANG_EN ? kGrupos[g][0] : kGrupos[g][1]);
			else
				for (int k : d->linhas)
					if (d->grupo(k) == g)
					{
						t = d->chaveTexto(k, 0);
						break;
					}
			op.push_back({ t, g });
		}
	}
	ui::SeletorItens(g_filtro, op);
	ui::SeletorValor(g_filtro, -1);
	ShowWindow(g_filtro, d && d->grupo ? SW_SHOW : SW_HIDE);
}

void AtualizaBotoes()
{
	dados::Doc* d = D();
	const bool par = d && d->s && d->c && d->s->carregado && d->c->carregado;
	ShowWindow(g_bS2C, par ? SW_SHOW : SW_HIDE);
	ShowWindow(g_bC2S, par ? SW_SHOW : SW_HIDE);
	ShowWindow(g_soDif, par ? SW_SHOW : SW_HIDE);
	ShowWindow(g_bDup, d && d->chaveLivre ? SW_SHOW : SW_HIDE);
	ShowWindow(g_bApagar, d && !d->texto && d->id != L"commonloc" && d->id != L"quests" ? SW_SHOW : SW_HIDE);
	if (!par)
		ui::Marca(g_soDif, false);
	const bool varios = d && d->varios;
	const bool aberto = varios && d->s && d->s->carregado;
	ShowWindow(g_selItem, aberto ? SW_SHOW : SW_HIDE);
	ShowWindow(g_bAdd, aberto ? SW_SHOW : SW_HIDE);
	ShowWindow(g_bSobe, aberto && EhLoja(d) ? SW_SHOW : SW_HIDE);
	ShowWindow(g_bDesce, aberto && EhLoja(d) ? SW_SHOW : SW_HIDE);
	ShowWindow(g_grade, EhLoja(d) ? SW_SHOW : SW_HIDE);
	ShowWindow(g_m3d, EhLoja(d) ? SW_SHOW : SW_HIDE);
	ShowWindow(g_selArq, varios ? SW_SHOW : SW_HIDE);
	ShowWindow(g_rotInfo, varios ? SW_SHOW : SW_HIDE);
}

// ---- Files of each side ----
std::wstring RotuloLado(bool cliente)
{
	return cliente ? Tr(L"Client", L"Cliente", L"Cliente", L"Client") : Tr(L"Server", L"Servidor", L"Servidor", L"Server");
}

// The file rows at the top: the path of each side (or why it did not open) and the buttons.
void AtualizaArquivos()
{
	dados::Doc* d = D();
	for (int lado = 0; lado < 2; ++lado)
	{
		const bool tem = d && (lado ? (bool)d->fabC : (bool)d->fabS);
		const dados::Fonte* f = d ? (lado ? d->c.get() : d->s.get()) : nullptr;
		const bool ok = f && f->carregado;
		std::wstring t;
		if (tem && !(d->varios && lado == 0))
		{
			t = RotuloLado(lado == 1) + L" (" + (lado ? d->arqC : d->arqS) + L"):  ";
			if (ok)
				t += f->caminhos[0] + (f->Mudou() ? Tr(L"   (edited)", L"   (editado)", L"   (editado)", L"   (đã sửa)") : L"");
			else if (f && !f->caminhos.empty())
				t += f->caminhos[0] + L"   \x2014   " + f->erro;
			else
				t += Tr(L"no file open", L"nenhum arquivo aberto", L"ningún archivo abierto", L"chưa mở tệp");
		}
		SetWindowTextW(g_rotArq[lado], t.c_str());
		const bool linha = tem && !(d->varios && lado == 0);
		ShowWindow(g_rotArq[lado], linha ? SW_SHOW : SW_HIDE);
		const bool botoes = tem;
		ShowWindow(g_bAbre[lado], botoes ? SW_SHOW : SW_HIDE);
		ShowWindow(g_bSalvaComo[lado], botoes && ok ? SW_SHOW : SW_HIDE);
		ShowWindow(g_bFecha[lado], botoes && ok ? SW_SHOW : SW_HIDE);
	}
	if (d && d->varios)
	{
		std::vector<ui::Opcao> op;
		for (int i = 0; i < d->Arquivos(); ++i)
		{
			const dados::Fonte* f = d->ArquivoFonte(i);
			if (!f)
				continue;
			std::wstring t = f->nome;
			if (f->Mudou())
				t += L"   \x25CF " + std::wstring(Tr(L"edited", L"editado", L"editado", L"đã sửa"));
			op.push_back({ t, i });
		}
		ui::SeletorItens(g_selArq, op);
		ui::SeletorValor(g_selArq, d->ArquivoAtual());
	}
}

// The selector of the item to add to the shop / bag: the items of the open item(Kor).txt (or Item.bmd).
void MontaSeletorItem()
{
	std::vector<ui::Opcao> op;
	dados::Doc* it = DocPorId(L"itens");
	if (it)
		for (int t : it->linhas)
		{
			std::wstring nome;
			for (int c = 0; c < it->Colunas() && nome.empty(); ++c)
				if (it->cols[(size_t)c].nome)
					nome = it->ValorLado(t, c, it->cols[(size_t)c].lado == 2);
			op.push_back({ Fmt(L"%d/%d  %s", t / 32, t % 32, nome.c_str()), t });
		}
	ui::SeletorItens(g_selItem, op);
	ui::SeletorValor(g_selItem, op.empty() ? -1 : op[0].valor);
}

void EntraTela(int i)
{
	g_atual = i;
	g_ordCol = -1;
	ui::Texto(g_busca, L"");
	if (D() && D()->varios)
		MontaSeletorItem();
	if (EhLoja(D()))
		CarregaCatalogo();
	MontaColunas();
	MontaFiltro();
	AtualizaBotoes();
	AtualizaArquivos();
	dados::Doc* d = D();
	ui::PainelTitulo(g_pTab, d ? NomeDoc(d) : L"");
	if (d)
		ZuiSetTitle(g_zui, NomeDoc(d));
	Resumo(d);
	Filtra(false);
	if (!g_vis.empty())
		ui::TabelaSeleciona(g_tabela, 0);
	Layout();
	if (IsWindowVisible(g_janela))
		SetFocus(ui::TabelaLista(g_tabela));
	AtualizaBarra();
}

// ---- Sidebar, title, buttons ----
void AtualizaBarra()
{
	if (!g_zui)
		return;
	static std::vector<std::wstring> st;
	st.assign(g_docs.size() + 1, L"");
	std::vector<ZuiServerItem> s(g_docs.size() + 1);
	for (size_t i = 0; i < g_docs.size(); ++i)
	{
		dados::Doc* d = g_docs[i].get();
		const bool temS = d->s && d->s->carregado, temC = d->c && d->c->carregado;
		const bool mudou = d->Mudou();
		st[i] = mudou ? Tr(L"edited", L"editado", L"editado", L"đã sửa") : (temS && temC ? L"S+C" : temS ? L"S" : temC ? L"C" : L"-");
		s[i].name = NomeDoc(d);
		s[i].status = st[i].c_str();
		s[i].state = mudou ? ZUI_STATE_OFF : ((temS || temC) ? ZUI_STATE_ON : ZUI_STATE_NONE);
		s[i].current = (int)i == g_atual;
		s[i].cmd = CMD_TELA + (UINT)i;
	}
	const size_t p = g_docs.size();
	st[p] = Fmt(L"S %u / C %u", g_cpS, g_cp);
	s[p].name = Tr(L"Encoding", L"Codificação", L"Codificación", L"Mã hóa");
	s[p].status = st[p].c_str();
	s[p].state = ZUI_STATE_NONE;
	ZuiSetServers(g_zui, s.data(), (int)s.size());

	static std::wstring rod1, rod2;
	rod1 = g_srv.empty() ? Tr(L"server: not found", L"servidor: não achado", L"servidor: no encontrado", L"server: không thấy") : g_srv;
	rod2 = g_cli.empty() ? Tr(L"client: not found", L"cliente: não achado", L"cliente: no encontrado", L"client: không thấy") : g_cli;
	ZuiSetFooter(g_zui, Tr(L"Folders", L"Pastas", L"Carpetas", L"Thư mục"), rod1.c_str(), rod2.c_str());

	ZuiAction a[2]{};
	a[0].label = Tr(L"Save", L"Salvar", L"Guardar", L"Lưu");
	a[0].cmd = CMD_SALVAR;
	a[0].primary = D() && D()->Mudou();
	a[1].label = Tr(L"Reload", L"Recarregar", L"Recargar", L"Tải lại");
	a[1].cmd = CMD_RECARREGAR;
	ZuiSetActions(g_zui, a, 2);
	ZuiSetNavCaption(g_zui, Tr(L"DATA FILES", L"ARQUIVOS DE DADOS", L"ARCHIVOS DE DATOS", L"TỆP DỮ LIỆU"));
	ZuiSetSubtitle(g_zui, Tr(L"ZoneTool · server and client data for the GameServer 0.96.40 and main 0.97d",
		L"ZoneTool · dados do servidor e do cliente do GameServer 0.96.40 e do main 0.97d",
		L"ZoneTool · datos del servidor y del cliente del GameServer 0.96.40 y del main 0.97d",
		L"ZoneTool · dữ liệu server và client cho GameServer 0.96.40 và main 0.97d"));
	ZuiSetLogTitle(g_zui, Tr(L"Log", L"Log", L"Registro", L"Nhật ký"));
	ZuiInvalidate(g_zui);
	AtualizaArquivos();
}

// ---- Detail panel ----
void ContaBytes()
{
	dados::Doc* d = D();
	if (!d || !d->texto || g_detChave < 0)
		return;
	const dados::Loc l = d->LocC(g_detChave, d->campoTexto).existe() ? d->LocC(g_detChave, d->campoTexto) : d->LocS(g_detChave, d->campoTexto);
	const UINT cp = d->LocC(g_detChave, d->campoTexto).existe() ? d->c->cp : d->s->cp;
	std::string b;
	const bool ok = dados::ParaCp(ui::Texto(g_texto), cp, b);
	ui::Texto(g_contador, ok ? Fmt(L"%d / %d bytes", (int)b.size(), l.bytes)
		: std::wstring(Tr(L"character not in the file encoding", L"caractere fora da codificação do arquivo", L"carácter fuera de la codificación", L"ký tự ngoài bảng mã")));
}

void MostraDetalhe()
{
	dados::Doc* d = D();
	const int l = ui::TabelaLinha(g_tabela);
	g_detChave = (d && l >= 0 && l < (int)g_vis.size()) ? g_vis[(size_t)l] : -1;
	if (d && d->varios)
	{
		SetWindowTextW(g_rotInfo, g_infoLoja.c_str());
		if (EhLoja(d))
		{
			ui::GradeDados(g_grade, &g_gradeLoja, &g_cat, [](const itens::Item& it) {
				return g_cat.Nome(it.tipo) + (it.nivel ? Fmt(L" +%d", it.nivel) : std::wstring());
			});
			const int p = g_detChave >= 0 ? PosicaoLoja(d, g_detChave) : -1;
			ui::GradeSelecao(g_grade, p >= 0 ? p : -1);
		}
	}
	std::wstring titulo = Tr(L"Entry", L"Entrada", L"Entrada", L"Mục");
	if (d && g_detChave >= 0)
	{
		titulo += L"  ";
		for (int i = 0; i < ColsChave(d); ++i)
			titulo += (i ? L" / " : L"") + d->chaveTexto(g_detChave, i);
	}
	ui::PainelTitulo(g_pDet, titulo.c_str());
	const bool texto = d && d->texto;
	ShowWindow(g_texto, texto ? SW_SHOW : SW_HIDE);
	ShowWindow(g_contador, texto ? SW_SHOW : SW_HIDE);
	ShowWindow(g_aplicar, texto ? SW_SHOW : SW_HIDE);
	if (texto)
	{
		ui::Texto(g_texto, g_detChave >= 0 ? d->Valor(g_detChave, d->campoTexto) : L"");
		EnableWindow(g_texto, g_detChave >= 0);
		ContaBytes();
	}
	int n = 0;
	if (d && g_detChave >= 0)
		for (int c = 0; c < d->Colunas() && n < kCamposMax; ++c)
		{
			if (texto && c == d->campoTexto)
				continue;
			if (!d->Editavel(g_detChave, c))
				continue;
			const dados::EstadoCel e = d->Estado(g_detChave, c);
			std::wstring r = NomeCol(d->cols[(size_t)c]);
			if (e == dados::E_DIF)
				r += Tr(L"  (server \x2260 client)", L"  (servidor \x2260 cliente)", L"  (servidor \x2260 cliente)", L"  (server \x2260 client)");
			else if (e == dados::E_MUDOU)
				r += Tr(L"  (edited)", L"  (editado)", L"  (editado)", L"  (đã sửa)");
			SetWindowTextW(g_rot[n], r.c_str());
			ui::Texto(g_campo[n], d->Valor(g_detChave, c));
			g_campoCol[n] = c;
			++n;
		}
	for (int i = 0; i < kCamposMax; ++i)
	{
		if (i >= n)
			g_campoCol[i] = -1;
		ShowWindow(g_rot[i], i < n ? SW_SHOW : SW_HIDE);
		ShowWindow(g_campo[i], i < n ? SW_SHOW : SW_HIDE);
	}
	Layout();
	InvalidateRect(g_pDet, nullptr, TRUE);
}

void Edita(int k, int col, const std::wstring& v)
{
	dados::Doc* d = D();
	if (!d || k < 0)
		return;
	if (d->Valor(k, col) == v)
		return;
	std::wstring erro;
	if (!d->Define(k, col, v, erro))
	{
		Erro(Fmt(Tr(L"Not changed: %s", L"Não mudou: %s", L"No cambió: %s", L"Không đổi: %s"), erro.c_str()));
		return;
	}
	Aviso(Tr(L"Changed (not saved yet: Ctrl+S saves).", L"Mudou (ainda não gravado: Ctrl+S grava).", L"Cambiado (aún no guardado: Ctrl+S guarda).", L"Đã đổi (chưa lưu: Ctrl+S để lưu)."));
	Redesenha();
}

// ---- Actions ----
std::vector<int> ChavesSelecionadas()
{
	std::vector<int> r;
	for (int l : ui::TabelaSelecionadas(g_tabela))
		if (l >= 0 && l < (int)g_vis.size())
			r.push_back(g_vis[(size_t)l]);
	return r;
}

void Copia(bool paraCliente, bool nomes, bool todas)
{
	dados::Doc* d = D();
	if (!d || !d->s || !d->c || !d->s->carregado || !d->c->carregado)
		return;
	std::vector<int> ks;
	if (todas)
	{
		for (int k : d->linhas)
			if (d->Diferente(k) && (paraCliente ? d->TemS(k) : d->TemC(k)))
				ks.push_back(k);
	}
	else
		ks = ChavesSelecionadas();
	int ok = 0, falhas = 0;
	for (int k : ks)
	{
		std::wstring erro;
		if (d->Copia(k, paraCliente, nomes, erro))
			++ok;
		else
		{
			++falhas;
			Log(ZUI_LOG_WARNING, Fmt(L"[%s] %s", d->chaveTexto(k, ColsChave(d) - 1).c_str(), erro.c_str()));
		}
	}
	d->Monta();
	const std::wstring s = Fmt(Tr(L"%s: %d entries copied, %d with problems (see the log).", L"%s: %d entradas copiadas, %d com problema (ver o log).",
		L"%s: %d entradas copiadas, %d con problemas (ver el registro).", L"%s: đã chép %d mục, %d lỗi (xem nhật ký)."),
		paraCliente ? Tr(L"Server \x2192 client", L"Servidor \x2192 cliente", L"Servidor \x2192 cliente", L"Server \x2192 client")
		: Tr(L"Client \x2192 server", L"Cliente \x2192 servidor", L"Cliente \x2192 servidor", L"Client \x2192 server"), ok, falhas);
	Log(falhas ? ZUI_LOG_WARNING : ZUI_LOG_NORMAL, s);
	Aviso(s);
	Filtra();
	AtualizaBarra();
}

void Duplica()
{
	dados::Doc* d = D();
	const auto ks = ChavesSelecionadas();
	if (!d || !d->chaveLivre || ks.empty())
		return;
	const int modelo = ks[0];
	int nova = d->chaveLivre(modelo);
	if (nova < 0)
	{
		Erro(Tr(L"No free index for a new entry.", L"Não há índice livre para a nova entrada.", L"No hay índice libre para la nueva entrada.", L"Không còn chỉ số trống."));
		return;
	}
	const bool itens = d->id == L"itens", lojas = d->id == L"lojas" || d->id == L"bolsas";
	if (!lojas)
	{
		std::vector<ui::CampoDlg> c(1);
		c[0].rotulo = itens ? Tr(L"New index (0..31, same group)", L"Novo índice (0..31, mesmo grupo)", L"Nuevo índice (0..31, mismo grupo)", L"Chỉ số mới (0..31, cùng nhóm)")
			: Tr(L"New number", L"Novo número", L"Nuevo número", L"Số mới");
		if (!itens && d->chaveMin != LLONG_MIN && d->chaveMax != LLONG_MAX)
			c[0].rotulo += Fmt(L" (%lld..%lld)", d->chaveMin, d->chaveMax);
		c[0].valor = std::to_wstring(itens ? nova % 32 : nova);
		const int b = ui::Dialogo(g_janela, Tr(L"Duplicate entry", L"Duplicar entrada", L"Duplicar entrada", L"Nhân bản mục"),
			Tr(L"The new entry copies every field of the selected one (on both sides).", L"A nova entrada copia todos os campos da selecionada (nos dois lados).",
				L"La nueva entrada copia todos los campos de la seleccionada (en ambos lados).", L"Mục mới chép mọi trường của mục đang chọn (cả hai phía)."),
			c, { Tr(L"Duplicate", L"Duplicar", L"Duplicar", L"Nhân bản"), Tr(L"Cancel", L"Cancelar", L"Cancelar", L"Hủy") }, 0, 1);
		if (b != 0)
			return;
		// Only digits: _wtoi would turn "abc" into 0 and "300x" into 300. The limits of each table are checked
		// by Doc::Duplica (chaveMin / chaveMax: gate.txt 0..254, skills 0..254...).
		std::wstring v = c[0].valor;
		while (!v.empty() && iswspace(v.back()))
			v.pop_back();
		while (!v.empty() && iswspace(v.front()))
			v.erase(v.begin());
		if (v.empty() || v.size() > 9 || !std::all_of(v.begin(), v.end(), [](wchar_t ch) { return ch >= L'0' && ch <= L'9'; }))
		{
			Erro(Fmt(Tr(L"Not duplicated: \"%s\" is not a number.", L"Não duplicou: \"%s\" não é número.", L"No se duplicó: \"%s\" no es un número.", L"Không nhân bản: \"%s\" không phải số."), c[0].valor.c_str()));
			return;
		}
		nova = _wtoi(v.c_str());
		if (itens)
		{
			if (nova > 31)
			{
				Erro(Fmt(Tr(L"Not duplicated: the index goes from 0 to 31 (%d).", L"Não duplicou: o índice vai de 0 a 31 (%d).", L"No se duplicó: el índice va de 0 a 31 (%d).", L"Không nhân bản: chỉ số từ 0 đến 31 (%d)."), nova));
				return;
			}
			nova = (modelo / 32) * 32 + nova;
		}
	}
	std::wstring erro;
	if (!d->Duplica(modelo, nova, erro))
	{
		Erro(Fmt(Tr(L"Not duplicated: %s", L"Não duplicou: %s", L"No se duplicó: %s", L"Không nhân bản: %s"), erro.c_str()));
		return;
	}
	Log(ZUI_LOG_NORMAL, Fmt(Tr(L"%s: new entry %s.", L"%s: nova entrada %s.", L"%s: nueva entrada %s.", L"%s: mục mới %s."), NomeDoc(d), d->chaveTexto(nova, ColsChave(d) - 1).c_str()));
	MontaFiltro();
	Filtra(false);
	for (size_t i = 0; i < g_vis.size(); ++i)
		if (g_vis[i] == nova)
			ui::TabelaSeleciona(g_tabela, (int)i);
	MostraDetalhe();
	AtualizaBarra();
}

void Apaga()
{
	dados::Doc* d = D();
	const auto ks = ChavesSelecionadas();
	if (!d || ks.empty() || d->texto || d->id == L"commonloc" || d->id == L"quests")
		return;
	std::vector<ui::CampoDlg> nada;
	const int b = ui::Dialogo(g_janela, Tr(L"Delete entries", L"Apagar entradas", L"Borrar entradas", L"Xóa mục"),
		Fmt(Tr(L"Delete %d entries (on every side that has them)? Undo (Ctrl+Z) brings them back until you save.",
			L"Apagar %d entradas (nos lados que as têm)? O desfazer (Ctrl+Z) volta até gravar.",
			L"¿Borrar %d entradas (en los lados que las tienen)? Deshacer (Ctrl+Z) las devuelve hasta guardar.",
			L"Xóa %d mục (ở các phía có)? Hoàn tác (Ctrl+Z) đến khi lưu."), (int)ks.size()),
		nada, { Tr(L"Delete", L"Apagar", L"Borrar", L"Xóa"), Tr(L"Cancel", L"Cancelar", L"Cancelar", L"Hủy") }, 1, 1, true);
	if (b != 0)
		return;
	for (int k : ks)
		d->Apaga(k);
	Filtra();
	AtualizaBarra();
}

void Desfaz()
{
	dados::Doc* d = D();
	if (!d || !d->Desfaz())
	{
		Aviso(Tr(L"Nothing to undo.", L"Nada para desfazer.", L"Nada que deshacer.", L"Không có gì để hoàn tác."));
		return;
	}
	Aviso(Fmt(Tr(L"Undone (%d more steps).", L"Desfeito (mais %d passos).", L"Deshecho (%d pasos más).", L"Đã hoàn tác (còn %d bước)."), (int)d->Desfazeres()));
	Filtra();
	AtualizaBarra();
}

void CopiaLinha()
{
	dados::Doc* d = D();
	const auto ks = ChavesSelecionadas();
	if (!d || ks.empty())
		return;
	g_copia = d->CopiaLinha(ks[0]);
	g_copiaDoc = d->id;
	Aviso(Tr(L"Row copied (Ctrl+V pastes it on the selected rows).", L"Linha copiada (Ctrl+V cola nas linhas selecionadas).",
		L"Fila copiada (Ctrl+V la pega en las filas seleccionadas).", L"Đã chép dòng (Ctrl+V dán vào các dòng chọn)."));
}

void ColaLinha()
{
	dados::Doc* d = D();
	if (!d || g_copia.empty() || g_copiaDoc != d->id)
		return;
	for (int k : ChavesSelecionadas())
	{
		std::wstring erro;
		if (!d->ColaLinha(k, g_copia, erro))
			Log(ZUI_LOG_WARNING, erro);
	}
	Filtra();
	AtualizaBarra();
}

bool Salva(dados::Doc* d, bool perguntar = true)
{
	if (!d || !d->Mudou())
		return true;
	const auto erros = d->Valida();
	if (!erros.empty())
	{
		std::wstring t;
		for (size_t i = 0; i < erros.size() && i < 12; ++i)
		{
			t += erros[i] + L"\n";
			Log(ZUI_LOG_ERROR, NomeDoc(d) + std::wstring(L": ") + erros[i]);
		}
		std::vector<ui::CampoDlg> nada;
		ui::Dialogo(g_janela, Tr(L"Not saved", L"Não gravado", L"No guardado", L"Chưa lưu"), t, nada, { L"OK" }, 0, 0, true);
		return false;
	}
	const std::wstring bk = PastaBackupNova();
	bool servidor = false, cliente = false, ok = true;
	std::wstring falhas;
	for (dados::Fonte* f : d->Todas())
	{
		if (!f->Mudou())
			continue;
		std::vector<std::wstring> grav;
		std::wstring erro;
		if (!dados::Grava(*f, bk, grav, erro))
		{
			Log(ZUI_LOG_ERROR, erro);
			falhas += erro + L"\n";
			ok = false;
			continue;
		}
		for (auto& g : grav)
		{
			Log(ZUI_LOG_NORMAL, Fmt(Tr(L"Saved %s (previous one in %s).", L"Gravado %s (o anterior em %s).", L"Guardado %s (el anterior en %s).", L"Đã lưu %s (bản cũ ở %s)."), g.c_str(), bk.c_str()));
			(f->servidor ? servidor : cliente) = true;
		}
	}
	d->Monta();
	if (d->id == L"itens")
		CarregaCatalogo();
	Filtra();
	AtualizaBarra();
	if (ok && perguntar && (servidor || cliente))
	{
		std::wstring t;
		if (servidor)
			t += Tr(L"Server file: restart the GameServer for the change to take effect.\n", L"Arquivo do servidor: reinicie o GameServer para valer.\n",
				L"Archivo del servidor: reinicia el GameServer para que valga.\n", L"Tệp server: khởi động lại GameServer để áp dụng.\n");
		if (cliente)
			t += Tr(L"Client file: it has to be distributed to the players (update, launcher or patch).", L"Arquivo do cliente: tem de ser distribuído aos jogadores (atualizador, launcher ou patch).",
				L"Archivo del cliente: hay que distribuirlo a los jugadores (actualizador, launcher o parche).", L"Tệp client: phải phát cho người chơi (bản cập nhật, launcher hoặc patch).");
		std::vector<ui::CampoDlg> nada;
		ui::Dialogo(g_janela, Tr(L"Saved", L"Gravado", L"Guardado", L"Đã lưu"), t, nada, { L"OK" }, 0, 0);
	}
	if (!ok)
	{
		// The file was not written (removed, locked...): the edits stay open and the screen says so.
		std::vector<ui::CampoDlg> nada;
		ui::Dialogo(g_janela, Tr(L"Not saved", L"Não gravado", L"No guardado", L"Chưa lưu"), falhas, nada, { L"OK" }, 0, 0, true);
	}
	Aviso(ok ? Tr(L"Saved.", L"Gravado.", L"Guardado.", L"Đã lưu.") : Tr(L"Save failed: see the log.", L"Falha ao gravar: ver o log.", L"Error al guardar: ver el registro.", L"Lưu lỗi: xem nhật ký."));
	return ok;
}

// true: can go on (nothing pending, it was saved or discarded).
bool ResolvePendentes()
{
	std::vector<dados::Doc*> p;
	for (auto& d : g_docs)
		if (d->Mudou())
			p.push_back(d.get());
	if (p.empty())
		return true;
	std::wstring nomes;
	for (auto* d : p)
		nomes += std::wstring(L"\x2022 ") + NomeDoc(d) + L"\n";
	std::vector<ui::CampoDlg> nada;
	const int b = ui::Dialogo(g_janela, Tr(L"Unsaved changes", L"Mudanças não gravadas", L"Cambios sin guardar", L"Thay đổi chưa lưu"), nomes, nada,
		{ Tr(L"Save", L"Salvar", L"Guardar", L"Lưu"), Tr(L"Discard", L"Descartar", L"Descartar", L"Bỏ"), Tr(L"Cancel", L"Cancelar", L"Cancelar", L"Hủy") }, 0, 2);
	if (b == 2)
		return false;
	if (b == 0)
		for (auto* d : p)
			if (!Salva(d, false))
				return false;
	return true;
}

// [Arquivos] <screen>.S / <screen>.C in ZoneTool.ini: the last file opened by hand on each side.
std::wstring ChaveIni(const dados::Doc* d, bool cliente) { return d->id + (cliente ? L".C" : L".S"); }

std::wstring IniArquivo(const dados::Doc* d, bool cliente)
{
	wchar_t buf[MAX_PATH * 2] = {};
	GetPrivateProfileStringW(L"Arquivos", ChaveIni(d, cliente).c_str(), L"", buf, ARRAYSIZE(buf), Ini().c_str());
	return buf;
}

void GuardaIniArquivo(const dados::Doc* d, bool cliente, const std::wstring& caminho)
{
	WritePrivateProfileStringW(L"Arquivos", ChaveIni(d, cliente).c_str(), caminho.empty() ? nullptr : caminho.c_str(), Ini().c_str());
}

void Carrega()
{
	const int antes = g_atual;
	g_docs = dados::CriaDocs(g_srv, g_cli, g_cp, g_cpS);
	for (auto& d : g_docs)
		for (dados::Fonte* f : { d->s.get(), d->c.get() })
			if (f && !f->carregado && !f->caminhos.empty())
				Log(ZUI_LOG_WARNING, f->nome + L": " + f->erro + L" (" + f->caminhos[0] + L")");
	// The last file opened for each screen and side (ZoneTool.ini), if it still exists.
	for (auto& d : g_docs)
		for (int lado = 0; lado < 2; ++lado)
		{
			const std::wstring p = IniArquivo(d.get(), lado == 1);
			if (p.empty() || !PathFileExistsW(p.c_str()))
				continue;
			const dados::Fonte* f = lado ? d->c.get() : d->s.get();
			if (f && f->carregado && !f->caminhos.empty() && _wcsicmp(f->caminhos[0].c_str(), p.c_str()) == 0)
				continue;
			std::wstring erro;
			if (!d->Abre(lado == 1, p, erro))
				Log(ZUI_LOG_WARNING, dados::NomeDoArquivo(p) + L": " + erro + L" (" + p + L")");
		}
	EntraTela(std::min(antes, (int)g_docs.size() - 1));
}

void AchaPastas()
{
	wchar_t buf[MAX_PATH * 2] = {};
	GetPrivateProfileStringW(L"ZoneTool", L"PastaServidor", L"", buf, ARRAYSIZE(buf), Ini().c_str());
	g_srv = buf;
	GetPrivateProfileStringW(L"ZoneTool", L"PastaCliente", L"", buf, ARRAYSIZE(buf), Ini().c_str());
	g_cli = buf;
	g_cp = GetPrivateProfileIntW(L"ZoneTool", L"CodificacaoCliente", 1252, Ini().c_str());
	g_cpS = GetPrivateProfileIntW(L"ZoneTool", L"CodificacaoServidor", 949, Ini().c_str());
	if (g_srv.empty())
	{
		const std::wstring a = Procura(L"Data\\lang\\kor\\item(Kor).txt");
		if (!a.empty())
			g_srv = a.substr(0, a.size() - wcslen(L"\\lang\\kor\\item(Kor).txt"));
	}
	if (g_cli.empty())
	{
		const std::wstring a = Procura(L"Client\\Data\\Local\\Item.bmd");
		if (!a.empty())
			g_cli = a.substr(0, a.size() - wcslen(L"\\Local\\Item.bmd"));
	}
}

std::wstring EscolhePasta(const wchar_t* titulo, const std::wstring& atual)
{
	std::wstring r;
	IFileOpenDialog* dlg = nullptr;
	if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dlg))))
		return r;
	DWORD op = 0;
	dlg->GetOptions(&op);
	dlg->SetOptions(op | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM);
	dlg->SetTitle(titulo);
	IShellItem* ini = nullptr;
	if (!atual.empty() && SUCCEEDED(SHCreateItemFromParsingName(atual.c_str(), nullptr, IID_PPV_ARGS(&ini))))
	{
		dlg->SetFolder(ini);
		ini->Release();
	}
	if (SUCCEEDED(dlg->Show(g_janela)))
	{
		IShellItem* it = nullptr;
		if (SUCCEEDED(dlg->GetResult(&it)))
		{
			PWSTR p = nullptr;
			if (SUCCEEDED(it->GetDisplayName(SIGDN_FILESYSPATH, &p)))
			{
				r = p;
				CoTaskMemFree(p);
			}
			it->Release();
		}
	}
	dlg->Release();
	return r;
}

// ---- 3D items ----
bool TemModelos(const std::wstring& p)
{
	return !p.empty() && PathIsDirectoryW((p + L"\\Item").c_str()) && PathFileExistsW((p + L"\\Player\\Player.bmd").c_str());
}

void Aplica3D()
{
	const bool sim = g_modo3d && render::Ativo();
	ui::GradeModo3D(g_grade, sim);
	ui::Marca(g_m3d, sim);
}

// Turns on the 3D drawing with the client Data folder that has the models (Item\ and Player\Player.bmd): the one in
// [ZoneTool] PastaModelos of ZoneTool.ini, otherwise the Client\Data of the client side of the pairs, otherwise found by
// going up folders. Without it (or with an error), simple mode, said once in the log.
void Inicia3D()
{
	g_modo3d = GetPrivateProfileIntW(L"ZoneTool", L"Modo3D", 1, Ini().c_str()) != 0;
	wchar_t buf[MAX_PATH * 2] = {};
	GetPrivateProfileStringW(L"ZoneTool", L"PastaModelos", L"", buf, ARRAYSIZE(buf), Ini().c_str());
	std::wstring pasta = buf;
	if (pasta.empty() && TemModelos(g_cli))
		pasta = g_cli;
	if (pasta.empty())
	{
		const std::wstring a = Procura(L"Client\\Data\\Player\\Player.bmd");
		if (!a.empty())
			pasta = a.substr(0, a.size() - wcslen(L"\\Player\\Player.bmd"));
	}
	if (!g_pasta3d.empty() && pasta == g_pasta3d && render::Ativo())
		return;
	g_pasta3d.clear();
	g_motivo3d.clear();
	if (pasta.empty())
	{
		render::Finaliza();
		g_motivo3d = Tr(L"client folder with the models (Client\\Data\\Item, Player) not found", L"pasta do cliente com os modelos (Client\\Data\\Item, Player) não achada",
			L"carpeta del cliente con los modelos (Client\\Data\\Item, Player) no encontrada", L"không thấy thư mục client có model (Client\\Data\\Item, Player)");
	}
	else
	{
		std::wstring erro;
		if (render::Inicia(pasta, erro))
			g_pasta3d = pasta;
		else
			g_motivo3d = erro;
	}
	if (!g_pasta3d.empty())
	{
		// The game tooltip: Text.bmd, Item.bmd and Skill.bmd of the client; the name, the one from item(Kor).txt.
		std::wstring erroDica;
		dica::DefineNomeItem([](int tipo) { return g_cat.Carregado() ? g_cat.Nome(tipo) : std::wstring(); });
		if (!dica::CarregaCliente(g_pasta3d, erroDica))
			Log(ZUI_LOG_WARNING, Fmt(Tr(L"Game tooltip unavailable: %s", L"Tooltip do jogo indisponível: %s", L"Tooltip del juego no disponible: %s", L"Không có tooltip của game: %s"), erroDica.c_str()));
		Log(ZUI_LOG_NORMAL, Fmt(Tr(L"Client for the 3D items: %s", L"Cliente para os itens 3D: %s", L"Cliente para los objetos 3D: %s", L"Client cho vật phẩm 3D: %s"), g_pasta3d.c_str()));
	}
	else
		Log(ZUI_LOG_WARNING, Fmt(Tr(L"Items in simple mode: %s.", L"Itens no modo simples: %s.", L"Objetos en modo simple: %s.", L"Vật phẩm ở chế độ đơn giản: %s."), g_motivo3d.c_str()));
	ui::DicaJogo dj;
	dj.pode = [](const itens::Item&) { return dica::Carregado(); };
	dj.mede = [](HDC dc, const itens::Item& it) { return dica::Mede(dc, dica::Monta(it, dica::Personagem())); };
	dj.desenha = [](HDC dc, int x, int y, const itens::Item& it) { dica::Desenha(dc, x, y, dica::Monta(it, dica::Personagem())); };
	ui::GradeDicaJogo(g_grade, dj);
	Aplica3D();
}

void TrocaModo3D(bool sim)
{
	if (sim && !render::Ativo())
	{
		Log(ZUI_LOG_WARNING, Fmt(Tr(L"3D is not available: %s. Choose the client folder (File menu).",
			L"O 3D não está disponível: %s. Escolha a pasta do cliente (menu Arquivo).",
			L"El 3D no está disponible: %s. Elige la carpeta del cliente (menú Archivo).",
			L"Không dùng được 3D: %s. Hãy chọn thư mục client (menu Tệp)."), g_motivo3d.c_str()));
		sim = false;
	}
	g_modo3d = sim;
	WritePrivateProfileStringW(L"ZoneTool", L"Modo3D", sim ? L"1" : L"0", Ini().c_str());
	Aplica3D();
}

void TrocaPasta(bool cliente)
{
	if (!ResolvePendentes())
		return;
	const std::wstring p = EscolhePasta(cliente ? Tr(L"Client Data folder (Client\\Data)", L"Pasta Data do cliente (Client\\Data)", L"Carpeta Data del cliente (Client\\Data)", L"Thư mục Data của client (Client\\Data)")
		: Tr(L"GameServer Data folder (the one with lang\\kor)", L"Pasta Data do GameServer (a que tem lang\\kor)", L"Carpeta Data del GameServer (la que tiene lang\\kor)", L"Thư mục Data của GameServer (có lang\\kor)"),
		cliente ? g_cli : g_srv);
	if (p.empty())
		return;
	(cliente ? g_cli : g_srv) = p;
	WritePrivateProfileStringW(L"ZoneTool", cliente ? L"PastaCliente" : L"PastaServidor", p.c_str(), Ini().c_str());
	// New folder: its default files apply to that side (forget the ones opened by hand).
	for (auto& d : g_docs)
		GuardaIniArquivo(d.get(), cliente, L"");
	Log(ZUI_LOG_NORMAL, (cliente ? L"Client\\Data: " : L"Data: ") + p);
	Carrega();
	if (cliente)
		Inicia3D();
}

void TrocaCp(UINT cp, bool servidor = false)
{
	UINT& alvo = servidor ? g_cpS : g_cp;
	if (cp == alvo || !ResolvePendentes())
		return;
	alvo = cp;
	WritePrivateProfileStringW(L"ZoneTool", servidor ? L"CodificacaoServidor" : L"CodificacaoCliente", std::to_wstring(cp).c_str(), Ini().c_str());
	Log(ZUI_LOG_NORMAL, Fmt(Tr(L"Client texts shown as code page %u (the bytes of the files do not change).", L"Textos do cliente vistos como página de código %u (os bytes dos arquivos não mudam).",
		L"Textos del cliente vistos como página de códigos %u (los bytes de los archivos no cambian).", L"Chữ của client hiển thị theo bảng mã %u (byte của tệp không đổi)."), cp));
	Carrega();
}

// ---- Open, Save as and Close per side ----
// Windows file dialog. salvar: the save one. filtro: "*.bmd" (plus "all files").
std::wstring DialogoArquivo(bool salvar, const std::wstring& titulo, const std::wstring& filtro, const std::wstring& pasta, const std::wstring& nome)
{
	std::wstring r;
	IFileDialog* dlg = nullptr;
	if (FAILED(CoCreateInstance(salvar ? CLSID_FileSaveDialog : CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dlg))))
		return r;
	DWORD op = 0;
	dlg->GetOptions(&op);
	dlg->SetOptions(op | FOS_FORCEFILESYSTEM | (salvar ? FOS_OVERWRITEPROMPT : FOS_FILEMUSTEXIST));
	dlg->SetTitle(titulo.c_str());
	const std::wstring rot = filtro.substr(filtro.find(L'.') + 1) + L" (" + filtro + L")";
	const std::wstring todos = Tr(L"All files (*.*)", L"Todos os arquivos (*.*)", L"Todos los archivos (*.*)", L"Mọi tệp (*.*)");
	COMDLG_FILTERSPEC fs[2] = { { rot.c_str(), filtro.c_str() }, { todos.c_str(), L"*.*" } };
	dlg->SetFileTypes(2, fs);
	if (!nome.empty())
		dlg->SetFileName(nome.c_str());
	IShellItem* ini = nullptr;
	if (!pasta.empty() && SUCCEEDED(SHCreateItemFromParsingName(pasta.c_str(), nullptr, IID_PPV_ARGS(&ini))))
	{
		dlg->SetFolder(ini);
		ini->Release();
	}
	if (SUCCEEDED(dlg->Show(g_janela)))
	{
		IShellItem* it = nullptr;
		if (SUCCEEDED(dlg->GetResult(&it)))
		{
			PWSTR p = nullptr;
			if (SUCCEEDED(it->GetDisplayName(SIGDN_FILESYSPATH, &p)))
			{
				r = p;
				CoTaskMemFree(p);
			}
			it->Release();
		}
	}
	dlg->Release();
	return r;
}

// Folder for the dialog: the one of the file open on the side, otherwise the default folder of the side.
std::wstring PastaDoLado(const dados::Doc* d, bool cliente)
{
	const dados::Fonte* f = cliente ? d->c.get() : d->s.get();
	if (f && !f->caminhos.empty())
	{
		wchar_t buf[MAX_PATH * 2];
		wcscpy_s(buf, f->caminhos[0].c_str());
		PathRemoveFileSpecW(buf);
		if (PathIsDirectoryW(buf))
			return buf;
	}
	return cliente ? g_cli : g_srv;
}

// Does the side have a pending edit? Asks (Save / Discard / Cancel). true: can go on.
bool ResolveLado(dados::Doc* d, bool cliente)
{
	const dados::Fonte* f = cliente ? d->c.get() : d->s.get();
	if (!f || !f->carregado || !f->Mudou())
		return true;
	std::vector<ui::CampoDlg> nada;
	const int b = ui::Dialogo(g_janela, Tr(L"Unsaved changes", L"Mudanças não gravadas", L"Cambios sin guardar", L"Thay đổi chưa lưu"),
		Fmt(Tr(L"%s has changes that were not saved.", L"%s tem mudanças não gravadas.", L"%s tiene cambios sin guardar.", L"%s có thay đổi chưa lưu."), f->nome.c_str()), nada,
		{ Tr(L"Save", L"Salvar", L"Guardar", L"Lưu"), Tr(L"Discard", L"Descartar", L"Descartar", L"Bỏ"), Tr(L"Cancel", L"Cancelar", L"Cancelar", L"Hủy") }, 0, 2);
	if (b == 2)
		return false;
	if (b == 0)
		return Salva(d, false);
	return true;
}

void DepoisDeTrocarArquivo(dados::Doc* d)
{
	if (d->id == L"itens")
		CarregaCatalogo();
	MontaFiltro();
	EntraTela(g_atual);
}

// Opens the file on a side of the current screen (dialog if the path is empty).
void AbreArquivo(bool cliente, std::wstring caminho = L"")
{
	dados::Doc* d = D();
	if (!d || !(cliente ? d->fabC : d->fabS))
		return;
	if (caminho.empty())
	{
		const std::wstring nome = cliente ? d->arqC : d->arqS;
		caminho = DialogoArquivo(false, Fmt(Tr(L"Open %s (%s)", L"Abrir %s (%s)", L"Abrir %s (%s)", L"Mở %s (%s)"), nome.c_str(), RotuloLado(cliente).c_str()),
			cliente ? d->extC : d->extS, PastaDoLado(d, cliente), L"");
		if (caminho.empty())
			return;
	}
	// Shops and bags: each file keeps its own edits; swapping the file of only one side just asks.
	if (!(d->varios && !cliente) && !ResolveLado(d, cliente))
		return;
	std::wstring erro;
	if (!d->Abre(cliente, caminho, erro))
	{
		Erro(Fmt(Tr(L"%s not opened: %s (what was open stays).", L"%s não abriu: %s (o que estava aberto fica).", L"%s no se abrió: %s (lo que estaba abierto queda).", L"%s không mở được: %s (giữ tệp đang mở)."),
			caminho.c_str(), erro.c_str()));
		return;
	}
	GuardaIniArquivo(d, cliente, caminho);
	Log(ZUI_LOG_NORMAL, Fmt(Tr(L"%s: opened %s.", L"%s: aberto %s.", L"%s: abierto %s.", L"%s: đã mở %s."), NomeDoc(d), caminho.c_str()));
	DepoisDeTrocarArquivo(d);
}

void FechaArquivo(bool cliente)
{
	dados::Doc* d = D();
	if (!d || !ResolveLado(d, cliente))
		return;
	d->Fecha(cliente);
	GuardaIniArquivo(d, cliente, L"");
	DepoisDeTrocarArquivo(d);
}

void SalvaComo(bool cliente)
{
	dados::Doc* d = D();
	dados::Fonte* f = d ? (cliente ? d->c.get() : d->s.get()) : nullptr;
	if (!f || !f->carregado)
		return;
	const auto erros = d->Valida();
	if (!erros.empty())
	{
		Erro(erros[0]);
		return;
	}
	const std::wstring p = DialogoArquivo(true, Fmt(Tr(L"Save %s as", L"Salvar %s como", L"Guardar %s como", L"Lưu %s thành"), f->nome.c_str()),
		cliente ? d->extC : d->extS, PastaDoLado(d, cliente), f->nome);
	if (p.empty())
		return;
	std::wstring erro;
	if (!dados::GravaComo(*f, p, PastaBackupNova(), erro))
	{
		Erro(erro);
		return;
	}
	GuardaIniArquivo(d, cliente, p);
	Log(ZUI_LOG_NORMAL, Fmt(Tr(L"Saved %s.", L"Gravado %s.", L"Guardado %s.", L"Đã lưu %s."), p.c_str()));
	d->Monta();
	DepoisDeTrocarArquivo(d);
}

// File dropped on the window: the side by the file name of the screen, otherwise by the extension.
void SoltaArquivo(const std::wstring& caminho)
{
	dados::Doc* d = D();
	if (!d)
		return;
	const wchar_t* nome = PathFindFileNameW(caminho.c_str());
	int lado = -1;
	if (d->fabS && PathMatchSpecW(nome, d->varios ? d->padraoVarios.c_str() : d->arqS.c_str()))
		lado = 0;
	else if (d->fabC && _wcsicmp(nome, d->arqC.c_str()) == 0)
		lado = 1;
	else
	{
		const bool s = d->fabS && PathMatchSpecW(nome, d->extS.c_str()), c = d->fabC && PathMatchSpecW(nome, d->extC.c_str());
		lado = s ? 0 : c ? 1 : -1;
	}
	if (lado < 0)
	{
		Erro(Fmt(Tr(L"%s is not a file of this screen.", L"%s não é arquivo desta tela.", L"%s no es un archivo de esta pantalla.", L"%s không phải tệp của màn hình này."), nome));
		return;
	}
	AbreArquivo(lado == 1, caminho);
}

// ---- Shops and bags: add, move up and move down ----
void SelecionaChave(int k)
{
	for (size_t i = 0; i < g_vis.size(); ++i)
		if (g_vis[i] == k)
			ui::TabelaSeleciona(g_tabela, (int)i);
	MostraDetalhe();
}

void PoeItem()
{
	dados::Doc* d = D();
	const int t = ui::SeletorValor(g_selItem);
	if (!d || !d->varios)
		return;
	if (t < 0)
	{
		Erro(Tr(L"Choose the item first (the selector has a search).", L"Escolha o item antes (o seletor tem busca).", L"Elige el objeto antes (el selector tiene búsqueda).", L"Chọn vật phẩm trước (bộ chọn có tìm kiếm)."));
		return;
	}
	const auto ks = ChavesSelecionadas();
	int nova = -1;
	std::wstring erro;
	if (!d->Insere(ks.empty() ? -1 : ks.back(), t / 32, t % 32, nova, erro))
	{
		Erro(Fmt(Tr(L"Not added: %s", L"Não entrou: %s", L"No se agregó: %s", L"Không thêm: %s"), erro.c_str()));
		return;
	}
	Log(ZUI_LOG_NORMAL, Fmt(Tr(L"%s: item %d/%d added to %s.", L"%s: item %d/%d posto em %s.", L"%s: objeto %d/%d agregado a %s.", L"%s: đã thêm %d/%d vào %s."),
		NomeDoc(d), t / 32, t % 32, d->s->nome.c_str()));
	Filtra(false);
	SelecionaChave(nova);
	AtualizaBarra();
}

void Move(int passo)
{
	dados::Doc* d = D();
	const auto ks = ChavesSelecionadas();
	if (!d || !EhLoja(d) || ks.size() != 1)
		return;
	int i = -1;
	for (size_t j = 0; j < d->linhas.size(); ++j)
		if (d->linhas[j] == ks[0])
			i = (int)j;
	const int o = i + passo;
	if (i < 0 || o < 0 || o >= (int)d->linhas.size())
		return;
	std::wstring erro;
	if (!d->Troca(d->linhas[(size_t)i], d->linhas[(size_t)o], erro))
	{
		Erro(erro);
		return;
	}
	const int alvo = d->linhas[(size_t)o];
	Filtra(false);
	SelecionaChave(alvo);
	AtualizaBarra();
}

void Sobre()
{
	ZuiAboutInfo ai{};
	ai.title = L"ZoneTool 1.0";
	ai.lines = Tr(L"Data file editor (server txt and client bmd) for the GameServer 0.96.40 and main 0.97d\nCopyright (C) 2026 ZoneDev",
		L"Editor dos arquivos de dados (txt do servidor e bmd do cliente) do GameServer 0.96.40 e do main 0.97d\nCopyright (C) 2026 ZoneDev",
		L"Editor de archivos de datos (txt del servidor y bmd del cliente) del GameServer 0.96.40 y del main 0.97d\nCopyright (C) 2026 ZoneDev",
		L"Trình sửa tệp dữ liệu (txt server và bmd client) cho GameServer 0.96.40 và main 0.97d\nCopyright (C) 2026 ZoneDev");
	if (!ZuiShowAbout(g_janela, &ai))
		MessageBoxW(g_janela, ai.title, L"ZoneTool", MB_OK);
}

// ---- Layout ----
void Poe(HWND h, int x, int y, int w, int hh) { MoveWindow(h, x, y, w, hh, TRUE); }

void Layout()
{
	if (!g_pTab || g_area.right <= g_area.left)
		return;
	const int x = g_area.left, y = g_area.top, w = g_area.right - g_area.left, h = g_area.bottom - g_area.top;
	// Shops: the detail panel (7 numeric fields) narrower, to leave room for the grid and the table.
	const int wDet = EhLoja(D()) ? 250 : std::min(380, std::max(300, w / 4));
	const int wTab = w - wDet - 12;
	Poe(g_pTab, x, y, wTab, h);
	Poe(g_pDet, x + wTab + 12, y, wDet, h);

	auto largura = [](HWND b) {
		wchar_t t[64];
		GetWindowTextW(b, t, ARRAYSIZE(t));
		HDC dc = GetDC(b);
		HGDIOBJ o = SelectObject(dc, ui::F().textoSB);
		SIZE sz;
		GetTextExtentPoint32W(dc, t, (int)wcslen(t), &sz);
		SelectObject(dc, o);
		ReleaseDC(b, dc);
		return (int)sz.cx + 28;
	};

	// Shops: the 8x15 grid on the right, the full height of the panel (the 3D switch on the title row), and the
	// rest (file rows, bar and table) to the left of it, in wEsq.
	int wEsq = wTab;
	if (IsWindowVisible(g_grade))
	{
		const SIZE gs = ui::GradeTamanho(g_grade, 10 * 40 + 2, h - 44 - 12);
		const int gx = wTab - 12 - gs.cx;
		Poe(g_m3d, gx + 4, 8, gs.cx - 4, 32);
		Poe(g_grade, gx, 44, gs.cx, gs.cy);
		wEsq = gx - 4;
	}

	// The file rows (one per side): path on the left, buttons on the right. Shops and bags: the file
	// selector in place of the server path and, below, what the GS says about it.
	int by = 46;
	for (int lado = 0; lado < 2; ++lado)
	{
		if (!IsWindowVisible(g_bAbre[lado]))
			continue;
		int rx = wEsq - 18;
		for (HWND b : { g_bFecha[lado], g_bSalvaComo[lado], g_bAbre[lado] })
			if (IsWindowVisible(b))
			{
				const int bw = largura(b);
				rx -= bw;
				Poe(b, rx, by, bw, 32);
				rx -= 8;
			}
		if (lado == 0 && IsWindowVisible(g_selArq))
		{
			Poe(g_selArq, 18, by, std::min(320, rx - 26), 32);
			Poe(g_rotInfo, 18, by + 38, wEsq - 36, 22);
			by += 28;
		}
		else
			Poe(g_rotArq[lado], 18, by, rx - 26, 32);
		by += 40;
	}

	// Top bar of the table panel.
	int bx = 18;
	ui::PoeCampo(g_busca, bx, by, 220);
	bx += 232;
	if (IsWindowVisible(g_filtro))
	{
		Poe(g_filtro, bx, by, 190, 32);
		bx += 202;
	}
	if (IsWindowVisible(g_soDif))
	{
		Poe(g_soDif, bx, by, 150, 32);
		bx += 158;
	}
	for (HWND b : { g_selItem, g_bAdd, g_bS2C, g_bC2S, g_bDup, g_bApagar, g_bSobe, g_bDesce, g_bDesfazer })
		if (IsWindowVisible(b))
		{
			const int bw = b == g_selItem ? 300 : largura(b);
			if (bx + bw > wEsq - 18)
			{
				bx = 18;
				by += 42;
			}
			Poe(b, bx, by, bw, 32);
			bx += bw + 8;
		}
	Poe(g_tabela, 12, by + 46, wEsq - 24, h - (by + 46) - 40);

	// Detail panel.
	int dy = 46;
	const int dw = wDet - 36;
	if (IsWindowVisible(g_texto))
	{
		Poe(g_texto, 18 + 8, dy + 7, dw - 16, 150 - 14);	// multiline: the panel frame sits 8/7 px outside
		dy += 158;
		Poe(g_contador, 18, dy, dw - 110, 24);
		Poe(g_aplicar, 18 + dw - 100, dy - 2, 100, 30);
		dy += 36;
	}
	int n = 0;
	for (int i = 0; i < kCamposMax; ++i)
		if (g_campoCol[i] >= 0)
			++n;
	const bool duas = n > 8;
	const int cw = duas ? (dw - 12) / 2 : dw;
	const int passo = 54;
	for (int i = 0, vis = 0; i < kCamposMax; ++i)
	{
		if (g_campoCol[i] < 0)
			continue;
		const int col = duas ? vis % 2 : 0, lin = duas ? vis / 2 : vis;
		const int fx = 18 + col * (cw + 12), fy = dy + lin * passo;
		const bool cabe = fy + 50 < h - 36;
		ShowWindow(g_rot[i], cabe ? SW_SHOW : SW_HIDE);
		ShowWindow(g_campo[i], cabe ? SW_SHOW : SW_HIDE);
		Poe(g_rot[i], fx, fy, cw, 16);
		ui::PoeCampo(g_campo[i], fx, fy + 18, cw, 30);
		++vis;
	}
	InvalidateRect(g_pTab, nullptr, TRUE);
	InvalidateRect(g_pDet, nullptr, TRUE);
}

void AoMudarArea(ZuiWindow*, const RECT* rc, void*)
{
	g_area = *rc;
	Layout();
}

void Textos()
{
	SetWindowTextW(g_bS2C, Tr(L"Server \x2192 client", L"Servidor \x2192 cliente", L"Servidor \x2192 cliente", L"Server \x2192 client"));
	SetWindowTextW(g_bC2S, Tr(L"Client \x2192 server", L"Cliente \x2192 servidor", L"Cliente \x2192 servidor", L"Client \x2192 server"));
	SetWindowTextW(g_bDup, Tr(L"Duplicate", L"Duplicar", L"Duplicar", L"Nhân bản"));
	SetWindowTextW(g_bApagar, Tr(L"Delete", L"Apagar", L"Borrar", L"Xóa"));
	SetWindowTextW(g_bDesfazer, Tr(L"Undo", L"Desfazer", L"Deshacer", L"Hoàn tác"));
	SetWindowTextW(g_soDif, Tr(L"Only differences", L"Só diferenças", L"Solo diferencias", L"Chỉ khác biệt"));
	SetWindowTextW(g_aplicar, Tr(L"Apply", L"Aplicar", L"Aplicar", L"Áp dụng"));
	for (int lado = 0; lado < 2; ++lado)
	{
		SetWindowTextW(g_bAbre[lado], Tr(L"Open...", L"Abrir...", L"Abrir...", L"Mở..."));
		SetWindowTextW(g_bSalvaComo[lado], Tr(L"Save as...", L"Salvar como...", L"Guardar como...", L"Lưu thành..."));
		SetWindowTextW(g_bFecha[lado], Tr(L"Close", L"Fechar", L"Cerrar", L"Đóng"));
	}
	SetWindowTextW(g_bAdd, Tr(L"Add item", L"Pôr item", L"Agregar objeto", L"Thêm vật phẩm"));
	SetWindowTextW(g_bSobe, Tr(L"Move up", L"Subir", L"Subir", L"Lên"));
	SetWindowTextW(g_bDesce, Tr(L"Move down", L"Descer", L"Bajar", L"Xuống"));
	SetWindowTextW(g_m3d, Tr(L"Items in 3D, as in the game", L"Itens em 3D, como no jogo", L"Objetos en 3D, como en el juego", L"Vật phẩm 3D như trong game"));
	SendMessageW(g_busca, EM_SETCUEBANNER, TRUE, reinterpret_cast<LPARAM>(Tr(L"Search (Ctrl+F)", L"Buscar (Ctrl+F)", L"Buscar (Ctrl+F)", L"Tìm (Ctrl+F)")));
}

void AoTrocarIdioma(int, void*)
{
	Textos();
	EntraTela(g_atual);
}

// ---- Window ----
void CriaControles()
{
	g_pTab = ui::Painel(g_janela, L"");
	g_busca = ui::Campo(g_pTab, ID_BUSCA);
	g_filtro = ui::Seletor(g_pTab, ID_FILTRO);
	g_soDif = ui::Marca(g_pTab, ID_SODIF, L"");
	g_bS2C = ui::Botao(g_pTab, ID_B_S2C, L"");
	g_bC2S = ui::Botao(g_pTab, ID_B_C2S, L"");
	g_bDup = ui::Botao(g_pTab, ID_B_DUP, L"");
	g_bApagar = ui::Botao(g_pTab, ID_B_APAGAR, L"", false, true);
	g_bDesfazer = ui::Botao(g_pTab, ID_B_DESFAZER, L"");
	for (int lado = 0; lado < 2; ++lado)
	{
		g_rotArq[lado] = ui::Rotulo(g_pTab, L"");
		SetWindowLongPtrW(g_rotArq[lado], GWL_STYLE, (GetWindowLongPtrW(g_rotArq[lado], GWL_STYLE) & ~SS_ENDELLIPSIS) | SS_PATHELLIPSIS);
		g_bAbre[lado] = ui::Botao(g_pTab, lado ? ID_ABRE_C : ID_ABRE_S, L"");
		g_bSalvaComo[lado] = ui::Botao(g_pTab, lado ? ID_SALVACOMO_C : ID_SALVACOMO_S, L"");
		g_bFecha[lado] = ui::Botao(g_pTab, lado ? ID_FECHA_C : ID_FECHA_S, L"");
	}
	g_selArq = ui::Seletor(g_pTab, ID_SELARQ);
	g_rotInfo = ui::Rotulo(g_pTab, L"");
	g_selItem = ui::Seletor(g_pTab, ID_SELITEM, ui::F().coreano);
	g_bAdd = ui::Botao(g_pTab, ID_B_ADD, L"", true);
	g_bSobe = ui::Botao(g_pTab, ID_B_SOBE, L"");
	g_bDesce = ui::Botao(g_pTab, ID_B_DESCE, L"");
	g_m3d = ui::Marca(g_pTab, ID_M3D, L"");
	g_grade = ui::Grade(g_pTab, ID_GRADE);
	g_gradeLoja.Limpa(true);
	ui::GradeSomenteLeitura(g_grade, true);
	ui::GradeDados(g_grade, &g_gradeLoja, &g_cat, [](const itens::Item& it) { return g_cat.Nome(it.tipo); });
	g_tabela = ui::Tabela(g_pTab, ID_TABELA);
	ui::FonteTabela f;
	f.linhas = [] { return (int)g_vis.size(); };
	f.texto = TextoCelula;
	f.estado = EstadoCelula;
	f.editavel = [](int l, int c) {
		dados::Doc* d = D();
		return d && l >= 0 && l < (int)g_vis.size() && ColDoc(d, c) >= 0 && d->Editavel(g_vis[(size_t)l], ColDoc(d, c));
	};
	f.edita = [](int l, int c, const std::wstring& v) {
		dados::Doc* d = D();
		if (d && l >= 0 && l < (int)g_vis.size() && ColDoc(d, c) >= 0)
			Edita(g_vis[(size_t)l], ColDoc(d, c), v);
	};
	ui::TabelaFonte(g_tabela, f);

	g_pDet = ui::Painel(g_janela, L"");
	g_texto = ui::Campo(g_pDet, ID_TEXTO, ES_MULTILINE | ES_AUTOVSCROLL | WS_VSCROLL);
	ui::Escuro(g_texto);
	g_contador = ui::Rotulo(g_pDet, L"");
	g_aplicar = ui::Botao(g_pDet, ID_APLICAR, L"", true);
	for (int i = 0; i < kCamposMax; ++i)
	{
		g_rot[i] = ui::Rotulo(g_pDet, L"");
		g_campo[i] = ui::Campo(g_pDet, ID_CAMPO0 + i);
		g_campoCol[i] = -1;
	}
	Textos();
}

void AplicaCampo(int i)
{
	dados::Doc* d = D();
	if (!d || i < 0 || i >= kCamposMax || g_campoCol[i] < 0 || g_detChave < 0)
		return;
	Edita(g_detChave, g_campoCol[i], ui::Texto(g_campo[i]));
}

void ControleMudou(int id, WORD code, HWND)
{
	switch (id)
	{
	case ID_BUSCA:
		if (code == EN_CHANGE)
			SetTimer(g_janela, TIMER_BUSCA, 250, nullptr);
		return;
	case ID_FILTRO:
		if (code == ui::ZN_MUDOU)
			Filtra();
		return;
	case ID_SODIF:
		if (code == BN_CLICKED)
		{
			ui::Marca(g_soDif, !ui::Marcado(g_soDif));
			Filtra();
		}
		return;
	case ID_TABELA:
		if (code == ui::ZN_SELECAO)
			MostraDetalhe();
		else if (code == ui::ZN_ORDENA)
		{
			const int c = ui::TabelaColunaClicada(g_tabela);
			g_ordAsc = (c == g_ordCol) ? !g_ordAsc : true;
			g_ordCol = c;
			Filtra();
		}
		return;
	case ID_B_S2C: if (code == BN_CLICKED) Copia(true, false, false); return;
	case ID_B_C2S: if (code == BN_CLICKED) Copia(false, false, false); return;
	case ID_B_DUP: if (code == BN_CLICKED) Duplica(); return;
	case ID_B_APAGAR: if (code == BN_CLICKED) Apaga(); return;
	case ID_B_DESFAZER: if (code == BN_CLICKED) Desfaz(); return;
	case ID_ABRE_S: case ID_ABRE_C: if (code == BN_CLICKED) AbreArquivo(id == ID_ABRE_C); return;
	case ID_SALVACOMO_S: case ID_SALVACOMO_C: if (code == BN_CLICKED) SalvaComo(id == ID_SALVACOMO_C); return;
	case ID_FECHA_S: case ID_FECHA_C: if (code == BN_CLICKED) FechaArquivo(id == ID_FECHA_C); return;
	case ID_B_ADD: if (code == BN_CLICKED) PoeItem(); return;
	case ID_B_SOBE: if (code == BN_CLICKED) Move(-1); return;
	case ID_B_DESCE: if (code == BN_CLICKED) Move(1); return;
	case ID_SELARQ:
		if (code == ui::ZN_MUDOU && D() && D()->varios)
		{
			dados::Doc* d = D();
			const int i = ui::SeletorValor(g_selArq);
			if (i >= 0 && i != d->ArquivoAtual())
			{
				d->EscolheArquivo(i);
				if (d->s && !d->s->caminhos.empty())
					GuardaIniArquivo(d, false, d->s->caminhos[0]);
				EntraTela(g_atual);
			}
		}
		return;
	case ID_GRADE:
		if (code == ui::ZN_SELECAO && D())
		{
			const int slot = ui::GradeSelecao(g_grade);
			for (size_t i = 0; i < g_posLoja.size() && i < D()->linhas.size(); ++i)
				if (slot >= 0 && g_posLoja[i] == slot)
				{
					SelecionaChave(D()->linhas[i]);
					break;
				}
		}
		else if (code == ui::ZN_RENDER)
			for (const std::wstring& m : render::Mensagens())
				Log(ZUI_LOG_WARNING, m);
		return;
	case ID_M3D:
		if (code == BN_CLICKED)
			TrocaModo3D(ui::Marcado(g_m3d));
		return;
	case ID_TEXTO:
		if (code == EN_CHANGE)
			ContaBytes();
		return;
	case ID_APLICAR:
		if (code == BN_CLICKED && D() && g_detChave >= 0)
			Edita(g_detChave, D()->campoTexto, ui::Texto(g_texto));
		return;
	}
	if (id >= ID_CAMPO0 && id < ID_CAMPO0 + kCamposMax && code == EN_KILLFOCUS)
		AplicaCampo(id - ID_CAMPO0);
}

HMENU MontaMenu()
{
	HMENU barra = CreateMenu();
	HMENU arq = CreatePopupMenu();
	AppendMenuW(arq, MF_STRING, CMD_SALVAR, L"&Save\tCtrl+S");
	AppendMenuW(arq, MF_STRING, CMD_SALVAR_TUDO, L"Save &all");
	AppendMenuW(arq, MF_STRING, CMD_RECARREGAR, L"&Reload\tF5");
	AppendMenuW(arq, MF_SEPARATOR, 0, nullptr);
	AppendMenuW(arq, MF_STRING, CMD_PASTA_SERVIDOR, L"Ser&ver folder (Data)...");
	AppendMenuW(arq, MF_STRING, CMD_PASTA_CLIENTE, L"&Client folder (Client\\Data)...");
	AppendMenuW(arq, MF_STRING, CMD_MODO3D, L"&Items in 3D (as in the game)");
	HMENU cp = CreatePopupMenu();
	AppendMenuW(cp, MF_STRING, CMD_CP_1252, L"1252 - Western (EN/ES/PT)");
	AppendMenuW(cp, MF_STRING, CMD_CP_949, L"949 - Korean");
	AppendMenuW(cp, MF_STRING, CMD_CP_936, L"936 - Chinese (simplified)");
	AppendMenuW(cp, MF_STRING, CMD_CP_1258, L"1258 - Vietnamese");
	AppendMenuW(cp, MF_STRING, CMD_CP_1251, L"1251 - Cyrillic");
	AppendMenuW(cp, MF_STRING, CMD_CP_874, L"874 - Thai");
	AppendMenuW(arq, MF_POPUP, reinterpret_cast<UINT_PTR>(cp), L"Client &encoding");
	HMENU cps = CreatePopupMenu();
	AppendMenuW(cps, MF_STRING, CMD_CPS_949, L"949 - Korean");
	AppendMenuW(cps, MF_STRING, CMD_CPS_936, L"936 - Chinese (simplified)");
	AppendMenuW(cps, MF_STRING, CMD_CPS_1252, L"1252 - Western");
	AppendMenuW(arq, MF_POPUP, reinterpret_cast<UINT_PTR>(cps), L"Server encodin&g");
	AppendMenuW(arq, MF_STRING, CMD_PASTA_BACKUP, L"Open &backup folder");
	AppendMenuW(arq, MF_SEPARATOR, 0, nullptr);
	AppendMenuW(arq, MF_STRING, CMD_SAIR, L"E&xit");
	AppendMenuW(barra, MF_POPUP, reinterpret_cast<UINT_PTR>(arq), L"&File");
	HMENU ed = CreatePopupMenu();
	AppendMenuW(ed, MF_STRING, CMD_DESFAZER, L"&Undo\tCtrl+Z");
	AppendMenuW(ed, MF_STRING, CMD_COPIAR, L"&Copy row\tCtrl+C");
	AppendMenuW(ed, MF_STRING, CMD_COLAR, L"&Paste row\tCtrl+V");
	AppendMenuW(ed, MF_STRING, CMD_DUPLICAR, L"&Duplicate\tCtrl+D");
	AppendMenuW(ed, MF_STRING, CMD_APAGAR, L"De&lete\tDel");
	AppendMenuW(ed, MF_STRING, CMD_BUSCAR, L"&Find\tCtrl+F");
	AppendMenuW(ed, MF_SEPARATOR, 0, nullptr);
	AppendMenuW(ed, MF_STRING, CMD_S2C, L"Server \x2192 client (selection)");
	AppendMenuW(ed, MF_STRING, CMD_C2S, L"Client \x2192 server (selection)");
	AppendMenuW(ed, MF_STRING, CMD_TODAS_S2C, L"Server \x2192 client (all differences)");
	AppendMenuW(ed, MF_STRING, CMD_TODAS_C2S, L"Client \x2192 server (all differences)");
	AppendMenuW(ed, MF_STRING, CMD_NOME_S2C, L"Copy &name server \x2192 client (selection)");
	AppendMenuW(ed, MF_STRING, CMD_NOME_C2S, L"Copy na&me client \x2192 server (selection)");
	AppendMenuW(barra, MF_POPUP, reinterpret_cast<UINT_PTR>(ed), L"&Edit");
	HMENU aj = CreatePopupMenu();
	AppendMenuW(aj, MF_STRING, CMD_SOBRE, L"&About...");
	AppendMenuW(barra, MF_POPUP, reinterpret_cast<UINT_PTR>(aj), L"&Help");
	return barra;
}

void RegistraTraducoes()
{
	ZuiMenuTrPopup(CMD_SALVAR, L"&File", L"&Arquivo", L"&Archivo", L"&Tệp");
	ZuiMenuTrPopup(CMD_DESFAZER, L"&Edit", L"&Editar", L"&Editar", L"&Sửa");
	ZuiMenuTrPopup(CMD_SOBRE, L"&Help", L"Aj&uda", L"Ay&uda", L"&Trợ giúp");
	ZuiMenuTr(CMD_SALVAR, L"&Save\tCtrl+S", L"&Salvar\tCtrl+S", L"&Guardar\tCtrl+S", L"&Lưu\tCtrl+S");
	ZuiMenuTr(CMD_SALVAR_TUDO, L"Save &all", L"Salvar &tudo", L"Guardar &todo", L"Lưu &tất cả");
	ZuiMenuTr(CMD_RECARREGAR, L"&Reload\tF5", L"&Recarregar\tF5", L"&Recargar\tF5", L"&Tải lại\tF5");
	ZuiMenuTr(CMD_PASTA_SERVIDOR, L"Ser&ver folder (Data)...", L"Pasta do &servidor (Data)...", L"Carpeta del &servidor (Data)...", L"Thư mục &server (Data)...");
	ZuiMenuTr(CMD_PASTA_CLIENTE, L"&Client folder (Client\\Data)...", L"Pasta do &cliente (Client\\Data)...", L"Carpeta del &cliente (Client\\Data)...", L"Thư mục &client (Client\\Data)...");
	ZuiMenuTr(CMD_MODO3D, L"&Items in 3D (as in the game)", L"&Itens em 3D (como no jogo)", L"&Objetos en 3D (como en el juego)", L"&Vật phẩm 3D (như trong game)");
	ZuiMenuTr(CMD_PASTA_BACKUP, L"Open &backup folder", L"Abrir a pasta de &backup", L"Abrir la carpeta de &copias", L"Mở thư mục &sao lưu");
	ZuiMenuTr(CMD_SAIR, L"E&xit", L"Sai&r", L"&Salir", L"T&hoát");
	ZuiMenuTr(CMD_DESFAZER, L"&Undo\tCtrl+Z", L"&Desfazer\tCtrl+Z", L"&Deshacer\tCtrl+Z", L"&Hoàn tác\tCtrl+Z");
	ZuiMenuTr(CMD_COPIAR, L"&Copy row\tCtrl+C", L"&Copiar linha\tCtrl+C", L"&Copiar fila\tCtrl+C", L"&Chép dòng\tCtrl+C");
	ZuiMenuTr(CMD_COLAR, L"&Paste row\tCtrl+V", L"Co&lar linha\tCtrl+V", L"&Pegar fila\tCtrl+V", L"&Dán dòng\tCtrl+V");
	ZuiMenuTr(CMD_DUPLICAR, L"&Duplicate\tCtrl+D", L"D&uplicar\tCtrl+D", L"D&uplicar\tCtrl+D", L"&Nhân bản\tCtrl+D");
	ZuiMenuTr(CMD_APAGAR, L"De&lete\tDel", L"&Apagar\tDel", L"&Borrar\tDel", L"&Xóa\tDel");
	ZuiMenuTr(CMD_BUSCAR, L"&Find\tCtrl+F", L"&Buscar\tCtrl+F", L"&Buscar\tCtrl+F", L"&Tìm\tCtrl+F");
	ZuiMenuTr(CMD_S2C, L"Server \x2192 client (selection)", L"Servidor \x2192 cliente (seleção)", L"Servidor \x2192 cliente (selección)", L"Server \x2192 client (đang chọn)");
	ZuiMenuTr(CMD_C2S, L"Client \x2192 server (selection)", L"Cliente \x2192 servidor (seleção)", L"Cliente \x2192 servidor (selección)", L"Client \x2192 server (đang chọn)");
	ZuiMenuTr(CMD_TODAS_S2C, L"Server \x2192 client (all differences)", L"Servidor \x2192 cliente (todas as diferenças)", L"Servidor \x2192 cliente (todas las diferencias)", L"Server \x2192 client (mọi khác biệt)");
	ZuiMenuTr(CMD_TODAS_C2S, L"Client \x2192 server (all differences)", L"Cliente \x2192 servidor (todas as diferenças)", L"Cliente \x2192 servidor (todas las diferencias)", L"Client \x2192 server (mọi khác biệt)");
	ZuiMenuTr(CMD_NOME_S2C, L"Copy &name server \x2192 client (selection)", L"Copiar o &nome servidor \x2192 cliente (seleção)", L"Copiar el &nombre servidor \x2192 cliente (selección)", L"Chép &tên server \x2192 client (đang chọn)");
	ZuiMenuTr(CMD_NOME_C2S, L"Copy na&me client \x2192 server (selection)", L"Copiar o no&me cliente \x2192 servidor (seleção)", L"Copiar el no&mbre cliente \x2192 servidor (selección)", L"Chép tê&n client \x2192 server (đang chọn)");
	ZuiMenuTr(CMD_SOBRE, L"&About...", L"&Sobre...", L"&Acerca de...", L"&Giới thiệu...");
}

LRESULT CALLBACK ProcJanela(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
	LRESULT r;
	if (ZuiHandleMessage(g_zui, h, msg, wp, lp, &r))
		return r;
	switch (msg)
	{
	case WM_COMMAND:
	{
		const UINT id = LOWORD(wp);
		if (lp)
		{
			ControleMudou((int)id, HIWORD(wp), reinterpret_cast<HWND>(lp));
			return 0;
		}
		if (id >= CMD_TELA && id < CMD_TELA + g_docs.size())
		{
			EntraTela((int)(id - CMD_TELA));
			return 0;
		}
		switch (id)
		{
		case CMD_SALVAR: Salva(D()); return 0;
		case CMD_SALVAR_TUDO:
			for (auto& d : g_docs)
				Salva(d.get(), true);
			return 0;
		case CMD_RECARREGAR:
			if (ResolvePendentes())
				Carrega();
			return 0;
		case CMD_PASTA_SERVIDOR: TrocaPasta(false); return 0;
		case CMD_PASTA_CLIENTE: TrocaPasta(true); return 0;
		case CMD_PASTA_BACKUP:
		{
			const std::wstring p = PastaDoPrograma() + L"\\backup";
			CreateDirectoryW(p.c_str(), nullptr);
			ShellExecuteW(h, nullptr, p.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
			return 0;
		}
		case CMD_SAIR: PostMessageW(h, WM_CLOSE, 0, 0); return 0;
		case CMD_DESFAZER: Desfaz(); return 0;
		case CMD_COPIAR: CopiaLinha(); return 0;
		case CMD_COLAR: ColaLinha(); return 0;
		case CMD_DUPLICAR: Duplica(); return 0;
		case CMD_APAGAR: Apaga(); return 0;
		case CMD_BUSCAR: SetFocus(g_busca); SendMessageW(g_busca, EM_SETSEL, 0, -1); return 0;
		case CMD_S2C: Copia(true, false, false); return 0;
		case CMD_C2S: Copia(false, false, false); return 0;
		case CMD_TODAS_S2C: Copia(true, false, true); return 0;
		case CMD_TODAS_C2S: Copia(false, false, true); return 0;
		case CMD_NOME_S2C: Copia(true, true, false); return 0;
		case CMD_NOME_C2S: Copia(false, true, false); return 0;
		case CMD_SOBRE: Sobre(); return 0;
		case CMD_CP_1252: TrocaCp(1252); return 0;
		case CMD_CP_949: TrocaCp(949); return 0;
		case CMD_CP_936: TrocaCp(936); return 0;
		case CMD_CP_1258: TrocaCp(1258); return 0;
		case CMD_CP_1251: TrocaCp(1251); return 0;
		case CMD_CP_874: TrocaCp(874); return 0;
		case CMD_CPS_949: TrocaCp(949, true); return 0;
		case CMD_CPS_936: TrocaCp(936, true); return 0;
		case CMD_CPS_1252: TrocaCp(1252, true); return 0;
		case CMD_MODO3D: TrocaModo3D(!(g_modo3d && render::Ativo())); return 0;
		}
		break;
	}
	case WM_INITMENUPOPUP:
	{
		HMENU m = reinterpret_cast<HMENU>(wp);
		const UINT cps[] = { 1252, 949, 936, 1258, 1251, 874 };
		for (int i = 0; i < 6; ++i)
			CheckMenuItem(m, CMD_CP_1252 + i, MF_BYCOMMAND | (cps[i] == g_cp ? MF_CHECKED : MF_UNCHECKED));
		const UINT cpss[] = { 949, 936, 1252 };
		for (int i = 0; i < 3; ++i)
			CheckMenuItem(m, CMD_CPS_949 + i, MF_BYCOMMAND | (cpss[i] == g_cpS ? MF_CHECKED : MF_UNCHECKED));
		CheckMenuItem(m, CMD_MODO3D, MF_BYCOMMAND | (g_modo3d && render::Ativo() ? MF_CHECKED : MF_UNCHECKED));
		return 0;
	}
	case WM_TIMER:
		if (wp == TIMER_BUSCA)
		{
			KillTimer(h, wp);
			Filtra();
			return 0;
		}
		break;
	case WM_DROPFILES:
	{
		HDROP dr = reinterpret_cast<HDROP>(wp);
		const UINT n = DragQueryFileW(dr, 0xFFFFFFFF, nullptr, 0);
		std::vector<std::wstring> arqs;
		for (UINT i = 0; i < n; ++i)
		{
			wchar_t buf[MAX_PATH * 2];
			if (DragQueryFileW(dr, i, buf, ARRAYSIZE(buf)))
				arqs.push_back(buf);
		}
		DragFinish(dr);
		SetForegroundWindow(h);
		for (auto& a : arqs)
			SoltaArquivo(a);
		return 0;
	}
	case WM_NCACTIVATE:
		if (!wp && ui::PopupAberto())
			return DefWindowProcW(h, msg, TRUE, lp);
		break;
	case WM_CLOSE:
		if (!ResolvePendentes())
			return 0;
		if (render::Ativo())
		{
			int imagens = 0, desenhadas = 0;
			double ms = 0;
			render::Estatisticas(imagens, ms, desenhadas);
			Log(ZUI_LOG_NORMAL, Fmt(L"3D: %d images drawn in %.0f ms (%d cached).", desenhadas, ms, imagens));
		}
		DestroyWindow(h);
		return 0;
	case WM_DESTROY:
		PostQuitMessage(0);
		return 0;
	}
	return DefWindowProcW(h, msg, wp, lp);
}

} // namespace

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, PWSTR, int mostrar)
{
	int codigo = 0;
	if (teste::Roda(GetCommandLineW(), codigo))
		return codigo;

	g_inst = inst;
	CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
	ZuiTheme t;
	ZuiThemeDefaults(&t);
	t.icon = LoadIconW(inst, MAKEINTRESOURCEW(IDI_APP));
	ZuiSetTheme(&t);

	WNDCLASSEXW wc{};
	wc.cbSize = sizeof(wc);
	wc.lpfnWndProc = ProcJanela;
	wc.hInstance = inst;
	wc.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(IDI_APP));
	wc.hIconSm = static_cast<HICON>(LoadImageW(inst, MAKEINTRESOURCEW(IDI_APP), IMAGE_ICON, 16, 16, 0));
	wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
	wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
	wc.lpszClassName = L"ZoneEmu ZoneTool";
	RegisterClassExW(&wc);

	g_janela = CreateWindowExW(0, wc.lpszClassName, L"ZoneTool", WS_OVERLAPPEDWINDOW,
		CW_USEDEFAULT, CW_USEDEFAULT, 1000, 700, nullptr, MontaMenu(), inst, nullptr);
	if (!g_janela || !ZuiInit(inst))
		return 1;
	RegistraTraducoes();
	ZuiConfig cfg;
	ZuiConfigDefaults(&cfg);
	cfg.initialWidth = 1500;
	cfg.initialHeight = 940;
	cfg.minWidth = 1180;
	cfg.minHeight = 760;
	cfg.collapseBelow = 1240;
	g_zui = ZuiAttach(g_janela, &cfg);
	if (!g_zui)
		return 1;
	ui::Inicia(inst, g_janela);
	ZuiSetLanguageCallback(AoTrocarIdioma, nullptr);
	CriaControles();
	ZuiSetContent(g_zui, ZUI_CONTENT_HOST, 130);
	ZuiSetContentCallback(g_zui, AoMudarArea, nullptr);
	RECT rc;
	if (ZuiGetContentRect(g_zui, &rc))
		g_area = rc;

	Log(ZUI_LOG_NORMAL, L"ZoneTool 1.0");
	AchaPastas();
	Log(g_srv.empty() ? ZUI_LOG_WARNING : ZUI_LOG_NORMAL, L"Data: " + (g_srv.empty() ? std::wstring(Tr(L"not found (File > Server folder)", L"não achada (Arquivo > Pasta do servidor)", L"no encontrada (Archivo > Carpeta del servidor)", L"không thấy (Tệp > Thư mục server)")) : g_srv));
	Log(g_cli.empty() ? ZUI_LOG_WARNING : ZUI_LOG_NORMAL, L"Client\\Data: " + (g_cli.empty() ? std::wstring(Tr(L"not found (File > Client folder)", L"não achada (Arquivo > Pasta do cliente)", L"no encontrada (Archivo > Carpeta del cliente)", L"không thấy (Tệp > Thư mục client)")) : g_cli));
	Carrega();
	Inicia3D();
	DragAcceptFiles(g_janela, TRUE);

	ShowWindow(g_janela, mostrar);
	UpdateWindow(g_janela);
	SetFocus(ui::TabelaLista(g_tabela));

	MSG m;
	while (GetMessageW(&m, nullptr, 0, 0) > 0)
	{
		if (m.message == WM_KEYDOWN && !ui::PopupAberto() && (m.hwnd == g_janela || IsChild(g_janela, m.hwnd)) && IsWindowEnabled(g_janela))
		{
			const bool ctrl = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
			const bool naTabela = m.hwnd == ui::TabelaLista(g_tabela);
			UINT cmd = 0;
			if (m.wParam == VK_F5)
				cmd = CMD_RECARREGAR;
			else if (ctrl && m.wParam == 'S')
				cmd = CMD_SALVAR;
			else if (ctrl && m.wParam == 'F')
				cmd = CMD_BUSCAR;
			else if (naTabela && ctrl && m.wParam == 'Z')
				cmd = CMD_DESFAZER;
			else if (naTabela && ctrl && m.wParam == 'C')
				cmd = CMD_COPIAR;
			else if (naTabela && ctrl && m.wParam == 'V')
				cmd = CMD_COLAR;
			else if (naTabela && ctrl && m.wParam == 'D')
				cmd = CMD_DUPLICAR;
			else if (naTabela && m.wParam == VK_DELETE)
				cmd = CMD_APAGAR;
			if (cmd)
			{
				PostMessageW(g_janela, WM_COMMAND, cmd, 0);
				continue;
			}
		}
		HWND foco = GetFocus();
		if (foco && foco != g_janela && IsChild(g_janela, foco) && !ui::TabelaEditando(g_tabela) && foco != g_texto && IsDialogMessageW(g_janela, &m))
			continue;
		TranslateMessage(&m);
		DispatchMessageW(&m);
	}
	render::Finaliza();
	ui::Finaliza();
	ZuiShutdown();
	CoUninitialize();
	return static_cast<int>(m.wParam);
}
