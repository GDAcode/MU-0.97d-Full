// Itens.h: the item format in the database (Character.Inventory and warehouse.Items), item(Kor).txt and
// the position rules (grid and equipment). All taken from the GS 0.96.40 source in this repository;
// where each rule came from is at the top of Itens.cpp.

#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace itens {

constexpr int kBytesItem = 10;			// MAX_ITEMDBBYTE (define.h)
constexpr int kBytesItemAntigo = 7;		// MAX_ITEMDBBYTE_V00 (define.h)
constexpr int kEquipamento = 12;		// MAX_EQUIPMENT (define.h)
constexpr int kInventario = 76;			// MAX_INVENTORY (define.h): 12 + 8x8
constexpr int kBau = 120;				// MAX_WAREHOUSEITEMS (define.h): 8x15
constexpr int kBlobInventario = kInventario * kBytesItem;	// 760, MAX_DBINVENTORY
constexpr int kBlobBau = kBau * kBytesItem;					// 1200, MAX_WAREHOUSEDBSIZE
constexpr int kColunas = 8;
constexpr int kLinhasInventario = 8;	// MAX_INVENTORYMAP 8*8
constexpr int kLinhasBau = 15;
constexpr int kGrupos = 16;				// MAX_ITEM_TYPE (ItemDef.h)
constexpr int kIndices = 32;			// MAX_ITEM_INDEX (ItemDef.h)
constexpr int kTipos = kGrupos * kIndices;	// MAX_ITEM
constexpr int kNivelMaxBanco = 15;		// 4 bits in byte 1
constexpr int kNivelMaxEquip = 11;		// the Chaos Box mix goes up to +11
constexpr int kOpcaoMax = 7;			// the Jewel of Life goes up to 7
constexpr int kSemParte = 0xFF;			// m_Part of what is not equipped

// The 12 equipment slots (EQUIPMENT_* in ItemDef.h).
enum Equip
{
	EQ_ARMA_DIREITA = 0, EQ_ARMA_ESQUERDA, EQ_ELMO, EQ_ARMADURA, EQ_CALCA, EQ_LUVAS, EQ_BOTAS,
	EQ_ASA, EQ_AJUDANTE, EQ_COLAR, EQ_ANEL_DIREITO, EQ_ANEL_ESQUERDO,
};

constexpr int Tipo(int grupo, int indice) { return grupo * kIndices + indice; }	// MAKE_ITEMNUM

struct Item
{
	int			tipo = -1;		// group*32+index; -1 = empty
	int			nivel = 0;		// 0..15
	bool		skill = false;
	bool		sorte = false;
	int			opcao = 0;		// 0..7 (+4 per point)
	int			dur = 0;		// 0..255
	uint32_t	serial = 0;
	int			exc = 0;		// 6 excellent bits (0x3F)
	uint8_t		extra[2] = { 0, 0 };	// bytes 8 and 9: the GS does not write them; kept as they came

	bool Vazio() const { return tipo < 0; }
	int Grupo() const { return tipo / kIndices; }
	int Indice() const { return tipo % kIndices; }
};

// One line of item(Kor).txt.
struct Atributo
{
	bool			existe = false;		// HaveItemInfo
	int				largura = 1, altura = 1;
	int				serialFlag = 0;
	int				optionFlag = 0;		// 0: the GS zeroes the excellent on load
	int				nivelBase = 0;		// Level of the column
	int				durBase = 0;		// Durability (+ MagicDurability on weapons)
	std::wstring	nome;				// of CP949
};

class Catalogo
{
public:
	// Reads item(Kor).txt (CP949) like the GS OpenItemScript. false: it did not open.
	bool Carrega(const std::wstring& caminho);
	bool Carregado() const { return m_carregado; }
	const std::wstring& Caminho() const { return m_caminho; }
	const Atributo& operator[](int tipo) const;
	// "name" or, without the file or without the line, "group/index".
	std::wstring Nome(int tipo) const;
	void Tamanho(int tipo, int& largura, int& altura) const;
private:
	std::vector<Atributo> m_attr = std::vector<Atributo>(kTipos);
	bool m_carregado = false;
	std::wstring m_caminho;
};

// Body slot where the item is equipped (m_Part of CItem::Convert); kSemParte if it is not equipped.
int Parte(int tipo);
bool DuasMaos(const Catalogo& cat, int tipo);
// Can the item go to equipment slot pos? (gObjIsItemPut rule, without the character
// requirements). armaDireita/armaEsquerda: the type already in the other hand (-1 empty).
bool CabeNoEquipamento(const Catalogo& cat, int tipo, int pos, int outraMao);
// Maximum durability (ItemGetDurability).
int DurabilidadeMax(const Catalogo& cat, int tipo, int nivel, bool excellent);
int NivelMax(int tipo);
// What the excellent means on this item: 0 none, 1 defense, 2 attack, 3 magic attack, 4 wing.
int TipoExcellent(int tipo);

// A 10-byte record. vazio: true if the slot is empty by the reader's rule (bau: the chest looks
// only at byte 0; the inventory looks at byte 0 and the 0x80 of byte 7).
Item Decodifica(const uint8_t* b, bool bau);
void Codifica(const Item& it, uint8_t* b);
// The old 7-byte record (DbVersion 0), for display only: type as group*16+index, without byte 7.
Item DecodificaAntigo(const uint8_t* b);

// The grid (inventory or chest) in memory, with the position of each item.
struct Grade
{
	bool			bau = false;
	std::vector<Item>	slots;		// kInventario or kBau

	int Linhas() const { return bau ? kLinhasBau : kLinhasInventario; }
	int Primeiro() const { return bau ? 0 : kEquipamento; }	// index of cell (0,0)
	int Indice(int x, int y) const { return Primeiro() + y * kColunas + x; }
	bool NaGrade(int pos) const { return pos >= Primeiro() && pos < (int)slots.size(); }
	int X(int pos) const { return (pos - Primeiro()) % kColunas; }
	int Y(int pos) const { return (pos - Primeiro()) / kColunas; }

	void Limpa(bool ehBau);
	// Reads the column blob; false if the size is not the column's.
	bool Le(const std::vector<uint8_t>& blob, bool ehBau);
	// Reads the old 7-byte format (for display only).
	bool LeAntigo(const std::vector<uint8_t>& blob, bool ehBau);
	std::vector<uint8_t> Blob() const;
	// The slot (in the grid) that contains cell (x,y), or -1.
	int Dono(const Catalogo& cat, int x, int y) const;
	// Does item it fit with its corner at pos (ignoring the item in ignora)?
	bool Cabe(const Catalogo& cat, const Item& it, int pos, int ignora) const;
	// First free place in the grid (top to bottom, left to right), or -1.
	int Livre(const Catalogo& cat, const Item& it) const;
	// Checks everything (overlap, outside the grid, wrong equipment). Empty: all fine.
	std::wstring Valida(const Catalogo& cat) const;
};

} // namespace itens
