// Render.h: the item drawn as in the 0.97d client's inventory (the 3D model in the pose, the
// framing and with the game's level and excellent effect), in an off-screen OpenGL, with a cache.
// The drawing runs on its own thread; the grid asks for the image, draws the simple mode until it
// arrives and receives WM_RENDER_PRONTO when it does. Origin of each part in Render.cpp.

#pragma once

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <set>
#include <string>
#include <vector>

namespace render {

constexpr UINT WM_RENDER_PRONTO = WM_APP + 0x60;

// Cell background as the client paints it (InventoryColor, ZzzInventory.cpp 0x004DDA90):
// 0 white (empty), 1 gray 0.8 (occupied), 2 blue (under the mouse / valid target), 3 red (invalid target).
enum Estado { E_VAZIO = 0, E_OCUPADO = 1, E_SOB = 2, E_INVALIDO = 3 };

struct Chave
{
	int tipo = -1;			// group*32+index; -1: only the background
	int nivel = 0;
	bool exc = false;
	int celulasW = 1, celulasH = 1;	// in the grid (the background is one tile per cell)
	int lugar = -1;			// -1 grid; 0..11 equipment slot (slot background and box)
	int estado = E_OCUPADO;
	int u = 32;				// pixels per 20-unit client cell
	bool ocupado = false;	// grid background (type -1): cell with an item (InventoryBox2) or empty (Item_box)
	bool operator<(const Chave& o) const;
};

// Turns on the 3D drawing with the client's Data folder. false: folder without Item\ or Player\Player.bmd (the error says).
bool Inicia(const std::wstring& pastaData, std::wstring& erro);
void Finaliza();
bool Ativo();
const std::wstring& PastaData();

// The image (32-bit DIB, opaque) or nullptr if it is not ready yet (the request goes into the queue and
// avisar receives WM_RENDER_PRONTO). falhou: this type's model did not load (use the simple mode).
HBITMAP Pega(const Chave& c, HWND avisar, bool* falhou = nullptr);
// Where the item image goes (type >= 0): the box (the cells, or the slot's background) with the drawing
// margin around it and, for the armor, 10 client units up, as in RenderEqiupment3D. The item image
// has premultiplied alpha (AlphaBlend with AC_SRC_ALPHA); the background one (type -1) is opaque.
RECT RetanguloItem(const Chave& k, const RECT& caixa);
// The size in pixels of an equipment slot's box (as in the client: 40x40, 60x40 on the wing,
// 40x60 on weapons and armor, 20x20 on rings and the pendant), at scale u.
SIZE TamanhoLugar(int lugar, int u);
// Position of the slot in the client's layout (RenderEquipmentBox, ZzzInventory.cpp 0x004DDC10), in pixels from
// the corner of the equipment block, at scale u. The block is 160 x 146 client units.
POINT PosicaoLugar(int lugar, int u);

// Messages for the log (once each): model that failed, OpenGL unavailable...
std::vector<std::wstring> Mensagens();
// The two-handed types (TwoHand: width >= 2 on weapons), for the RenderItem3D angle.
void DefineDuasMaos(const std::set<int>& tipos);
// Empties the cache (on a folder change, for example).
void Limpa();
// Counters for the report: images in the cache and total drawing time (ms).
void Estatisticas(int& imagens, double& msTotal, int& desenhadas);

} // namespace render
