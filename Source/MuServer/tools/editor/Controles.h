// Controles.h: the editor controls dressed in the zoneui theme (ZuiGetTheme): panel (card that
// hosts the fields), text field, button, checkbox, selector with search, list (dark ListView),
// the drawn item grid and the modal dialog.
//
// The child controls send WM_COMMAND and WM_NOTIFY to the panel, which forwards them to the main
// window (the owner of all the logic). The panel paints the card background, the frame of each
// field (blue when focused) and the buttons (owner-draw).

#pragma once

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <commctrl.h>

#include <functional>
#include <string>
#include <vector>

#include "Itens.h"

namespace ui {

// Notifications (HIWORD of WM_COMMAND) of the custom controls.
enum : WORD
{
	ZN_MUDOU = 0x5E01,		// selector: the choice changed; grid: an item changed place
	ZN_SELECAO,				// grid: the selected item changed
	ZN_APAGAR,				// grid: Delete on the selected item
	ZN_RENDER,				// grid: images from the 3D drawing have arrived (the owner reads render::Mensagens)
	ZN_ORDENA,				// table: header click (TabelaColunaClicada)
};

struct Fontes
{
	HFONT texto;		// 13 px
	HFONT textoSB;		// 13 px semibold
	HFONT titulo;		// 15 px semibold (panel title)
	HFONT pequeno;		// 11 px
	HFONT mono;			// 12 px
	HFONT coreano;		// 13 px Malgun Gothic (names from item(Kor).txt)
	HFONT coreanoP;		// 11 px Malgun Gothic (name inside the grid)
};

void Inicia(HINSTANCE inst, HWND principal);
void Finaliza();
const Fontes& F();
// Turns on the Windows dark mode in the control (scroll bars, list header).
void Escuro(HWND h, const wchar_t* tema = L"DarkMode_Explorer");

// Panel: card with an optional title. Its children are created with the functions below.
HWND Painel(HWND pai, const wchar_t* titulo = nullptr);
void PainelTitulo(HWND painel, const wchar_t* titulo);
// Warning text in the panel footer (warning color); empty clears it.
void PainelAviso(HWND painel, const std::wstring& texto);

HWND Rotulo(HWND pai, const wchar_t* texto);
// Text field. The frame (painted by the panel) sits 8 px outward in x and 7 in y: position it with
// PoeCampo, which takes the frame rectangle.
HWND Campo(HWND pai, int id, DWORD estiloExtra = 0, int limite = 0);
void PoeCampo(HWND campo, int x, int y, int w, int h = 32);
HWND Botao(HWND pai, int id, const wchar_t* texto, bool primario = false, bool perigo = false);
HWND Marca(HWND pai, int id, const wchar_t* texto);
bool Marcado(HWND marca);
void Marca(HWND marca, bool marcado);

// Selector with search (in place of the COMBOBOX). Items: text and value.
struct Opcao { std::wstring texto; int valor; };
HWND Seletor(HWND pai, int id, HFONT fonte = nullptr);
void SeletorItens(HWND s, const std::vector<Opcao>& itens);
void SeletorValor(HWND s, int valor);	// selects by value (-1 none)
int SeletorValor(HWND s);				// selected value, or -1
bool PopupAberto();
void FechaPopupSeAberto();

// List (ListView in report mode, dark).
HWND Lista(HWND pai, int id);
void ListaColunas(HWND lv, const std::vector<std::pair<std::wstring, int>>& colunas);
// Column painted by the state color (item lParam: 0 normal, 1 ok, 2 warning, 3 error).
void ListaColunaEstado(HWND lv, int coluna);

// Field text
std::wstring Texto(HWND h);
void Texto(HWND h, const std::wstring& s);
long long Numero(HWND h, bool* ok = nullptr);

// Drawn item grid (inventory with the 12 equipment slots, or the 8x15 chest).
using Descreve = std::function<std::wstring(const itens::Item&)>;
HWND Grade(HWND pai, int id);
void GradeDados(HWND g, itens::Grade* grade, const itens::Catalogo* cat, Descreve descreve);
int GradeSelecao(HWND g);				// selected slot (item), or -1
void GradeSelecao(HWND g, int slot);
int GradeAlvo(HWND g);					// last empty slot clicked, or -1
void GradeSomenteLeitura(HWND g, bool sim);
// 3D mode: background and items as in the game (Render.h); false: the simple drawing.
void GradeModo3D(HWND g, bool sim);
// The game's tooltip (in 3D mode). pode: there is a game tooltip for the item; mede: size of the box;
// desenha: paints the box on the DC starting at (x, y).
struct DicaJogo
{
	std::function<bool(const itens::Item&)> pode;
	std::function<SIZE(HDC, const itens::Item&)> mede;
	std::function<void(HDC, int, int, const itens::Item&)> desenha;
};
void GradeDicaJogo(HWND g, const DicaJogo& dj);
// Size the grid wants to fit in (w, h).
SIZE GradeTamanho(HWND g, int w, int h);

// Drawn modal dialog.
struct CampoDlg
{
	std::wstring rotulo;
	std::wstring valor;
	int tipo = 0;			// 0 text, 1 password, 2 checkbox
	bool marcado = false;
	int limite = 0;
};
// Returns the index of the chosen button (Esc or close: cancel). padrao: the Enter button.
int Dialogo(HWND dono, const std::wstring& titulo, const std::wstring& texto, std::vector<CampoDlg>& campos,
	const std::vector<std::wstring>& botoes, int padrao, int cancelar, bool perigo = false);

// Editable table (used by ZoneTool): virtual ListView, cells painted by state, in-cell editing
// (double click, F2 or Enter; Tab goes to the next one; Esc cancels) and a focused column (arrow keys). Sends
// ZN_SELECAO and ZN_ORDENA (header click) to the parent, as WM_COMMAND.
struct FonteTabela
{
	std::function<int()> linhas;
	std::function<std::wstring(int linha, int col)> texto;
	std::function<int(int linha, int col)> estado;		// 0 normal, 1 changed, 2 difference, 3/4 on one side only, 5 no field
	std::function<bool(int linha, int col)> editavel;
	std::function<void(int linha, int col, const std::wstring& valor)> edita;
};
HWND Tabela(HWND pai, int id);
HWND TabelaLista(HWND t);					// the inner ListView (focus, keys)
void TabelaColunas(HWND t, const std::vector<std::pair<std::wstring, int>>& colunas);
void TabelaFonte(HWND t, const FonteTabela& f);
void TabelaAtualiza(HWND t);				// row count and redraw
std::vector<int> TabelaSelecionadas(HWND t);
int TabelaLinha(HWND t);					// the focused row selected, or -1
void TabelaSeleciona(HWND t, int linha);
int TabelaColunaClicada(HWND t);
int TabelaColunaFoco(HWND t);
bool TabelaEditando(HWND t);

} // namespace ui
