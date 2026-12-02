// Itens.cpp: the item format, item(Kor).txt and the position rules.
//
// Where each rule came from (GS 0.96.40 source in this repository, gameserver/GameServer/):
//
// Sizes
//   10 bytes per item, 76 items in the inventory (12 equipment + 8x8), 120 in the chest (8x15),
//   blobs of 760 and 1200 bytes: Include/define.h:72-91 (MAX_DBINVENTORY, MAX_ITEMDBBYTE,
//   MAX_WAREHOUSEDBSIZE, MAX_WAREHOUSEITEMS, MAX_EQUIPMENT, MAX_INVENTORY). Old 7-byte format:
//   define.h:76 (MAX_ITEMDBBYTE_V00). Type = group*32+index, 16 groups of 32: Include/ItemDef.h:5-9.
//   Equipment slots 0..11: ItemDef.h (EQUIPMENT_*). The grid: slot 12+y*8+x is the inventory cell
//   (x,y) (UserInventory.cpp:1035, gObjInventoryRectCheck); in the chest, y*8+x.
//
// The 10 bytes (writing: common/zzzitem.cpp:1388, ItemByteConvert10; reading the inventory:
// Source/user.cpp:832, DbItemSetInByte; the chest: Source/DSProtocol.cpp:914-1010)
//   [0]    low 8 bits of the type
//   [1]    level<<3 (4 bits) | skill<<7 | luck<<2 | low 2 bits of the option
//   [2]    durability
//   [3..6] serial number, from the high byte to the low one
//   [7]    0x80 if the type is above 0xFF | 0x40 if the option is above 3 | excellent (0x3F)
//   [8..9] the GS does not write to an existing item (what was in the buffer stays; in the test
//          database they are 00 00, in DefaultClassType FF FF). The editor keeps what came in and
//          writes 00 00 on a new item.
//   Empty: ten 0xFF when writing (zzzitem.cpp:1395-1399). When reading the inventory, empty is 0xFF
//   in byte 0 with the 0x80 of byte 7 (user.cpp:862); for the chest, just the 0xFF in byte 0
//   (DSProtocol.cpp:947). A type that is not in item(Kor).txt is not loaded (IsItem), and
//   (13,19) of level 0 to 2 is not written (zzzitem.cpp:1396).
//   DbVersion: 1 is the 10-byte format; 0 is the old 7-byte one, with the type as group*16+index
//   (user.cpp:1251-1252, DSProtocol.cpp:925-926, zzzitem.cpp:61-83). The EMU DataServer writes
//   DbVersion=1 on every save (DataServer Source/Sources/DSProtocol.cpp:838, 929, 1004) and reads
//   the whole column as binary (GetAsBinary; NULL becomes all 0xFF). The editor only edits DbVersion 1.
//
// Item(Kor).txt (common/zzzitem.cpp:1647, OpenItemScript; tokenizer in Include/ReadScript.h)
//   Section "group" ... "end"; each line: index, width, height, serial, OptionFlag, MondownFlag,
//   "name", and the group columns (0-5 weapon: level, min damage, max damage, speed, durability,
//   MagicDur, strength, agility; 6 shield: level, defense; 7-9: level, defense, magic def.; 10:
//   level, defense, speed; 11: level, defense, walk; and in 6-11 durability, strength, agility;
//   13: level, durability, 4 resistances; 14: value, level; 12: level, defense, durability,
//   req. level, energy, strength, agility, price; 15: level, req. level, energy, price) and, except
//   in 14, the 4 class columns. A weapon with width 2 or more is two-handed; for weapons the
//   durability is Durability + MagicDur; in group 14 it is 1.
//
// Rules
//   Body slot (m_Part): zzzitem.cpp:436-448 (CItem::Convert).
//   Who goes in which slot, two-handed weapons, arrows (4,7) and bolts (4,15): Source/UserInventory.cpp:1042
//   (gObjIsItemPut). The character requirements (strength, level, map) are not checked here.
//   Maximum durability: zzzitem.cpp:1559 (ItemGetDurability).
//   Level: 4 bits in the database (0..15, user.cpp:879-883); the jewels stop at +9 (UserUseItem.cpp:422) and
//   the Chaos Box takes +9 to +10 and +10 to +11 (ChaosBox.cpp:455-523): the editor allows up to +11
//   in groups 0 to 12 and up to 15 in the others (the transformation ring and boxes use the level as a kind).
//   Option: 3 bits (2 in byte 1 and the 0x40 of byte 7), the Jewel of Life stops at 7
//   (UserUseItem.cpp:460).
//   Excellent: zzzitem.cpp:392-433 (defense in groups 6-11 and rings 13,8-13,9; attack in groups 0-5
//   and pendants 13,12-13,13, magic in the staff and in 13,12; wings 12,3-12,6 use 0x01, 0x02, 0x04 and
//   0x20). Without OptionFlag in item(Kor).txt, the GS zeroes the excellent (zzzitem.cpp:85-86).

#include "Itens.h"

#include <windows.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "zoneui.h"

namespace itens {

namespace {

const wchar_t* Tr(const wchar_t* en, const wchar_t* pt, const wchar_t* es, const wchar_t* vi)
{
	return ZuiTr(en, pt, es, vi);
}

std::wstring DeCp949(const std::string& s)
{
	if (s.empty())
		return L"";
	int n = MultiByteToWideChar(949, 0, s.data(), (int)s.size(), nullptr, 0);
	std::wstring w(n, L'\0');
	MultiByteToWideChar(949, 0, s.data(), (int)s.size(), &w[0], n);
	return w;
}

// The GS tokenizer (Include/ReadScript.h): "//" comment, number, quoted text and name.
class Tokens
{
public:
	enum Tipo { NOME, NUMERO, FIM, OUTRO };
	explicit Tokens(const std::vector<char>& dados) : m_d(dados) {}

	Tipo Proximo()
	{
		m_texto.clear();
		m_numero = 0;
		int ch;
		for (;;)
		{
			ch = Le();
			if (ch < 0)
				return FIM;
			if (ch == '/' && Espia() == '/')
			{
				while (ch >= 0 && ch != '\n')
					ch = Le();
				if (ch < 0)
					return FIM;
				continue;
			}
			if (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n' || ch == '\v' || ch == '\f')
				continue;
			break;
		}
		if ((ch >= '0' && ch <= '9') || ch == '.' || ch == '-')
		{
			std::string num(1, (char)ch);
			while (Espia() >= 0 && (Espia() == '.' || Espia() == '-' || (Espia() >= '0' && Espia() <= '9')))
				num += (char)Le();
			m_numero = atof(num.c_str());
			return NUMERO;
		}
		if (ch == '"')
		{
			while ((ch = Le()) >= 0 && ch != '"')
				m_texto += (char)ch;
			return NOME;
		}
		if ((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z'))
		{
			m_texto += (char)ch;
			while (Espia() >= 0 && (Espia() == '.' || Espia() == '_' || isalnum(Espia())))
				m_texto += (char)Le();
			return NOME;
		}
		return OUTRO;
	}
	int Numero() const { return (int)m_numero; }
	const std::string& Texto() const { return m_texto; }

private:
	int Le() { return m_p < m_d.size() ? (unsigned char)m_d[m_p++] : -1; }
	int Espia() const { return m_p < m_d.size() ? (unsigned char)m_d[m_p] : -1; }

	const std::vector<char>& m_d;
	size_t m_p = 0;
	double m_numero = 0;
	std::string m_texto;
};

} // namespace

bool Catalogo::Carrega(const std::wstring& caminho)
{
	m_attr.assign(kTipos, Atributo());
	m_carregado = false;
	m_caminho.clear();
	FILE* f = nullptr;
	if (_wfopen_s(&f, caminho.c_str(), L"rb") != 0 || !f)
		return false;
	std::vector<char> dados;
	char buf[4096];
	size_t n;
	while ((n = fread(buf, 1, sizeof(buf), f)) > 0)
		dados.insert(dados.end(), buf, buf + n);
	fclose(f);

	Tokens t(dados);
	for (;;)
	{
		Tokens::Tipo k = t.Proximo();
		if (k == Tokens::FIM)
			break;
		if (k != Tokens::NUMERO)
			continue;
		const int grupo = t.Numero();
		for (;;)
		{
			k = t.Proximo();
			if (k == Tokens::FIM)
				break;
			if (k == Tokens::NOME && t.Texto() == "end")
				break;
			const int indice = t.Numero();
			if (grupo < 0 || grupo >= kGrupos || indice < 0 || indice >= kIndices)
				return false;	// file outside the format: better to show nothing wrong
			Atributo& a = m_attr[Tipo(grupo, indice)];
			auto num = [&t]() { t.Proximo(); return t.Numero(); };
			a.largura = num();
			a.altura = num();
			a.serialFlag = num();
			a.optionFlag = num();
			num();	// MondownFlag
			t.Proximo();
			a.nome = DeCp949(t.Texto());
			if (grupo >= 0 && grupo <= 5)
			{
				a.nivelBase = num();
				num(); num(); num();	// min damage, max damage, speed
				const int dur = num();
				const int magicDur = num();
				num(); num();			// strength, agility
				a.durBase = dur + magicDur;
			}
			else if (grupo >= 6 && grupo <= 11)
			{
				a.nivelBase = num();
				num();					// defense (the shield: only this)
				if (grupo != 6)
					num();				// magic defense, speed or walk
				a.durBase = num();
				num(); num();			// strength, agility
			}
			else if (grupo == 13)
			{
				a.nivelBase = num();
				a.durBase = num();
				num(); num(); num(); num();	// resistances
			}
			else if (grupo == 14)
			{
				num();					// value
				a.nivelBase = num();
				a.durBase = 1;
			}
			else if (grupo == 12)
			{
				a.nivelBase = num();
				num();					// defense
				a.durBase = num();
				num(); num(); num(); num(); num();	// req. level, energy, strength, agility, price
			}
			else if (grupo == 15)
			{
				a.nivelBase = num();
				num(); num(); num();	// req. level, energy, price
			}
			if (grupo <= 13 || grupo == 15)
			{
				num(); num(); num(); num();	// classes
			}
			if (a.largura < 1 || a.largura > kColunas || a.altura < 1 || a.altura > kLinhasBau)
			{
				a.largura = 1;
				a.altura = 1;
			}
			a.existe = true;
		}
	}
	m_carregado = true;
	m_caminho = caminho;
	return true;
}

const Atributo& Catalogo::operator[](int tipo) const
{
	static const Atributo vazio;
	if (tipo < 0 || tipo >= kTipos)
		return vazio;
	return m_attr[tipo];
}

std::wstring Catalogo::Nome(int tipo) const
{
	const Atributo& a = (*this)[tipo];
	if (a.existe && !a.nome.empty())
		return a.nome;
	wchar_t buf[32];
	swprintf_s(buf, L"%d/%d", tipo / kIndices, tipo % kIndices);
	return buf;
}

void Catalogo::Tamanho(int tipo, int& largura, int& altura) const
{
	const Atributo& a = (*this)[tipo];
	largura = a.existe ? a.largura : 1;
	altura = a.existe ? a.altura : 1;
}

int Parte(int tipo)
{
	if (tipo >= Tipo(4, 0) && tipo <= Tipo(4, 7)) return EQ_ARMA_ESQUERDA;
	if (tipo >= Tipo(0, 0) && tipo < Tipo(6, 0)) return EQ_ARMA_DIREITA;
	if (tipo >= Tipo(6, 0) && tipo < Tipo(7, 0)) return EQ_ARMA_ESQUERDA;
	if (tipo >= Tipo(7, 0) && tipo < Tipo(8, 0)) return EQ_ELMO;
	if (tipo >= Tipo(8, 0) && tipo < Tipo(9, 0)) return EQ_ARMADURA;
	if (tipo >= Tipo(9, 0) && tipo < Tipo(10, 0)) return EQ_CALCA;
	if (tipo >= Tipo(10, 0) && tipo < Tipo(11, 0)) return EQ_LUVAS;
	if (tipo >= Tipo(11, 0) && tipo < Tipo(12, 0)) return EQ_BOTAS;
	if (tipo >= Tipo(12, 0) && tipo <= Tipo(12, 7)) return EQ_ASA;
	if (tipo >= Tipo(13, 0) && tipo <= Tipo(13, 7)) return EQ_AJUDANTE;
	if (tipo >= Tipo(13, 8) && tipo <= Tipo(13, 11)) return EQ_ANEL_DIREITO;
	if (tipo >= Tipo(13, 12) && tipo < Tipo(14, 0)) return EQ_COLAR;
	return kSemParte;
}

bool DuasMaos(const Catalogo& cat, int tipo)
{
	return tipo >= Tipo(0, 0) && tipo < Tipo(6, 0) && cat[tipo].existe && cat[tipo].largura >= 2;
}

static bool EhFlecha(int tipo)
{
	return tipo == Tipo(4, 7) || tipo == Tipo(4, 15);
}

bool CabeNoEquipamento(const Catalogo& cat, int tipo, int pos, int outraMao)
{
	if (tipo < 0 || pos < 0 || pos >= kEquipamento)
		return false;
	const int parte = Parte(tipo);
	if (parte == kSemParte)
		return false;
	if (parte != pos)
	{
		if (pos == EQ_ARMA_DIREITA || pos == EQ_ARMA_ESQUERDA)
		{
			if (parte != EQ_ARMA_DIREITA && parte != EQ_ARMA_ESQUERDA)
				return false;
		}
		else if (pos == EQ_ANEL_ESQUERDO)
		{
			if (parte != EQ_ANEL_DIREITO)
				return false;
		}
		else
			return false;
	}
	// Two-handed: the other hand can only hold an arrow or bolt; and with two hands on the right, the left
	// only accepts an arrow or bolt.
	if (pos == EQ_ARMA_DIREITA || pos == EQ_ARMA_ESQUERDA)
	{
		if (outraMao >= 0)
		{
			if (DuasMaos(cat, tipo) && !EhFlecha(outraMao))
				return false;
			if (DuasMaos(cat, outraMao) && !EhFlecha(tipo))
				return false;
		}
	}
	return true;
}

int DurabilidadeMax(const Catalogo& cat, int tipo, int nivel, bool excellent)
{
	if (tipo == Tipo(13, 16) || tipo == Tipo(13, 17) || tipo == Tipo(14, 21))
		return 0x80;
	const int base = cat[tipo].durBase;
	int dur;
	if (nivel < 5)
		dur = base + nivel;
	else if (nivel == 10)
		dur = base + 17;
	else if (nivel == 11)
		dur = base + 21;
	else
		dur = base - 4 + nivel * 2;
	if ((tipo < Tipo(12, 3) || tipo > Tipo(12, 6)) && excellent)
		dur += 15;
	if (dur < 0)
		dur = 0;
	return dur > 255 ? 255 : dur;
}

int NivelMax(int tipo)
{
	return (tipo >= 0 && tipo < Tipo(13, 0)) ? kNivelMaxEquip : kNivelMaxBanco;
}

int TipoExcellent(int tipo)
{
	if (tipo >= Tipo(12, 3) && tipo <= Tipo(12, 6)) return 4;
	if ((tipo >= Tipo(6, 0) && tipo < Tipo(12, 0)) || tipo == Tipo(13, 8) || tipo == Tipo(13, 9)) return 1;
	if ((tipo >= Tipo(5, 0) && tipo < Tipo(6, 0)) || tipo == Tipo(13, 12)) return 3;
	if ((tipo >= Tipo(0, 0) && tipo < Tipo(5, 0)) || tipo == Tipo(13, 13)) return 2;
	return 0;
}

Item Decodifica(const uint8_t* b, bool bau)
{
	Item it;
	const bool vazio = bau ? (b[0] == 0xFF) : (b[0] == 0xFF && (b[7] & 0x80) == 0x80);
	if (vazio)
		return it;
	it.tipo = b[0] + ((b[7] & 0x80) ? 256 : 0);
	it.nivel = (b[1] >> 3) & 0x0F;
	it.skill = (b[1] >> 7) != 0;
	it.sorte = ((b[1] >> 2) & 1) != 0;
	it.opcao = (b[1] & 0x03) | ((b[7] & 0x40) >> 4);
	it.dur = b[2];
	it.serial = ((uint32_t)b[3] << 24) | ((uint32_t)b[4] << 16) | ((uint32_t)b[5] << 8) | b[6];
	it.exc = b[7] & 0x3F;
	it.extra[0] = b[8];
	it.extra[1] = b[9];
	return it;
}

void Codifica(const Item& it, uint8_t* b)
{
	if (it.Vazio())
	{
		memset(b, 0xFF, kBytesItem);
		return;
	}
	b[0] = (uint8_t)(it.tipo & 0xFF);
	b[1] = (uint8_t)(((it.nivel & 0x0F) << 3) | (it.skill ? 0x80 : 0) | (it.sorte ? 0x04 : 0) | (it.opcao & 0x03));
	b[2] = (uint8_t)it.dur;
	b[3] = (uint8_t)(it.serial >> 24);
	b[4] = (uint8_t)(it.serial >> 16);
	b[5] = (uint8_t)(it.serial >> 8);
	b[6] = (uint8_t)it.serial;
	b[7] = (uint8_t)((it.tipo > 0xFF ? 0x80 : 0) | (it.opcao > 3 ? 0x40 : 0) | (it.exc & 0x3F));
	b[8] = it.extra[0];
	b[9] = it.extra[1];
}

Item DecodificaAntigo(const uint8_t* b)
{
	Item it;
	if (b[0] == 0xFF)
		return it;
	it.tipo = (b[0] / 16) * kIndices + (b[0] % 16);	// CItem::Convert with DbVersion 0 (zzzitem.cpp:70-73)
	it.nivel = (b[1] >> 3) & 0x0F;
	it.skill = (b[1] >> 7) != 0;
	it.sorte = ((b[1] >> 2) & 1) != 0;
	it.opcao = b[1] & 0x03;
	it.dur = b[2];
	it.serial = ((uint32_t)b[3] << 24) | ((uint32_t)b[4] << 16) | ((uint32_t)b[5] << 8) | b[6];
	return it;
}

void Grade::Limpa(bool ehBau)
{
	bau = ehBau;
	slots.assign(bau ? kBau : kInventario, Item());
}

bool Grade::Le(const std::vector<uint8_t>& blob, bool ehBau)
{
	Limpa(ehBau);
	const size_t esperado = (size_t)(ehBau ? kBlobBau : kBlobInventario);
	if (blob.size() != esperado)
		return false;
	for (size_t i = 0; i < slots.size(); ++i)
		slots[i] = Decodifica(&blob[i * kBytesItem], bau);
	return true;
}

bool Grade::LeAntigo(const std::vector<uint8_t>& blob, bool ehBau)
{
	Limpa(ehBau);
	if (blob.size() < slots.size() * kBytesItemAntigo)
		return false;
	for (size_t i = 0; i < slots.size(); ++i)
		slots[i] = DecodificaAntigo(&blob[i * kBytesItemAntigo]);
	return true;
}

std::vector<uint8_t> Grade::Blob() const
{
	std::vector<uint8_t> b(slots.size() * kBytesItem);
	for (size_t i = 0; i < slots.size(); ++i)
		Codifica(slots[i], &b[i * kBytesItem]);
	return b;
}

int Grade::Dono(const Catalogo& cat, int x, int y) const
{
	for (int pos = Primeiro(); pos < (int)slots.size(); ++pos)
	{
		const Item& it = slots[pos];
		if (it.Vazio())
			continue;
		int w, h;
		cat.Tamanho(it.tipo, w, h);
		const int ix = X(pos), iy = Y(pos);
		if (x >= ix && x < ix + w && y >= iy && y < iy + h)
			return pos;
	}
	return -1;
}

bool Grade::Cabe(const Catalogo& cat, const Item& it, int pos, int ignora) const
{
	if (!NaGrade(pos))
		return false;
	int w, h;
	cat.Tamanho(it.tipo, w, h);
	const int x0 = X(pos), y0 = Y(pos);
	if (x0 + w > kColunas || y0 + h > Linhas())
		return false;
	for (int y = y0; y < y0 + h; ++y)
		for (int x = x0; x < x0 + w; ++x)
		{
			const int d = Dono(cat, x, y);
			if (d >= 0 && d != ignora)
				return false;
		}
	return true;
}

int Grade::Livre(const Catalogo& cat, const Item& it) const
{
	for (int y = 0; y < Linhas(); ++y)
		for (int x = 0; x < kColunas; ++x)
			if (Cabe(cat, it, Indice(x, y), -1))
				return Indice(x, y);
	return -1;
}

std::wstring Grade::Valida(const Catalogo& cat) const
{
	wchar_t buf[256];
	// Equipment
	if (!bau)
	{
		for (int pos = 0; pos < kEquipamento; ++pos)
		{
			const Item& it = slots[pos];
			if (it.Vazio())
				continue;
			int outra = -1;
			if (pos == EQ_ARMA_DIREITA) outra = slots[EQ_ARMA_ESQUERDA].tipo;
			if (pos == EQ_ARMA_ESQUERDA) outra = slots[EQ_ARMA_DIREITA].tipo;
			if (!CabeNoEquipamento(cat, it.tipo, pos, outra))
			{
				swprintf_s(buf, Tr(L"%s cannot be equipped in slot %d.", L"%s não pode ficar no lugar de equipamento %d.",
					L"%s no puede ir en la ranura de equipo %d.", L"%s không thể trang bị ở ô %d."), cat.Nome(it.tipo).c_str(), pos);
				return buf;
			}
		}
	}
	// Grid: each cell with at most one owner, and every item inside.
	std::vector<int> ocupa((size_t)kColunas * Linhas(), -1);
	for (int pos = Primeiro(); pos < (int)slots.size(); ++pos)
	{
		const Item& it = slots[pos];
		if (it.Vazio())
			continue;
		int w, h;
		cat.Tamanho(it.tipo, w, h);
		const int x0 = X(pos), y0 = Y(pos);
		if (x0 + w > kColunas || y0 + h > Linhas())
		{
			swprintf_s(buf, Tr(L"%s at (%d,%d) does not fit in the grid.", L"%s em (%d,%d) sai da grade.",
				L"%s en (%d,%d) se sale de la cuadrícula.", L"%s tại (%d,%d) vượt khỏi lưới."), cat.Nome(it.tipo).c_str(), x0, y0);
			return buf;
		}
		for (int y = y0; y < y0 + h; ++y)
			for (int x = x0; x < x0 + w; ++x)
			{
				int& c = ocupa[(size_t)y * kColunas + x];
				if (c >= 0)
				{
					swprintf_s(buf, Tr(L"%s and %s overlap at (%d,%d).", L"%s e %s se sobrepõem em (%d,%d).",
						L"%s y %s se superponen en (%d,%d).", L"%s và %s chồng lên nhau tại (%d,%d)."),
						cat.Nome(slots[c].tipo).c_str(), cat.Nome(it.tipo).c_str(), x, y);
					return buf;
				}
				c = pos;
			}
	}
	return L"";
}

} // namespace itens
