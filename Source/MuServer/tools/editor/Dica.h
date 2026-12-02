// Dica.h: the item tooltip of the 0.97d client (the box that appears with the mouse over the item),
// ported from the client's reconstructed source (_publico_97d/Source/Client/Main/src). It reads the client's
// .bmd files (Text.bmd, Item.bmd, Skill.bmd and NpcName(Chs).txt), builds the lines like
// BuildItemTooltipLines (ZzzInventory.cpp, 0x004BFE70) and draws like RenderTipTextList
// (ZzzInterface.cpp, 0x004BDC90). Where each part came from is at the top of Dica.cpp.
// The texts do not come from Text.bmd (the repack's client is in Spanish): they are the editor's, in the
// interface language (ZuiTr), with the same format and meaning as each GlobalText the tooltip uses.

#pragma once

#include <windows.h>

#include <functional>
#include <string>
#include <vector>

#include "Itens.h"

namespace dica {

// The character the tooltip compares requirements and classes against. tem = false (the chest, with no
// character): every requirement comes out as met and every class as able to use it.
struct Personagem
{
	bool	tem = false;
	int		classe = 0;		// Class from the database: 0, 1, 16, 17, 32, 33, 48 (base class << 4 | evolution)
	int		nivel = 0, forca = 0, agilidade = 0, energia = 0;
};

// One line of the box, with the color already resolved the way RenderTipTextList paints it.
struct Linha
{
	std::wstring	texto;
	COLORREF		cor = RGB(255, 255, 255);
	bool			negrito = false;
	bool			meia = false;	// "\n" line: only advances half a height, no text
	bool			tarja = false;	// color 5: the text goes over the dark-red band (0xA0,0,0)
};

// Reads Local\Text.bmd, Local\Item.bmd, Local\Skill.bmd and Local\NpcName(Chs).txt from pastaData (the
// client's Data folder, e.g. ...\Client\Data). false: the error says what (NpcName is optional).
bool CarregaCliente(const std::wstring& pastaData, std::wstring& erro);
bool Carregado();

// The item name on the name line (the editor passes the server's item(Kor).txt one). Without a defined
// function (or with an empty one), the client's Item.bmd Name comes out.
void DefineNomeItem(std::function<std::wstring(int tipo)> f);

// The item tooltip lines (closed shop, no price). Empty if not loaded or the item is empty.
std::vector<Linha> Monta(const itens::Item& it, const Personagem& pers);

// Size of the box in pixels, with the 1-pixel frame (client font at 800x600, 1:1 scale).
SIZE Mede(HDC dc, const std::vector<Linha>& linhas);

// Draws the box with the top-left corner (of the frame) at (x, y): opaque black frame, black background
// with alpha 0.8 blended over what is already on the DC, and the centered lines.
void Desenha(HDC dc, int x, int y, const std::vector<Linha>& linhas);

} // namespace dica
