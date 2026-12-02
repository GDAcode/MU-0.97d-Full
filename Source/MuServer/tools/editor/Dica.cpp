// Dica.cpp: the item tooltip of the 0.97d client, ported from the client's reconstructed source
// (_publico_97d/Source/Client/Main/src, read only). The addresses are those of the 0.97d main.exe that the
// source cites in each function.
//
// Where each part came from
//   Reading the data (ZzzInfomation.cpp)
//     LoadGlobalText 0x004775E0: Text.bmd = 1000 records of 300 bytes (MAX_GLOBAL_TEXT and
//       MAX_GLOBAL_TEXT_STRING in _define.h), the whole file passed through BmdXorDecrypt3.
//     BmdXorDecrypt3 0x004776C0: XOR with the 3-byte key {FC CF AB} (bBuxCode 0x00554BD8), index i % 3.
//     OpenSkillScript 0x00478A00: Skill.bmd = 64 x 0x28 + checksum (GenerateCheckSum2, key 0x5A18),
//       each record decrypted on its own.
//     LoadItemBmd 0x004794D0: Item.bmd = 512 x 0x40 + checksum (key 0xE2F1), each record decrypted
//       on its own. The checksum comparison is INVERTED in the original (JNZ at 0x00479578): equal
//       is an error, different loads. Ported that way.
//     GenerateCheckSum2: ZzzInfomation.h (inline in the readers; OpenSkillScript 0x00478A66, LoadItemBmd
//       0x00479536).
//     LoadNpcNameTable 0x0047AED0 (read by ZzzOpenData.cpp:3693 as Data\Local\NpcName(Chs).txt; the
//       binary is the Chinese build, Winmain.h SELECTED_LANGUAGE) with the GetToken of ReadScript.h
//       (copy at 0x00477FA0). Only the transformation ring (13,10) uses it.
//     Layouts: ITEM_ATTRIBUTE (0x40) and ITEM (0x44) in structs.h; MONSTER_SCRIPT (0x36) in structs.h.
//   Building the ITEM (ZzzInfomation.cpp)
//     ItemBuildStats 0x004796A0 (ItemConvert of the 5.2): damage, defense, block, requirements, list of
//       Special / SpecialValue. The routines of the stub area that it calls (StubSpider.cpp):
//       IsWingExtended 0x08B69CF0, IsWingItem_384 0x08B69D50, IsWingItem_387 0x08B69DA0,
//       WingSpecial41 / 3C / 3D 0x08B69F20 / 0x08B69F39 / 0x08B69F55, IsWingGroupHead 0x08B69F7E,
//       IsWingGroupA..D 0x08B69FD0 / FE0 / FF0 / 0x08B6A002.
//     GetSkillInformation 0x0047C490: the skill's mana (WORD +0x22) in Skill.bmd.
//     The packet bytes that the client passes to ItemBuildStats (Item[1], Item[3]) and Option1 = Item[3]:
//       InsertItemIntoInterface (ZzzInventory.cpp:3567-3571). Here they come out of itens::Item the way
//       Codifica in Itens.cpp builds bytes 1 and 7 of the database (the same ones as in the packet).
//   Tooltip (ZzzInventory.cpp)
//     BuildItemTooltipLines 0x004BFE70 (RenderItemInfo in the 5.2): the lines, in the order and with the
//       colors of the original; the gotos were kept where the flow is shared.
//     ItemGetMaxDurability 0x004BFE00.
//     IsWingOrBelow390 0x08B6A1FF (StubSpider.cpp): decides nothing (see the durability block).
//   Classes (ZzzInterface.cpp)
//     RenderItemInfo_ClassLines 0x004BE0F0: the "Can / Cannot be used by" lines.
//     The hero's class: Hero->Class = base class | evolution << 3 (WSclient.cpp:5905, from the
//       packet byte); from the database, base class = Class >> 4 and evolution = Class & 7 (user.cpp:990-991
//       of this repository's GS).
//   Drawing (ZzzInterface.cpp and UIControls.cpp)
//     RenderTipTextList 0x004BDC90: cuts at the first empty line, width = longest line + 4, height =
//       (lines "\n" x cy / 2 + others x cy) / 0.9090909, 1-pixel black frame, black background with alpha
//       0.8, colors by TextListColor index (0 and 5 white, 1 blue, 2 red, 3 gold, 4 green,
//       6 pink; another index keeps the previous color), band 0xFF0000A0 (RGBA = A0,00,00) on color 5,
//       line advance x 1.1, text centered (iSort 2) in a box of width - 2.
//     CUIRenderTextAdvance::RenderText 0x0040F7F0 (UIControls.cpp): the centering (iTab =
//       (box width - cx) / 2) and the returned height (cy, cy / 2 on "\n").
//     Font: WinMain (Winmain.cpp:1669-1680) creates g_hFontNormal / g_hFontBold with CreateFont(FontHeight
//       - 1, ..., FW_NORMAL / FW_BOLD, ..., g_dwFontCharSet = DEFAULT_CHARSET, ...,
//       NONANTIALIASED_QUALITY, ..., GlobalText[0]); FontHeight = 13 at 800x600. Here: height 12 px and the
//       same font name (the GlobalText[0] of this Text.bmd is "1.4.5", which is not a font: GDI picks the
//       substitute, as in the client).
//
// What differs from the client, and why
//   - Closed shop and Sell = false: the price block (ItemGetValue) is not ported; the editor has no price.
//   - The memory protection (ProtHash) that the original puts around the reads does not exist here (the
//     client port also reads directly).
//   - The state of the lists starts clean at each Monta: in the client, TextListColor only has the first 20
//     zeroed and TextBold is not zeroed (a line that does not write color/bold inherits from the previous
//     tooltip); here it inherits zero.
//   - Reads outside the original's table return empty text: GlobalText with an index outside the table,
//     DAT_00555018[Durability] with Durability > 9 (in the binary it reads what comes after the block).
//   - The stray call GetSkillInformation(Special[Slot38]) at 0x004C3DF2 (result unused) is not
//     made.
//   - The Text.bmd of this distribution has 299925 bytes (75 fewer than 300000): the client leaves the rest
//     of the buffer uninitialized; here it stays zero.
//   - Texts: the repack's client is in Spanish, and the tooltip no longer uses Text.bmd. Each GlobalText[n]
//     that BuildItemTooltipLines / RenderItemInfo_ClassLines use became T(n), an editor text in
//     EN / PT / ES / VI chosen at the moment by ZuiTr (interface language), with the same format (%d, %s,
//     %%) and the same meaning as Text.bmd (consulted only as a reference). What Text.bmd has empty
//     (16..19, 27, 113, 114, 639) stays empty, so the box is cut where the client cuts it. The same
//     for the skill name of Type 0x18B (NomeSkill, indices 30..45 of Skill.bmd), the monster
//     name of the transformation ring (NomeMonstro, the 6 types of DAT_00555000) and the 10 phrases of
//     DAT_00555018 (Frase1CC; in the binary they are prizes of a Korean event, in CP949). The item name
//     comes from the editor (DefineNomeItem, the server's item(Kor).txt); without it, the Name from
//     Item.bmd in CP1252. The numbers (skill mana, attributes, classes) still come from the client. The
//     lines are built in UTF-16. Only GlobalText[0] (the font name) still comes from Text.bmd.
//   - Scale: the client measures in pixels and divides by g_fScreenRate (virtual screen 640x480); here everything is
//     in pixels, with the 800x600 font (12 px), and the box is not pushed inside the screen.
//   - The Part (Unknown08) of ItemBuildStats and the 0x02 color codes of ParseTextColor are not ported:
//     the tooltip does not use them.

#include "Dica.h"

#include "zoneui.h"

#include <array>
#include <cctype>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <initializer_list>

namespace dica {

namespace {

// ---- Client layouts (structs.h) ----

// ITEM_ATTRIBUTE: a record of Item.bmd, 0x40 bytes. Names from the client's structs.h.
struct ITEM_ATTRIBUTE
{
	char	Name[30];			// +0x00
	BYTE	TwoHand;			// +0x1E
	BYTE	Unknown1F;			// +0x1F base level (divisor of the excellent and base of the requirements)
	BYTE	Width;				// +0x20
	BYTE	Height;				// +0x21
	BYTE	Unknown22;			// +0x22 DamageMin
	BYTE	Unknown23;			// +0x23 DamageMax
	BYTE	Unknown24;			// +0x24 SuccessfulBlocking
	BYTE	Unknown25;			// +0x25 Defense
	BYTE	Unknown26;			// +0x26 MagicDefense
	BYTE	Unknown27;			// +0x27 WeaponSpeed
	BYTE	Unknown28;			// +0x28 WalkSpeed
	BYTE	Durability;			// +0x29
	BYTE	Unknown2A[2];		// +0x2A MagicDurability (staffs)
	WORD	RequireStrength;	// +0x2C
	WORD	RequireDexterity;	// +0x2E
	BYTE	RequireEnergy;		// +0x30
	BYTE	RequireLevel;		// +0x31
	BYTE	Unknown32;			// +0x32
	BYTE	Unknown33;
	DWORD	Unknown34;			// +0x34
	BYTE	Unknown38[1];		// +0x38..+0x3B: class 0..3 (0 = not used, otherwise evolution + 1)
	BYTE	Unknown39;
	BYTE	Unknown3A;
	BYTE	Unknown3B;
	BYTE	Unknown3C[4];		// +0x3C..+0x3F: resistances (ice, poison, lightning, fire)
};
static_assert(offsetof(ITEM_ATTRIBUTE, TwoHand) == 0x1E, "ITEM_ATTRIBUTE");
static_assert(offsetof(ITEM_ATTRIBUTE, Durability) == 0x29, "ITEM_ATTRIBUTE");
static_assert(offsetof(ITEM_ATTRIBUTE, RequireStrength) == 0x2C, "ITEM_ATTRIBUTE");
static_assert(offsetof(ITEM_ATTRIBUTE, RequireLevel) == 0x31, "ITEM_ATTRIBUTE");
static_assert(offsetof(ITEM_ATTRIBUTE, Unknown34) == 0x34, "ITEM_ATTRIBUTE");
static_assert(offsetof(ITEM_ATTRIBUTE, Unknown38) == 0x38, "ITEM_ATTRIBUTE");
static_assert(offsetof(ITEM_ATTRIBUTE, Unknown3C) == 0x3C, "ITEM_ATTRIBUTE");
static_assert(sizeof(ITEM_ATTRIBUTE) == 0x40, "ITEM_ATTRIBUTE");

// ITEM: the built item, 0x44 bytes. Special (+0x25) and SpecialValue (+0x2D) are read and written through
// a byte pointer (Sp / SpV), like the original: with SpecialNum > 8 Special[8] falls on SpecialValue[0].
struct ITEM
{
	short	Type;				// +0x00
	BYTE	Unknown02[2];
	int		Level;				// +0x04 the whole Attribute1 byte (level = (Level >> 3) & 0xF)
	BYTE	Unknown08;
	BYTE	Unknown09;
	BYTE	Unknown0A;			// +0x0A TwoHand
	BYTE	Unknown0B;
	WORD	DamageMin;			// +0x0C
	WORD	DamageMax;			// +0x0E
	BYTE	SuccessfulBlocking;	// +0x10
	BYTE	Unknown11;
	WORD	Defense;			// +0x12
	WORD	MagicDefense;		// +0x14
	BYTE	WeaponSpeed;		// +0x16
	BYTE	Unknown17;
	WORD	WalkSpeed;			// +0x18
	BYTE	Durability;			// +0x1A
	BYTE	Option1;			// +0x1B
	WORD	RequireStrength;	// +0x1C
	WORD	RequireDexterity;	// +0x1E
	WORD	RequireEnergy;		// +0x20
	WORD	RequireLevel;		// +0x22
	BYTE	SpecialNum;			// +0x24
	BYTE	Special[8];			// +0x25
	BYTE	SpecialValue[8];	// +0x2D
	BYTE	Unknown35[3];
	int		Unknown38;			// +0x38
	BYTE	Unknown3C[8];
};
static_assert(offsetof(ITEM, Level) == 0x04, "ITEM");
static_assert(offsetof(ITEM, DamageMin) == 0x0C, "ITEM");
static_assert(offsetof(ITEM, SuccessfulBlocking) == 0x10, "ITEM");
static_assert(offsetof(ITEM, Durability) == 0x1A, "ITEM");
static_assert(offsetof(ITEM, RequireStrength) == 0x1C, "ITEM");
static_assert(offsetof(ITEM, SpecialNum) == 0x24, "ITEM");
static_assert(offsetof(ITEM, Special) == 0x25, "ITEM");
static_assert(offsetof(ITEM, SpecialValue) == 0x2D, "ITEM");
static_assert(sizeof(ITEM) == 0x44, "ITEM");

BYTE* Sp(ITEM* ip) { return reinterpret_cast<BYTE*>(ip) + 0x25; }
BYTE* SpV(ITEM* ip) { return reinterpret_cast<BYTE*>(ip) + 0x2D; }

constexpr int kTextos = 1000;			// MAX_GLOBAL_TEXT
constexpr int kTamTexto = 300;			// MAX_GLOBAL_TEXT_STRING
constexpr int kItens = 512;				// MAX_ITEM
constexpr int kSkills = 64;				// MAX_SKILLS
constexpr int kTamSkill = 0x28;			// SIZE_SKILL_ATTRIBUTE
constexpr int kMonstros = 256;			// MAX_MONSTER
constexpr UINT kCodePage = 1252;		// the code page of this client's texts (see the top)

struct MONSTER_SCRIPT
{
	BYTE	Type = 0;
	char	Name[32] = {};
};

// The character in the client's format (Hero->Class and CharacterAttribute).
struct Heroi
{
	bool	tem = false;
	BYTE	Class = 0;			// base | evolution << 3
	WORD	Strength = 0, Dexterity = 0, Level = 0, Energy = 0;
};

// ---- The loaded data ----

std::vector<std::array<char, kTamTexto + 1>>	g_texto;			// GlobalText (with the zero at the end)
std::vector<ITEM_ATTRIBUTE>						g_item;				// ItemAttribute
std::vector<BYTE>								g_skill;			// SkillAttribute (64 x 0x28)
std::vector<MONSTER_SCRIPT>						g_monstro;			// MonsterScript
bool											g_carregado = false;
HFONT											g_fonteNormal = nullptr;
HFONT											g_fonteNegrito = nullptr;

// DAT_00555000 (the client's globals.cpp, bytes of main.exe at 0x00555000): 6 monster types of the
// transformation ring, indexed by the level without a cap.
const int kTiposAnel[6] = { 2, 7, 14, 8, 9, 41 };

std::function<std::wstring(int)>				g_nomeItem;			// DefineNomeItem

// The raw GlobalText of Text.bmd: only [0] (the font name, Winmain.cpp:1679) still comes from it.
const char* GTcli(int i)
{
	if (i < 0 || i >= (int)g_texto.size())
		return "";
	return g_texto[(size_t)i].data();
}

#define TR(en, pt, es, vi)	ZuiTr(en, pt, es, vi)

// The editor's texts in place of the GlobalText[i] that the tooltip uses, in the interface language (ZuiTr).
// Same format (%d / %s / %%) and same meaning as the client's Text.bmd; the index is the GlobalText one.
// An index that the client has empty stays empty (the empty line cuts the box in RenderTipTextList).
// Outside the table: "" (in the original, GlobalText outside 0..999 reads the neighboring memory).
const wchar_t* T(int i)
{
	switch (i)
	{
	// Classes (16 + class + requirement * 4): 20..23 base, 24..26 evolution; 16..19 and 27 empty.
	case 20: return L"Dark Wizard";
	case 21: return L"Dark Knight";
	case 22: return L"Elf";
	case 23: return L"Magic Gladiator";
	case 24: return L"Soul Master";
	case 25: return L"Blade Knight";
	case 26: return L"Muse Elf";
	case 40: return TR(L"One-handed damage", L"Dano (uma mão)", L"Arma de una mano", L"Sát thương một tay");
	case 41: return TR(L"Two-handed damage", L"Dano (duas mãos)", L"Arma de dos manos", L"Sát thương hai tay");
	case 42: return TR(L"Wizardry damage", L"Dano mágico", L"Ataque mágico", L"Sát thương phép");
	case 48: return TR(L"Ice", L"Gelo", L"Hielo", L"Băng");
	case 49: return TR(L"Poison", L"Veneno", L"Veneno", L"Độc");
	case 50: return TR(L"Lightning", L"Raio", L"Rayo", L"Sét");
	case 51: return TR(L"Fire", L"Fogo", L"Fuego", L"Lửa");
	case 60: return TR(L"Can't be equipped by %s", L"Não pode ser usado por %s", L"No puede ser usado por %s", L"Không thể dùng cho %s");
	case 61: return TR(L"Can be equipped by %s", L"Pode ser usado por %s", L"Puede ser usado por %s", L"Có thể dùng cho %s");
	case 64: return TR(L"Attack speed: %d", L"Velocidade de ataque: %d", L"Velocidad de ataque: %d", L"Tốc độ tấn công: %d");
	case 65: return TR(L"Defense: %d", L"Defesa: %d", L"Defensa: %d", L"Phòng thủ: %d");
	case 66: return TR(L"Magic defense: %d", L"Defesa mágica: %d", L"Resistencia a conjuros: %d", L"Phòng thủ phép: %d");
	case 67: return TR(L"Defense success rate: %d", L"Taxa de defesa: %d", L"Defensa (tasa): %d", L"Tỉ lệ phòng thủ: %d");
	case 68: return TR(L"Walk speed: %d", L"Velocidade de movimento: %d", L"Veloc. de movimiento: %d", L"Tốc độ di chuyển: %d");
	case 69: return TR(L"Number of items: %d", L"Quantidade: %d", L"Número de ítems: %d", L"Số lượng: %d");
	case 70: return TR(L"Life: %d", L"Vida: %d", L"Vida: %d", L"Sinh lực: %d");
	case 71: return TR(L"Durability: %d", L"Durabilidade: %d", L"Durabilidad: %d", L"Độ bền: %d");
	case 72: return TR(L"%s resistance: %d", L"Resistência a %s: %d", L"Resistencia - %s: %d", L"Kháng %s: %d");
	case 73: return TR(L"Strength requirement: %d", L"Força necessária: %d", L"Fuerza requerida: %d", L"Yêu cầu sức mạnh: %d");
	case 74: return TR(L"(%d more needed)", L"(Faltam %d)", L"(Faltan %d)", L"(Thiếu %d)");
	case 75: return TR(L"Agility requirement: %d", L"Agilidade necessária: %d", L"Agilidad requerida: %d", L"Yêu cầu nhanh nhẹn: %d");
	case 76: return TR(L"Level requirement: %d", L"Nível necessário: %d", L"Nivel requerido: %d", L"Yêu cầu cấp độ: %d");
	case 77: return TR(L"Energy requirement: %d", L"Energia necessária: %d", L"Energía requerida: %d", L"Yêu cầu năng lượng: %d");
	case 78: return TR(L"Walk speed increased", L"Velocidade de movimento aumentada", L"Veloc. de movimiento aumentada", L"Tăng tốc độ di chuyển");
	case 79: return TR(L"Wizardry damage increased by %d%%", L"Dano mágico aumentado em %d%%", L"Ataque mágico aumentado en %d%%", L"Sát thương phép tăng %d%%");
	case 80: return TR(L"Skill: Defense (Stamina: %d)", L"Skill: Defesa (Stamina: %d)", L"Skill: Defensa (Stamina: %d)", L"Kỹ năng: Phòng thủ (Thể lực: %d)");
	case 81: return TR(L"Skill: Hacking (Mana: %d)", L"Skill: Hacking (Mana: %d)", L"Skill: Hacking (MP: %d)", L"Kỹ năng: Hacking (MP: %d)");
	case 82: return TR(L"Skill: Stabbing (Mana: %d)", L"Skill: Stabbing (Mana: %d)", L"Skill: Stabbing (MP: %d)", L"Kỹ năng: Stabbing (MP: %d)");
	case 83: return TR(L"Skill: Uppercut (Mana: %d)", L"Skill: Uppercut (Mana: %d)", L"Skill: Uppercut (MP: %d)", L"Kỹ năng: Uppercut (MP: %d)");
	case 84: return TR(L"Skill: Whirl Cut (Mana: %d)", L"Skill: Whirl Cut (Mana: %d)", L"Skill: Whirl Cut (MP: %d)", L"Kỹ năng: Whirl Cut (MP: %d)");
	case 85: return TR(L"Skill: Slash (Mana: %d)", L"Skill: Slash (Mana: %d)", L"Skill: Slash (MP: %d)", L"Kỹ năng: Slash (MP: %d)");
	case 86: return TR(L"Skill: Multiple Shot (Mana: %d)", L"Skill: Multiple Shot (Mana: %d)", L"Skill: Multiple Shooting (MP: %d)", L"Kỹ năng: Multiple Shot (MP: %d)");
	case 87: return TR(L"Luck (success rate of Jewel of Soul +25%%)", L"Sorte (chance da Jewel of Soul +25%%)", L"Luck (+25%% de suerte al utilizar joyas)", L"May mắn (tỉ lệ Jewel of Soul +25%%)");
	case 88: return TR(L"Additional damage +%d%%", L"Dano adicional +%d%%", L"Ataque adicional +%d%%", L"Sát thương cộng thêm +%d%%");
	case 89: return TR(L"Additional wizardry damage +%d", L"Dano mágico adicional +%d", L"Ataque mágico adicional +%d", L"Sát thương phép cộng thêm +%d");
	case 90: return TR(L"Additional defense rate +%d", L"Taxa de defesa adicional +%d", L"Defensa adicional (tasa) +%d", L"Tỉ lệ phòng thủ cộng thêm +%d");
	case 91: return TR(L"Additional defense +%d%%", L"Defesa adicional +%d%%", L"Defensa adicional +%d%%", L"Phòng thủ cộng thêm +%d%%");
	case 92: return TR(L"Automatic HP recovery %d%%", L"Recuperação automática de vida %d%%", L"Rec. automática de vida %d%%", L"Tự hồi sinh lực %d%%");
	case 93: return TR(L"Swim speed increased", L"Velocidade de nado aumentada", L"Veloc. de nado aumentada", L"Tăng tốc độ bơi");
	case 94: return TR(L"Luck (critical damage rate +5%%)", L"Sorte (chance de dano crítico +5%%)", L"Luck (+5%% de suerte en ataque crítico)", L"May mắn (tỉ lệ chí mạng +5%%)");
	case 95: return TR(L"Quantity: [ %d ]", L"Quantidade: [ %d ]", L"Cantidad: [ %d ]", L"Số lượng: [ %d ]");
	case 100:
	case 101: return TR(L"Heart", L"Coração", L"Corazón", L"Trái tim");
	case 102: return TR(L"Jewel", L"Joia", L"Joya", L"Ngọc");
	case 103: return TR(L"- Transformation Ring", L"- Anel de transformação", L"- Anillo de transformación", L"- Nhẫn biến hình");
	case 105: return TR(L"Star of Sacred Birth", L"Estrela do Nascimento Sagrado", L"Estrella del nacimiento sagrado", L"Ngôi sao Giáng sinh");
	case 106: return TR(L"Sack of Magic", L"Saco Mágico", L"Saco mágico", L"Túi phép thuật");
	case 107: return TR(L"Heart of Love", L"Coração do Amor", L"Corazón del amor", L"Trái tim tình yêu");
	case 108: return TR(L"Olive of Love", L"Oliva do Amor", L"Oliva del amor", L"Ô liu tình yêu");
	case 109: return TR(L"Silver Medal", L"Medalha de Prata", L"Medalla de plata", L"Huy chương bạc");
	case 110: return TR(L"Gold Medal", L"Medalha de Ouro", L"Medalla de oro", L"Huy chương vàng");
	case 111: return TR(L"Box of Heaven", L"Caixa do Céu", L"Caja del cielo", L"Hộp thiên đường");
	case 112:
	case 571: return TR(L"Drop it to get items or jewels!", L"Solte no chão para ganhar itens ou joias!", L"¡Déjalo caer y recibirás ítems o joyas!", L"Thả xuống để nhận vật phẩm hoặc ngọc!");
	case 115: return TR(L"Box of Kundun", L"Caixa de Kundun", L"Caja de Kundun", L"Hộp Kundun");
	case 119: return TR(L"Can be used to clear the PK status", L"Pode ser usado para limpar o PK", L"Puede ser usado para limpiar el PK", L"Dùng để xóa trạng thái PK");
	case 166: return TR(L"Strength", L"Força", L"Fuerza", L"Sức mạnh");
	case 167: return TR(L"Agility", L"Agilidade", L"Agilidad", L"Nhanh nhẹn");
	case 168: return TR(L"Energy", L"Energia", L"Energía", L"Năng lượng");
	case 169: return TR(L"Vitality", L"Vitalidade", L"Vitalidad", L"Thể lực");
	case 179: return TR(L"Dark Knight special power", L"Poder especial do Dark Knight", L"Poder especial de Dark Knight", L"Sức mạnh đặc biệt của Dark Knight");
	case 572: return TR(L"Upgrades an item up to +6 (100%%)", L"Melhora o item até +6 (100%%)", L"Se utiliza para subir los ítems hasta +6 (100%%)", L"Nâng cấp vật phẩm đến +6 (100%%)");
	case 573: return TR(L"Upgrades an item to +7, 8, 9 (50%%-80%%)", L"Melhora o item para +7, 8, 9 (50%%-80%%)", L"Se utiliza para subir los ítems hasta +7, 8, 9 (50%%-80%%)", L"Nâng cấp vật phẩm lên +7, 8, 9 (50%%-80%%)");
	case 574: return TR(L"Used in the Chaos Machine", L"Usada na Chaos Machine", L"Se utiliza en la Máquina del Chaos", L"Dùng trong Chaos Machine");
	case 576: return TR(L"Increases damage and wizardry by 30%%", L"Aumenta o dano e a magia em 30%%", L"Aumenta el 30%% los ataques y magias", L"Tăng 30%% sát thương và phép");
	case 577: return TR(L"Increases damage by %d%%", L"Aumenta o dano em %d%%", L"Aumenta %d%% tu ataque", L"Tăng %d%% sát thương");
	case 578: return TR(L"Absorbs 30%% of damage", L"Absorve 30%% do dano", L"Absorbe 30%% del ataque", L"Hấp thụ 30%% sát thương");
	case 579: return TR(L"Speed increased", L"Velocidade aumentada", L"Velocidad aumentada", L"Tăng tốc độ");
	case 619: return TR(L"Use it to summon your pet (/pet)", L"Use para invocar o mascote (/pet)", L"Utilízalas para invocar a tu mascota (/pet)", L"Dùng để triệu hồi thú cưng (/pet)");
	case 620: return L"Excellent";
	case 621: return TR(L"Adds an option to an item (80%%)", L"Aumenta a opção de um item (80%%)", L"Aumenta la opción de un ítem (80%%)", L"Tăng dòng tùy chọn của vật phẩm (80%%)");
	case 622: return TR(L"Increase max HP +4%%", L"Aumento de vida (+4%%)", L"Aumento de vida (+4%%)", L"Tăng sinh lực tối đa +4%%");
	case 623: return TR(L"Increase max Mana +4%%", L"Aumento de mana (+4%%)", L"Aumento de maná (+4%%)", L"Tăng Mana tối đa +4%%");
	case 624: return TR(L"Damage decrease +4%%", L"Redução de dano (+4%%)", L"Disminución de heridas (+4%%)", L"Giảm sát thương +4%%");
	case 625: return TR(L"Reflect damage +5%%", L"Reflexão de dano (+5%%)", L"Reflejo de ataque (+5%%)", L"Phản sát thương +5%%");
	case 626: return TR(L"Defense success rate +10%%", L"Taxa de defesa (+10%%)", L"Éxito al defenderse (+10%%)", L"Tỉ lệ phòng thủ +10%%");
	case 627: return TR(L"Zen drop rate +40%%", L"Zen ao caçar (+40%%)", L"Incremento del drop de zen (+40%%)", L"Tăng Zen rơi ra +40%%");
	case 628: return TR(L"Excellent damage rate +10%%", L"Chance de dano excelente (+10%%)", L"Éxito al atacar (+10%%)", L"Tỉ lệ sát thương hoàn hảo +10%%");
	case 629: return TR(L"Increase damage +level/20", L"Aumento de dano (+nível/20)", L"Aumento de ataque (+nivel/20)", L"Tăng sát thương +cấp/20");
	case 630: return TR(L"Increase damage +2%%", L"Aumento de dano (+2%%)", L"Aumento de ataque (+2%%)", L"Tăng sát thương +2%%");
	case 631: return TR(L"Increase wizardry damage +level/20", L"Aumento de dano mágico (+nível/20)", L"Aumento de ataque mágico (+nivel/20)", L"Tăng sát thương phép +cấp/20");
	case 632: return TR(L"Increase wizardry damage +2%%", L"Aumento de dano mágico (+2%%)", L"Aumento de ataque mágico (+2%%)", L"Tăng sát thương phép +2%%");
	case 633: return TR(L"Increase attack speed +%d", L"Aumento da velocidade de ataque +%d", L"Aumento de velocidad de ataque +%d", L"Tăng tốc độ tấn công +%d");
	case 634: return TR(L"Life after hunting monsters +life/8", L"Vida ao matar monstro (+vida/8)", L"Aumento de vida al matar un mob (+vida/8)", L"Hồi sinh lực khi giết quái +sinh lực/8");
	case 635: return TR(L"Mana after hunting monsters +mana/8", L"Mana ao matar monstro (+mana/8)", L"Aumento de maná al matar un mob (+maná/8)", L"Hồi Mana khi giết quái +Mana/8");
	case 636: return TR(L"Raises the stat by one point", L"Aumenta um ponto no atributo", L"Aumenta un punto los stats", L"Tăng một điểm chỉ số");
	case 637: return TR(L"Used to make Devil Square invitations", L"Usado para criar convites da Devil Square", L"Se utiliza para crear invitaciones a Devil Square", L"Dùng để tạo vé vào Devil Square");
	case 638: return TR(L"Right-click to see when this event starts", L"Clique com o botão direito para ver quando o evento começa", L"Haz clic derecho para averiguar cuándo comenzará este evento", L"Nhấp chuột phải để xem khi nào sự kiện bắt đầu");
	case 730: return TR(L"Quest item", L"Item de quest", L"Ítem de quest", L"Vật phẩm nhiệm vụ");
	case 731: return TR(L"Cannot be stored in the vault", L"Não pode ser guardado no baú", L"No puede ser guardado en el baúl", L"Không thể cất vào kho");
	case 732: return TR(L"Cannot be traded", L"Não pode ser trocado", L"No puede ser intercambiado", L"Không thể giao dịch");
	case 733: return TR(L"Cannot be sold", L"Não pode ser vendido", L"No puede ser vendido", L"Không thể bán");
	case 739: return TR(L"Max HP increased +%d", L"Vida máxima aumentada +%d", L"Máximo de vida aumentado +%d", L"Tăng sinh lực tối đa +%d");
	case 740: return TR(L"HP increased (+%d)", L"Vida aumentada (+%d)", L"Vida aumentada (+%d)", L"Tăng sinh lực (+%d)");
	case 741: return TR(L"Mana increased (+%d)", L"Mana aumentada (+%d)", L"Maná aumentado (+%d)", L"Tăng Mana (+%d)");
	case 742: return TR(L"10%% of damage taken from Mana instead of Life", L"10%% do dano tirado da Mana em vez da Vida", L"10%% de pérdida de maná en vez de vida", L"10%% sát thương trừ vào Mana thay vì sinh lực");
	case 743: return TR(L"+%d of damage transferred to Mana", L"+%d do dano transferido para a Mana", L"+%d del ataque transferido como maná", L"+%d sát thương chuyển thành Mana");
	case 744: return TR(L"%d%% of damage transferred to Mana", L"%d%% do dano transferido para a Mana", L"%d%% del ataque transferido como maná", L"%d%% sát thương chuyển thành Mana");
	case 745: return TR(L"Attack skill (Mana: %d)", L"Skill de ataque (Mana: %d)", L"Skill de ataque (MP: %d)", L"Kỹ năng tấn công (MP: %d)");
	case 746: return TR(L"Evasion increased (10%%)", L"Evasão aumentada (10%%)", L"Evasión aumentada (10%%)", L"Tăng né tránh (10%%)");
	case 748: return TR(L"Used to evolve wings", L"Usado para evoluir asas", L"Se utiliza para evolucionar alas", L"Dùng để tiến hóa cánh");
	case 810: return TR(L"Mithril Stone", L"Pedra de Mithril", L"Piedra de Mithril", L"Đá Mithril");
	case 811: return TR(L"Archangel's Staff", L"Cajado do Arcanjo", L"Bastón del Arcángel", L"Gậy Tổng lãnh thiên thần");
	case 812:
	case 813: return TR(L"Combine them to get prizes!", L"Combine para ganhar prêmios!", L"¡Fusiónalas para obtener premios!", L"Kết hợp để nhận phần thưởng!");
	case 814: return TR(L"Use it to enter the event", L"Use para entrar no evento", L"Úsala para entrar al evento", L"Dùng để vào sự kiện");
	case 815: return TR(L"Give it to the Archangel to complete Blood Castle", L"Entregue ao Arcanjo para completar o Blood Castle", L"Entrégaselo al Arcángel para completar el Blood Castle", L"Giao cho Tổng lãnh thiên thần để hoàn thành Blood Castle");
	case 816: return TR(L"Used to make Blood Castle invitations", L"Usado para criar convites do Blood Castle", L"Se utiliza para crear invitaciones a Blood Castle", L"Dùng để tạo vé vào Blood Castle");
	case 817: return TR(L"Archangel's Crossbow", L"Besta do Arcanjo", L"Ballesta del Arcángel", L"Nỏ Tổng lãnh thiên thần");
	default: return L"";	// 16..19, 27, 113, 114, 639 and the rest: empty in the client's Text.bmd
	}
}

// DAT_00555018 (0x00555018): 10 phrases of 100 bytes in CP949 in the binary (Type 0x1CC level 2), the
// prizes of a Korean event. Translated here; outside 0..9, "" (the original reads past the block).
const wchar_t* Frase1CC(int k)
{
	switch (k)
	{
	case 0: return TR(L"Trip to Hiddink's hometown voucher", L"Vale-viagem à terra natal de Hiddink", L"Vale de viaje a la tierra natal de Hiddink", L"Phiếu du lịch quê hương Hiddink");
	case 1: return TR(L"Pentium 4 computer", L"Computador Pentium 4", L"Computadora Pentium 4", L"Máy tính Pentium 4");
	case 2: return TR(L"Digital camera", L"Câmera digital", L"Cámara digital", L"Máy ảnh kỹ thuật số");
	case 3: return TR(L"Logitech wireless mouse + keyboard set", L"Kit mouse + teclado sem fio Logitech", L"Set de ratón + teclado inalámbrico Logitech", L"Bộ chuột + bàn phím không dây Logitech");
	case 4: return TR(L"256M RAM", L"Memória RAM 256M", L"Memoria RAM 256M", L"RAM 256M");
	case 5: return TR(L"6-month magazine subscription", L"Assinatura de revista por 6 meses", L"Suscripción a revista por 6 meses", L"Phiếu đặt báo 6 tháng");
	case 6: return TR(L"Culture gift voucher (10,000 won)", L"Vale-presente cultural (10.000 wons)", L"Vale de regalo cultural (10.000 wones)", L"Phiếu quà tặng văn hóa (10.000 won)");
	case 7: return TR(L"MU mug", L"Caneca do MU", L"Taza de MU", L"Cốc MU");
	case 8: return TR(L"MU T-shirt", L"Camiseta do MU", L"Camiseta de MU", L"Áo thun MU");
	case 9: return TR(L"MU 10-hour free pass", L"Passe grátis de 10 horas do MU", L"Pase gratuito de 10 horas de MU", L"Vé chơi MU miễn phí 10 giờ");
	default: return L"";
	}
}

// Name of SkillAttribute[30 + level] (Type 0x18B): skills 30..45 of the client's Skill.bmd.
// An index that reads empty stays empty.
const wchar_t* NomeSkill(int idx)
{
	switch (idx)
	{
	case 30: return TR(L"Summon Mob 1", L"Invocar Monstro 1", L"Invocar Monstruo 1", L"Triệu hồi quái 1");
	case 31: return TR(L"Summon Mob 2", L"Invocar Monstro 2", L"Invocar Monstruo 2", L"Triệu hồi quái 2");
	case 32: return TR(L"Summon Mob 3", L"Invocar Monstro 3", L"Invocar Monstruo 3", L"Triệu hồi quái 3");
	case 33: return TR(L"Summon Mob 4", L"Invocar Monstro 4", L"Invocar Monstruo 4", L"Triệu hồi quái 4");
	case 34: return TR(L"Summon Mob 5", L"Invocar Monstro 5", L"Invocar Monstruo 5", L"Triệu hồi quái 5");
	case 35: return TR(L"Summon Mob 6", L"Invocar Monstro 6", L"Invocar Monstruo 6", L"Triệu hồi quái 6");
	case 36: return TR(L"Summon Mob 7", L"Invocar Monstro 7", L"Invocar Monstruo 7", L"Triệu hồi quái 7");
	case 41: return TR(L"Twisting Slash", L"Twisting Slash", L"Twisting Slash", L"Twisting Slash");
	case 42: return TR(L"Hell Blast", L"Hell Blast", L"Hell Blast", L"Hell Blast");
	case 43: return TR(L"Death Stab", L"Death Stab", L"Death Stab", L"Death Stab");
	default: return L"";
	}
}

// Monster name by Type (NpcName), only the 6 types of the transformation ring (DAT_00555000).
// nullptr: type outside the table (uses the file's name).
const wchar_t* NomeMonstro(int tipo)
{
	switch (tipo)
	{
	case 2: return TR(L"Budge Dragon", L"Budge Dragon", L"Budge Dragon", L"Budge Dragon");
	case 7: return TR(L"Giant", L"Gigante", L"Gigante", L"Người khổng lồ");
	case 8: return TR(L"Poison Bull Fighter", L"Poison Bull Fighter", L"Poison Bull Fighter", L"Poison Bull Fighter");
	case 9: return TR(L"Thunder Lich", L"Thunder Lich", L"Thunder Lich", L"Thunder Lich");
	case 14: return TR(L"Skeleton Warrior", L"Guerreiro Esqueleto", L"Guerrero Esqueleto", L"Chiến binh Xương");
	case 41: return TR(L"Death Cow", L"Death Cow", L"Death Cow", L"Death Cow");
	default: return nullptr;
	}
}

#undef TR

std::wstring DoCliente(const std::string& s);

// The item name: the editor's (DefineNomeItem, the server's item(Kor).txt) or, without it, the Name from
// Item.bmd (30 bytes, CP1252).
std::wstring Nome(const ITEM_ATTRIBUTE* p)
{
	const int tipo = (int)(p - g_item.data());
	if (g_nomeItem)
		return g_nomeItem(tipo);
	return DoCliente(std::string(p->Name, strnlen(p->Name, sizeof(p->Name))));
}

std::wstring DoCliente(const std::string& s)
{
	if (s.empty())
		return std::wstring();
	const int n = MultiByteToWideChar(kCodePage, 0, s.data(), (int)s.size(), nullptr, 0);
	std::wstring w((size_t)n, L'\0');
	MultiByteToWideChar(kCodePage, 0, s.data(), (int)s.size(), &w[0], n);
	return w;
}

bool LeArquivo(const std::wstring& caminho, std::vector<BYTE>& dados)
{
	dados.clear();
	FILE* f = nullptr;
	if (_wfopen_s(&f, caminho.c_str(), L"rb") != 0 || f == nullptr)
		return false;
	BYTE buf[65536];
	size_t lidos;
	while ((lidos = fread(buf, 1, sizeof(buf), f)) > 0)
		dados.insert(dados.end(), buf, buf + lidos);
	fclose(f);
	return true;
}

// ---- ZzzInfomation.cpp ----

// @ 0x004776C0 BmdXorDecrypt3: XOR with {FC CF AB}, index i % 3.
void BmdXorDecrypt3(BYTE* Buffer, int Size)
{
	static const BYTE bBuxCode[3] = { 0xFC, 0xCF, 0xAB };	// 0x00554BD8
	for (int i = 0; i < Size; i++)
		Buffer[i] ^= bBuxCode[i % 3];
}

// GenerateCheckSum2 (ZzzInfomation.h; inline in the binary's readers). Over the still-encrypted bytes.
DWORD GenerateCheckSum2(const BYTE* pbyBuffer, DWORD dwSize, WORD wKey)
{
	const DWORD dwKey = (DWORD)wKey;
	DWORD dwResult = dwKey << 9;
	for (DWORD dwChecked = 0; dwChecked <= dwSize - 4; dwChecked += 4)
	{
		DWORD dwTemp;
		memcpy(&dwTemp, pbyBuffer + dwChecked, sizeof(DWORD));
		if ((dwChecked / 4 + wKey) % 2 == 0)
			dwResult ^= dwTemp;
		else
			dwResult += dwTemp;
		if (0 == (dwChecked % 16))
			dwResult ^= ((dwKey + dwResult) >> ((dwChecked / 4) % 8 + 1));
	}
	return dwResult;
}

// @ 0x004775E0 LoadGlobalText: 300000 bytes decrypted at once and copied into 1000 x 300.
bool LoadGlobalText(const std::wstring& caminho, std::wstring& erro)
{
	std::vector<BYTE> dados;
	if (!LeArquivo(caminho, dados))
	{
		erro = caminho + L": arquivo não encontrado.";
		return false;
	}
	const int Size = kTextos * kTamTexto;
	dados.resize((size_t)Size, 0);		// the original does not test the fread; what is missing stays zero here
	BmdXorDecrypt3(dados.data(), Size);
	g_texto.assign((size_t)kTextos, std::array<char, kTamTexto + 1>{});
	for (int i = 0; i < kTextos; i++)
		memcpy(g_texto[(size_t)i].data(), dados.data() + i * kTamTexto, kTamTexto);
	return true;
}

// @ 0x004794D0 LoadItemBmd: 512 x 0x40 + checksum. Inverted comparison of the original (see the top).
bool LoadItemBmd(const std::wstring& caminho, std::wstring& erro)
{
	std::vector<BYTE> dados;
	if (!LeArquivo(caminho, dados))
	{
		erro = caminho + L" - File not exist.";
		return false;
	}
	const int Size = (int)sizeof(ITEM_ATTRIBUTE);
	const size_t total = (size_t)Size * kItens;
	if (dados.size() < total + 4)
		dados.resize(total + 4, 0);
	DWORD dwCheckSum;
	memcpy(&dwCheckSum, dados.data() + total, 4);
	if (dwCheckSum == GenerateCheckSum2(dados.data(), (DWORD)total, 0xE2F1))
	{
		erro = caminho + L" - File corrupted. (o cliente 0.97d recusa o Item.bmd cujo checksum confere)";
		return false;
	}
	g_item.assign((size_t)kItens, ITEM_ATTRIBUTE{});
	BYTE* pSeek = dados.data();
	for (int i = 0; i < kItens; i++)
	{
		BmdXorDecrypt3(pSeek, Size);
		memcpy(&g_item[(size_t)i], pSeek, (size_t)Size);
		pSeek += Size;
	}
	return true;
}

// @ 0x00478A00 OpenSkillScript: 64 x 0x28 + checksum (key 0x5A18).
bool OpenSkillScript(const std::wstring& caminho, std::wstring& erro)
{
	std::vector<BYTE> dados;
	if (!LeArquivo(caminho, dados))
	{
		erro = caminho + L" - File not exist.";
		return false;
	}
	const int Size = kTamSkill;
	const size_t total = (size_t)Size * kSkills;
	if (dados.size() < total + 4)
		dados.resize(total + 4, 0);
	DWORD dwCheckSum;
	memcpy(&dwCheckSum, dados.data() + total, 4);
	if (dwCheckSum != GenerateCheckSum2(dados.data(), (DWORD)total, 0x5A18))
	{
		erro = caminho + L" - File corrupted.";
		return false;
	}
	g_skill.assign(dados.begin(), dados.begin() + (std::ptrdiff_t)total);
	for (int i = 0; i < kSkills; i++)
		BmdXorDecrypt3(g_skill.data() + i * Size, Size);
	return true;
}

// GetToken of ReadScript.h (copy from ZzzInfomation.cpp at 0x00477FA0) over an in-memory buffer.
enum SMDToken { NAME, NUMBER, END, SMD_OUTRO };

struct Leitor
{
	const std::vector<BYTE>*	dados = nullptr;
	size_t						pos = 0;
	float						TokenNumber = 0.f;
	std::string					TokenString;

	int Le() { return pos < dados->size() ? (int)(signed char)(*dados)[pos++] : EOF; }
	void Volta() { if (pos > 0) pos--; }

	SMDToken GetToken()
	{
		int ch;
		TokenString.clear();
		do
		{
			// ch is a char in the original: the 0xFF byte also counts as EOF.
			if ((ch = Le()) == EOF) return END;
			if (ch == '/' && (ch = Le()) == '/')
			{
				while ((ch = Le()) != '\n' && ch != EOF);
				if (ch == EOF) return END;
			}
		} while (isspace((unsigned char)ch));

		std::string temp;
		switch (ch)
		{
		case '0': case '1': case '2': case '3': case '4':
		case '5': case '6': case '7': case '8': case '9':
		case '.': case '-':
			Volta();
			while ((ch = Le()) != EOF && (ch == '.' || isdigit((unsigned char)ch) || ch == '-'))
				temp += (char)ch;
			// As in the original, the character that ended the number is not put back (only the ungetc at the start).
			TokenNumber = (float)atof(temp.c_str());
			return NUMBER;
		case '"':
			while ((ch = Le()) != EOF && ch != '"')
				TokenString += (char)ch;
			return NAME;
		default:
			if (isalpha((unsigned char)ch))
			{
				TokenString += (char)ch;
				while ((ch = Le()) != EOF && (ch == '.' || ch == '_' || isalnum((unsigned char)ch)))
					TokenString += (char)ch;
				if (ch != EOF) Volta();
				return NAME;
			}
			return SMD_OUTRO;
		}
	}
};

// @ 0x0047AED0 LoadNpcNameTable: lines <number> <anything> "<name>" until the end or "end".
void LoadNpcNameTable(const std::wstring& caminho)
{
	g_monstro.assign((size_t)kMonstros, MONSTER_SCRIPT{});
	std::vector<BYTE> dados;
	if (!LeArquivo(caminho, dados))
		return;
	Leitor l;
	l.dados = &dados;
	int EditMonsterNumber = 0;
	while (EditMonsterNumber < kMonstros)	// the original has no limit
	{
		const SMDToken Token = l.GetToken();
		if (Token == END)
			break;
		if (Token == NAME && l.TokenString == "end")
			break;
		MONSTER_SCRIPT& m = g_monstro[(size_t)EditMonsterNumber++];
		m.Type = (BYTE)(int)l.TokenNumber;
		l.GetToken();
		l.GetToken();
		strncpy_s(m.Name, l.TokenString.c_str(), _TRUNCATE);
	}
}

// ---- Stub-area routines (StubSpider.cpp) ----

// @ 0x08B69CF0 IsWingExtended: 0x194..0x19F.
int IsWingExtended(short Type)
{
	if (Type < 0x194) return 0;
	if (Type < 0x1A0) return 1;
	return 0;
}

// @ 0x08B69D50 IsWingItem_384: 0x180..0x186 or IsWingExtended.
int IsWingItem_384(short Type)
{
	if (Type < 0x180) return 0;
	if (Type < 0x187) return 1;
	if (IsWingExtended(Type)) return 1;
	return 0;
}

// @ 0x08B69DA0 IsWingItem_387: 0x183..0x186 or IsWingExtended.
int IsWingItem_387(short Type)
{
	if (Type < 0x183) return 0;
	if (Type < 0x187) return 1;
	if (IsWingExtended(Type)) return 1;
	return 0;
}

// @ 0x08B69F7E IsWingGroupHead and 0x08B69FD0 / FE0 / FF0 / 0x08B6A002 IsWingGroupA..D.
int IsWingGroupHead(short Type) { return (Type == 0x183 || Type == 0x194 || Type == 0x198 || Type == 0x19C) ? 1 : 0; }
int IsWingGroupA(short Type) { return IsWingGroupHead(Type); }
int IsWingGroupB(short Type) { return IsWingGroupHead((short)(Type - 1)); }
int IsWingGroupC(short Type) { return IsWingGroupHead((short)(Type - 2)); }
int IsWingGroupD(short Type) { return IsWingGroupHead((short)(Type - 3)); }

// @ 0x08B69F20 / 0x08B69F39 / 0x08B69F55 WingSpecial41 / 3C / 3D: they do not increment SpecialNum.
void WingSpecial41(ITEM* ip, BYTE Option)
{
	SpV(ip)[ip->SpecialNum] = Option;
	Sp(ip)[ip->SpecialNum] = 0x41;
}
void WingSpecial3C(ITEM* ip, BYTE Option)
{
	SpV(ip)[ip->SpecialNum] = (BYTE)(Option << 2);
	Sp(ip)[ip->SpecialNum] = 0x3C;
}
void WingSpecial3D(ITEM* ip, BYTE Option, BYTE Special)
{
	SpV(ip)[ip->SpecialNum] = (BYTE)(Option << 2);
	Sp(ip)[ip->SpecialNum] = Special;
}

// @ 0x08B6A1FF IsWingOrBelow390: only touches the flags; EAX comes back as it came in. Decides nothing.
void IsWingOrBelow390(int Type)
{
	if (Type > 0x186)
		IsWingItem_384((short)Type);
}

// Appends to Special / SpecialValue (the "ip->Special[ip->SpecialNum++] = x" of the original).
void PoeSpecial(ITEM* ip, BYTE id)
{
	Sp(ip)[ip->SpecialNum] = id;
	ip->SpecialNum = (BYTE)(ip->SpecialNum + 1);
}

// The increments per level: 3 per level up to the 9th, +4 on the 10th and +5 on the following ones.
int BonusNivel(int Level, int PorNivel)
{
	int v = (Level > 9 ? 9 : Level) * PorNivel;
	for (int i = 0; i < Level - 9; i++)
		v += (i == 0) ? 4 : 5;
	return v;
}

// @ 0x004796A0 ItemBuildStats (ItemConvert of the 5.2). HeroLevel = CharacterAttribute->Level (only in the
// SpecialValue of excellents 0x49 / 0x4B). The Part (Unknown08) is not ported.
void ItemBuildStats(ITEM* ip, int Attribute1, int Attribute2, int HeroLevel)
{
	const int Level = ((Attribute1 & 0xFF) >> 3) & 15;
	const int ExcelArg = (Attribute2 & 0xFF) & 63;
	int Excel = ExcelArg;

	ip->Level = Attribute1 & 0xFF;

	if (IsWingItem_387(ip->Type))
		Excel = 0;

	const ITEM_ATTRIBUTE* p = &g_item[(size_t)(unsigned short)ip->Type % kItens];

	ip->Unknown0A = p->TwoHand;
	ip->WeaponSpeed = p->Unknown27;
	ip->DamageMin = p->Unknown22;
	ip->DamageMax = p->Unknown23;
	ip->SuccessfulBlocking = p->Unknown24;
	ip->Defense = p->Unknown25;
	ip->MagicDefense = p->Unknown26;
	ip->WalkSpeed = p->Unknown28;

	if (p->Unknown22 != 0)
	{
		if (Excel > 0 && p->Unknown1F != 0)
			ip->DamageMin = (WORD)(ip->DamageMin + p->Unknown22 * 25 / p->Unknown1F + 5);
		ip->DamageMin = (WORD)(ip->DamageMin + BonusNivel(Level, 3));
	}
	if (p->Unknown23 != 0)
	{
		// The excellent bonus of DamageMax reads Unknown22 (the minimum's base), as in the original.
		if (Excel > 0 && p->Unknown1F != 0)
			ip->DamageMax = (WORD)(ip->DamageMax + p->Unknown22 * 25 / p->Unknown1F + 5);
		ip->DamageMax = (WORD)(ip->DamageMax + BonusNivel(Level, 3));
	}
	if (p->Unknown24 != 0)
	{
		// Added in 8 bits (IMUL DL / ADD DL).
		if (Excel > 0 && p->Unknown1F != 0)
			ip->SuccessfulBlocking = (BYTE)(ip->SuccessfulBlocking + (BYTE)(p->Unknown24 * 25 / p->Unknown1F + 5));
		ip->SuccessfulBlocking = (BYTE)(ip->SuccessfulBlocking + (BYTE)BonusNivel(Level, 3));
	}
	if (p->Unknown25 != 0)
	{
		if (ip->Type >= 0xC0 && ip->Type < 0xE0)
		{
			ip->Defense = (WORD)(ip->Defense + Level);
		}
		else
		{
			if (Excel > 0 && p->Unknown1F != 0)
				ip->Defense = (WORD)(ip->Defense + p->Unknown25 * 12 / p->Unknown1F + p->Unknown1F / 5 + 4);
			ip->Defense = (WORD)(ip->Defense + BonusNivel(Level, IsWingItem_387(ip->Type) ? 2 : 3));
		}
	}
	if (p->Unknown26 != 0)
		ip->MagicDefense = (WORD)(ip->MagicDefense + BonusNivel(Level, 3));

	int Base = p->Unknown1F;
	if (Excel != 0)
		Base += 25;

	ip->RequireStrength = (WORD)(p->RequireStrength != 0 ? 20 + (Base + Level * 3) * p->RequireStrength * 3 / 100 : 0);
	ip->RequireDexterity = (WORD)(p->RequireDexterity != 0 ? 20 + (Base + Level * 3) * p->RequireDexterity * 3 / 100 : 0);

	if (ip->Type == 0x18B)
	{
		switch (Level)
		{
		case 0: ip->RequireEnergy = 30; break;
		case 1: ip->RequireEnergy = 60; break;
		case 2: ip->RequireEnergy = 90; break;
		case 3: ip->RequireEnergy = 130; break;
		case 4: ip->RequireEnergy = 170; break;
		case 5: ip->RequireEnergy = 210; break;
		case 6: ip->RequireEnergy = 300; break;
		default: ip->RequireEnergy = (WORD)Attribute2; break;	// the low WORD of the raw Attribute2
		}
	}
	else if (p->RequireEnergy != 0)
		ip->RequireEnergy = (WORD)(20 + (Base + Level * 3) * p->RequireEnergy * 4 / 10);
	else
		ip->RequireEnergy = 0;

	const int Mult = IsWingItem_387(ip->Type) ? 5 : 4;
	ip->RequireLevel = (WORD)(p->RequireLevel != 0 ? Mult * Level + p->RequireLevel : 0);
	if (ip->Type == 0x1AA)
		ip->RequireLevel = (WORD)((Level > 2) ? 50 : 20);
	if (Excel > 0 && ip->RequireLevel != 0)
		ip->RequireLevel = (WORD)(ip->RequireLevel + 20);

	ip->SpecialNum = 0;

	// Wing options: by the ExcelArg bits (what was NOT zeroed).
	if (IsWingItem_387(ip->Type))
	{
		if (ExcelArg & 0x01)
		{
			SpV(ip)[0] = (BYTE)((Level + 10) * 5);		// [ESI+0x2D] fixed
			PoeSpecial(ip, 0x50);
		}
		if (ExcelArg & 0x02)
		{
			SpV(ip)[ip->SpecialNum] = (BYTE)((Level + 10) * 5);
			PoeSpecial(ip, 0x51);
		}
		if (ExcelArg & 0x04)
		{
			SpV(ip)[ip->SpecialNum] = 3;
			PoeSpecial(ip, 0x52);
		}
		if (ExcelArg & 0x08)
		{
			SpV(ip)[ip->SpecialNum] = 0x32;
			PoeSpecial(ip, 0x53);
		}
		if (ExcelArg & 0x10)
		{
			SpV(ip)[ip->SpecialNum] = 5;
			PoeSpecial(ip, 0x4D);
		}
	}

	const short T = ip->Type;

	// Skills (bit 0x80 of Attribute1), each group behind a byte of the ItemAttribute.
	if (Attribute1 & 0x80)
	{
		if (p->Unknown39 != 0)
		{
			if (T >= 0xC4 && T < 0xE0)
				PoeSpecial(ip, 0x12);
			if (T == 4 || T == 7 || T == 8)
				PoeSpecial(ip, 0x15);
			if (T == 3 || T == 6 || T == 9 || T == 0xB || T == 0x64)	// (T >= 0x61 && T == 0x64) in the original
				PoeSpecial(ip, 0x14);
			if (T == 5 || T == 0xA || T == 0xD || T == 0xE || T == 0x10 || T == 0x60 || (T >= 0x67 && T <= 0x69))
				PoeSpecial(ip, 0x16);
			if (T == 0xC || (T >= 0x22 && T < 0x40) || T == 0x41 || T == 0x43 || T == 0x44)
				PoeSpecial(ip, 0x13);
			if (T == 0xF || T == 0x45 || T == 0x46)
				PoeSpecial(ip, 0x17);
			if (T == 0x11)
				PoeSpecial(ip, 0x14);
		}
		if (p->Unknown3A != 0 && T >= 0x80 && T < 0xA0 && T != 0x87 && T != 0x8F)
		{
			SpV(ip)[ip->SpecialNum] = 6;
			PoeSpecial(ip, 0x18);
		}
		if (p->Unknown3B != 0)
		{
			if (T == 0x12)
				PoeSpecial(ip, 0x17);
		}
		if (T == 0x1A3)
			PoeSpecial(ip, 0x31);
	}

	// Luck (bit 0x04 of Attribute1).
	if (Attribute1 & 0x04)
	{
		if (T >= 0 && T < 0x180 && T != 0x87 && T != 0x8F)
			PoeSpecial(ip, 0x40);
		if (IsWingItem_384(T))
			PoeSpecial(ip, 0x40);
	}

	// Additional option: bits 0..1 of Attribute1 and bit 6 of Attribute2 as bit 2.
	const int Option = (Attribute1 & 0xFF & 3) + (((Attribute2 & 0xFF) >> 6) & 1) * 4;
	if (Option != 0)
	{
		if (T == 0x1A3)
		{
			if (Option & 1)
			{
				SpV(ip)[ip->SpecialNum] = 5;
				PoeSpecial(ip, 0x54);
			}
			if (Option & 2)
			{
				SpV(ip)[ip->SpecialNum] = 0x32;
				PoeSpecial(ip, 0x53);
			}
			if (Option & 4)
			{
				SpV(ip)[ip->SpecialNum] = 5;
				Sp(ip)[ip->SpecialNum] = 0x4D;
				goto IncSpecialNum;		// 0x00479E72: the common INC of 0x0047A016
			}
			goto Excellent;
		}

		if (T >= 0 && T < 0xA0 && T != 0x87 && T != 0x8F)
		{
			SpV(ip)[ip->SpecialNum] = (BYTE)(Option << 2);
			PoeSpecial(ip, 0x3C);
			ip->RequireStrength = (WORD)(ip->RequireStrength + Option * 5);
		}
		if (T >= 0xA0 && T < 0xC0)
		{
			SpV(ip)[ip->SpecialNum] = (BYTE)(Option << 2);
			PoeSpecial(ip, 0x3D);
			ip->RequireStrength = (WORD)(ip->RequireStrength + Option * 5);
		}
		if (T >= 0xC0 && T < 0xE0)
		{
			SpV(ip)[ip->SpecialNum] = (BYTE)(Option * 5);
			PoeSpecial(ip, 0x3E);
			ip->RequireStrength = (WORD)(ip->RequireStrength + Option * 5);
		}
		if (T >= 0xE0 && T < 0x180)
		{
			SpV(ip)[ip->SpecialNum] = (BYTE)(Option << 2);
			PoeSpecial(ip, 0x3F);
			ip->RequireStrength = (WORD)(ip->RequireStrength + Option * 5);
		}
		if (T >= 0x1A8 && T < 0x1C0)
		{
			SpV(ip)[ip->SpecialNum] = (BYTE)Option;
			PoeSpecial(ip, 0x41);
		}

		// 0x00479F8F: wing dispatch (distribution patch). Bit 0x20 is the ExcelArg one.
		if (T == 0x180)
			goto Wing41;
		if (T == 0x181)
			goto Wing3D;
		if (T == 0x182)
			goto Wing3C;
		if (IsWingGroupA(T))
		{
			if (ExcelArg & 0x20) goto Wing41;
			goto Wing3C;
		}
		if (IsWingGroupB(T))
		{
			if (ExcelArg & 0x20) goto Wing41;
			goto Wing3D;
		}
		if (IsWingGroupC(T))
		{
			if (ExcelArg & 0x20) goto Wing3C;
			goto Wing41;
		}
		if (IsWingGroupD(T))
		{
			if (ExcelArg & 0x20) goto Wing3C;
			goto Wing3D;
		}
		goto Excellent;

	Wing41:
		WingSpecial41(ip, (BYTE)Option);		// 0x0047A003
		goto IncSpecialNum;
	Wing3C:
		WingSpecial3C(ip, (BYTE)Option);		// 0x0047A00A
		goto IncSpecialNum;
	Wing3D:
		WingSpecial3D(ip, (BYTE)Option, 0x3D);	// 0x0047A011
	IncSpecialNum:
		ip->SpecialNum = (BYTE)(ip->SpecialNum + 1);	// 0x0047A016
	}

Excellent:
	// Defense excellent: by the bits of the raw Attribute2.
	if ((T >= 0xC0 && T < 0x180) || (T >= 0x1A8 && T <= 0x1A9))
	{
		if (Attribute2 & 0x20) PoeSpecial(ip, 0x42);
		if (Attribute2 & 0x10) PoeSpecial(ip, 0x43);
		if (Attribute2 & 0x08) PoeSpecial(ip, 0x44);
		if (Attribute2 & 0x04) PoeSpecial(ip, 0x45);
		if (Attribute2 & 0x02) PoeSpecial(ip, 0x46);
		if (Attribute2 & 0x01) PoeSpecial(ip, 0x47);
	}
	// Attack excellent.
	if ((T >= 0 && T < 0xC0) || (T >= 0x1AC && T <= 0x1AD))
	{
		if (Attribute2 & 0x20) PoeSpecial(ip, 0x48);
		if ((T >= 0xA0 && T < 0xC0) || T == 0x1AC)
		{
			if (Attribute2 & 0x10)
			{
				SpV(ip)[ip->SpecialNum] = (BYTE)(HeroLevel / 20);
				PoeSpecial(ip, 0x4B);
			}
			if (Attribute2 & 0x08) PoeSpecial(ip, 0x4C);
		}
		else
		{
			if (Attribute2 & 0x10)
			{
				SpV(ip)[ip->SpecialNum] = (BYTE)(HeroLevel / 20);
				PoeSpecial(ip, 0x49);
			}
			if (Attribute2 & 0x08) PoeSpecial(ip, 0x4A);
		}
		if (Attribute2 & 0x04)
		{
			SpV(ip)[ip->SpecialNum] = 7;
			PoeSpecial(ip, 0x4D);
		}
		if (Attribute2 & 0x02) PoeSpecial(ip, 0x4E);
		if (Attribute2 & 0x01) PoeSpecial(ip, 0x4F);
	}
}

// @ 0x0047C490 GetSkillInformation: only the mana (WORD +0x22). No range test in the original; here
// outside 0..63 it returns 0.
void GetSkillMana(int Type, int* piMana)
{
	if (Type < 0 || Type >= kSkills)
	{
		*piMana = 0;
		return;
	}
	const BYTE* pSkill = g_skill.data() + Type * kTamSkill;
	WORD w;
	memcpy(&w, pSkill + 0x22, 2);
	*piMana = w;
}

// ---- The sprintf with the Text.bmd formats ----

// A sprintf argument: number or text.
struct Arg
{
	bool			texto = false;
	long long		n = 0;
	const wchar_t*	s = nullptr;
	Arg(int v) : n(v) {}
	Arg(unsigned v) : n(v) {}
	Arg(const wchar_t* v) : texto(true), s(v) {}
};

// The client's sprintf over the editor's texts (UTF-16), without reading memory needlessly: %d %i %u %x %X %c
// %s %%, with flags, width and precision. A missing argument comes out empty (the original reads the stack).
std::wstring Fmt(const wchar_t* f, std::initializer_list<Arg> args)
{
	std::wstring out;
	auto a = args.begin();
	const wchar_t* c = f;
	while (*c)
	{
		if (*c != L'%')
		{
			out += *c++;
			continue;
		}
		const wchar_t* ini = c++;
		if (*c == L'%')
		{
			out += L'%';
			c++;
			continue;
		}
		bool esq = false, zero = false, mais = false, espaco = false;
		while (*c == L'-' || *c == L'0' || *c == L'+' || *c == L' ' || *c == L'#')
		{
			if (*c == L'-') esq = true;
			else if (*c == L'0') zero = true;
			else if (*c == L'+') mais = true;
			else if (*c == L' ') espaco = true;
			c++;
		}
		int larg = 0;
		while (*c >= L'0' && *c <= L'9')
			larg = larg * 10 + (*c++ - L'0');
		int prec = -1;
		if (*c == L'.')
		{
			c++;
			prec = 0;
			while (*c >= L'0' && *c <= L'9')
				prec = prec * 10 + (*c++ - L'0');
		}
		while (*c == L'h' || *c == L'l' || *c == L'L')
			c++;
		const wchar_t conv = *c;
		if (conv == 0)
		{
			out.append(ini);
			break;
		}
		c++;
		std::wstring campo;
		bool numero = false;
		const bool temArg = (a != args.end());
		const Arg arg = temArg ? *a++ : Arg((const wchar_t*)nullptr);
		switch (conv)
		{
		case L'd': case L'i': case L'u': case L'x': case L'X':
			if (!temArg)
				break;
			if (arg.texto)
			{
				campo = arg.s ? arg.s : L"";
				break;
			}
			numero = true;
			{
				wchar_t buf[32];
				if (conv == L'u')
					swprintf_s(buf, L"%u", (unsigned)arg.n);
				else if (conv == L'x')
					swprintf_s(buf, L"%x", (unsigned)arg.n);
				else if (conv == L'X')
					swprintf_s(buf, L"%X", (unsigned)arg.n);
				else
					swprintf_s(buf, L"%d", (int)arg.n);
				campo = buf;
				if ((conv == L'd' || conv == L'i') && (int)arg.n >= 0)
				{
					if (mais) campo.insert(campo.begin(), L'+');
					else if (espaco) campo.insert(campo.begin(), L' ');
				}
			}
			break;
		case L'c':
			if (temArg && !arg.texto)
				campo = std::wstring(1, (wchar_t)arg.n);
			break;
		case L's':
			if (!temArg)
				break;
			if (arg.texto)
				campo = arg.s ? arg.s : L"";
			else
				campo = std::to_wstring((int)arg.n);
			if (prec >= 0 && (int)campo.size() > prec)
				campo.resize((size_t)prec);
			break;
		default:
			// A conversion the editor does not know: comes out as is, without consuming an argument.
			if (temArg)
				--a;
			campo.assign(ini, c);
			larg = 0;
			break;
		}
		if ((int)campo.size() < larg)
		{
			const size_t falta = (size_t)larg - campo.size();
			if (esq)
				campo.append(falta, L' ');
			else if (zero && numero)
			{
				const size_t sinal = (!campo.empty() && (campo[0] == L'-' || campo[0] == L'+' || campo[0] == L' ')) ? 1 : 0;
				campo.insert(sinal, falta, L'0');
			}
			else
				campo.insert((size_t)0, falta, L' ');
		}
		out += campo;
	}
	return out;
}

// ---- The tooltip lists (TextList / TextListColor / TextBold / TextNum / SkipNum) ----

struct Estado
{
	static constexpr int kMax = 64;		// The client's TextList: 30 lines of 100 (0xBB8); here with slack
	std::wstring	TextList[kMax];
	int			TextListColor[kMax] = {};
	int			TextBold[kMax] = {};
	int			TextNum = 0;
	int			SkipNum = 0;

	static int Lim(int k) { return k < 0 ? 0 : (k >= kMax ? kMax - 1 : k); }
	std::wstring& L(int k) { return TextList[Lim(k)]; }
	int& C(int k) { return TextListColor[Lim(k)]; }
	int& B(int k) { return TextBold[Lim(k)]; }
};

// @ 0x004BFE00 ItemGetMaxDurability.
WORD ItemGetMaxDurability(const ITEM* ip, const ITEM_ATTRIBUTE* p, int Level)
{
	WORD Durability = p->Durability;
	const short Type = ip->Type;
	if (Type >= 0xA0 && Type < 0xC0)
		Durability = p->Unknown2A[0];
	for (int i = 0; i < Level; i++)
	{
		if (i >= 10) Durability = (WORD)(Durability + 4);
		else if (i >= 9) Durability = (WORD)(Durability + 3);
		else if (i >= 4) Durability = (WORD)(Durability + 2);
		else Durability = (WORD)(Durability + 1);
	}
	if (ip->Option1 & 0x3F)
	{
		if (IsWingItem_387(Type) == 0)
			Durability = (WORD)(Durability + 15);
	}
	return Durability;
}

// Does the hero "use" class idx with requirement req? (Hero->Class & 7 == idx and Hero->Class >> 3 >= req).
// Without a character: yes.
bool HeroiUsa(const Heroi& h, int idx, int req)
{
	if (!h.tem)
		return true;
	return (h.Class & 7) == idx && (int)(h.Class >> 3) >= req;
}

// @ 0x004BE0F0 RenderItemInfo_ClassLines (ZzzInterface.cpp). Without a character: the common branch (the
// MG one is only for the MG hero) and everything in color 0.
void RenderItemInfo_ClassLines(Estado& e, const ITEM_ATTRIBUTE* pItem, const Heroi& h)
{
	const BYTE* pRequire = reinterpret_cast<const BYTE*>(pItem) + 0x38;	// RequireClass[0..3]
	int RequireLevel[4] = {};
	int ClassIdx[4] = {};
	int Count = 0;
	int i;
	const wchar_t* pFmt;
	const wchar_t* pArg;
	const BYTE HeroClass = h.Class;
	int& TextNum = e.TextNum;

	// NEG AL / SBB EAX,EAX / AND AL,0xFD / ADD EAX,5
	const int Color = !h.tem ? 0 : ((pRequire[HeroClass & 7] != 0) ? 2 : 5);

	for (i = 0; i < 4; i++)
	{
		if (pRequire[i] != 0)
		{
			ClassIdx[Count] = i;
			RequireLevel[Count] = pRequire[i] - 1;
			Count++;
		}
	}

	e.C(TextNum + 3) = 0;		// 0x004BE149
	e.C(TextNum + 2) = 0;		// 0x004BE150
	if (Count < 1)
		return;

	if (h.tem && (HeroClass & 7) == 3)
	{
		e.L(TextNum) = L"\n";
		TextNum++;
		e.SkipNum++;
		if (pRequire[3] != 0)
		{
			if ((int)(HeroClass >> 3) >= (int)(pRequire[3] - 1))
			{
				e.L(TextNum) = Fmt(T(61), { T(23) });
				e.C(TextNum) = 0;
				e.B(TextNum) = 0;
				TextNum++;
				return;
			}
		}
		e.L(TextNum) = Fmt(T(60), { T(23) });
		e.C(TextNum) = Color;
		e.B(TextNum) = 0;
		TextNum++;
		return;
	}

	if (Count > 3)
		return;

	e.L(TextNum) = L"\n";
	TextNum++;
	e.SkipNum++;

	if (Count == 1)
	{
		e.C(TextNum) = HeroiUsa(h, ClassIdx[0], RequireLevel[0]) ? 0 : Color;
		pFmt = T(61);
		pArg = T(16 + ClassIdx[0] + pRequire[ClassIdx[0]] * 4);
	}
	else if (Count == 2)
	{
		const bool usa = HeroiUsa(h, ClassIdx[0], RequireLevel[0]) || HeroiUsa(h, ClassIdx[1], RequireLevel[1]);
		e.C(TextNum) = usa ? 0 : Color;
		e.L(TextNum) = Fmt(T(61), { T(16 + ClassIdx[0] + pRequire[ClassIdx[0]] * 4) });
		e.B(TextNum) = 0;
		TextNum++;
		e.C(TextNum) = usa ? 0 : Color;
		pFmt = T(61);
		pArg = T(16 + ClassIdx[1] + pRequire[ClassIdx[1]] * 4);
	}
	else
	{
		// Count == 3: the only class that does NOT use it, always with Color.
		for (i = 0; i < 4; i++)
		{
			if (pRequire[i] == 0)
				break;
		}
		if (i >= 4)
			return;
		e.C(TextNum) = Color;
		pFmt = T(60);
		pArg = T(20 + i);
	}

	// Emit (0x004BE455): the shared sprintf.
	e.L(TextNum) = Fmt(pFmt, { pArg });
	e.B(TextNum) = 0;
	TextNum++;
}

// Requirement of strength / agility / level / energy (unsigned WORD): the line in color 0 if the hero
// meets it, otherwise in color 2 and the line "(Faltan %d)". Without a character, it is met.
void LinhaRequisito(Estado& e, const wchar_t* fmt, WORD wRequire, WORD wAttribute, const Heroi& h)
{
	int& TextNum = e.TextNum;
	e.L(TextNum) = Fmt(fmt, { (int)wRequire });
	int n = TextNum;
	if (h.tem && wAttribute < wRequire)		// CMP DX,CX / JNC: unsigned 16 bits
	{
		e.C(n) = 2;
		e.B(n) = 0;
		n = n + 1;
		TextNum = n;
		e.L(n) = Fmt(T(74), { (int)wRequire - (int)wAttribute });
		n = TextNum;
		e.C(n) = 2;
		e.B(n) = 0;
		TextNum = n + 1;
	}
	else
	{
		e.C(n) = 0;
		e.B(n) = 0;
		TextNum = n + 1;
	}
}

// @ 0x004BFE70 BuildItemTooltipLines, with the shop closed (gShopOpen == 0: the price block does not run).
void BuildItemTooltipLines(Estado& e, ITEM* ip, const Heroi& h)
{
	int Color;
	const ITEM_ATTRIBUTE* p;
	int Level;
	short Type;
	BYTE bSpecial;
	const wchar_t* pFmt;
	int Index;
	int i;
	int n;
	int iMana = 0;
	int SkillOut = 0;
	int iA = 0, iB = 0, iC = 0;
	int Slot38 = 0;
	int bShowDurability;
	int MaxDurability;
	int skillId;
	int iRequire;
	int iEnergy;
	int iBonus;
	int& TextNum = e.TextNum;
	int& SkipNum = e.SkipNum;
	BYTE* Special = Sp(ip);
	BYTE* SpecialValue = SpV(ip);

	p = &g_item[(size_t)(unsigned short)ip->Type % kItens];		// 0x004BFE85
	TextNum = 0;
	SkipNum = 0;
	e.L(0) = L"\n";
	TextNum = TextNum + 1;
	SkipNum = SkipNum + 1;
	Type = ip->Type;
	Level = (ip->Level >> 3) & 0xF;

	// ---- name color (Color) ----
	if (Type == 0x1CD || Type == 0x1CE || Type == 0x18F || Type == 0x1D0 || Type == 0x1D6)
		goto L_004BFF94;
	if (Type == 0xAA || Type == 0x13 || Type == 0x92)
		goto L_004BFF8A;
	if (Type == 0x1D1 || Type == 0x1D2 || Type == 0x1D3 || Type == 0x1B0 || Type == 0x1B1)
		goto L_004BFF94;
	bSpecial = ip->SpecialNum;
	if (bSpecial != 0 && (ip->Option1 & 0x3F) != 0)
	{
		Color = 4;
		goto L_004BFF98;
	}
	if (Level >= 7)
		goto L_004BFF94;
	Color = (bSpecial != 0);
	goto L_004BFF98;
L_004BFF8A:
	Color = 6;
	goto L_004BFF98;
L_004BFF94:
	Color = 3;
L_004BFF98:
	// 0x004BFF9A: IsWingItem_387.
	if (IsWingItem_387(Type) != 0)
	{
		if (Level >= 7)
			Color = 3;
		else
			Color = (ip->SpecialNum != 0);
	}
	// The price (0x004BFFEF-0x004C04EC) only comes out with the shop open: the editor considers it closed.

	// ---- item name: format by Type / Level ----
	Type = ip->Type;
	if (Type >= 0x1D7 && Type <= 0x1DA)
	{
		e.L(TextNum) = Nome(p);
		Color = 3;
		goto L_004C0E40;
	}
	if (Type == 0x1CC)
	{
		switch (Level)
		{
		case 0: e.L(TextNum) = Fmt(T(100), {}); break;
		case 1: e.L(TextNum) = Fmt(T(101), {}); break;
		case 2: e.L(TextNum) = Frase1CC(ip->Durability); break;	// 0x004C054B
		default: break;
		}
		goto L_004C0E40;
	}
	if (Type == 0x1CB)
	{
		if ((unsigned int)Level > 0xC)
			goto L_004C0E40;
		switch (Level)		// 0x004C05B1: table 0x004C4340
		{
		case 0: e.L(TextNum) = Nome(p); break;
		case 1: e.L(TextNum) = Fmt(T(105), {}); break;
		case 2: e.L(TextNum) = Fmt(T(106), {}); break;
		case 3: e.L(TextNum) = Fmt(T(107), {}); break;
		case 4: break;		// the table points straight to 0x004C0E40
		case 5: e.L(TextNum) = Fmt(T(109), {}); break;
		case 6: e.L(TextNum) = Fmt(T(110), {}); break;
		case 7: e.L(TextNum) = Fmt(T(111), {}); break;
		default: e.L(TextNum) = Fmt(L"%s +%d", { T(115), Level - 7 }); break;	// 8..12
		}
		goto L_004C0E40;
	}
	if (Type == 0x1AF)
	{
		Color = 3;
		if ((unsigned int)Level > 3)
			goto L_004C0E40;
		switch (Level)		// 0x004C0692: table 0x004C4374
		{
		case 0: e.L(TextNum) = Fmt(L"%s %s", { T(168), Nome(p).c_str() }); break;
		case 1: e.L(TextNum) = Fmt(L"%s %s", { T(169), Nome(p).c_str() }); break;
		case 2: e.L(TextNum) = Fmt(L"%s %s", { T(167), Nome(p).c_str() }); break;
		default: e.L(TextNum) = Fmt(L"%s %s", { T(166), Nome(p).c_str() }); break;
		}
		goto L_004C0E40;
	}
	if (Type == 0x1AE)
	{
		Color = 3;
		e.L(TextNum) = Nome(p);
		goto L_004C0E40;
	}
	if (Type == 0x1D5)
	{
		Color = 3;
		if (Level == 0)
		{
			e.L(TextNum) = Nome(p);
			goto L_004C0E40;
		}
		if (Level != 1)
			goto L_004C0E40;
		e.L(TextNum) = Fmt(T(810), {});
		goto L_004C0E40;
	}
	if (Type == 0x1B3)
	{
		Color = 3;
		switch (Level)
		{
		case 0: e.L(TextNum) = Fmt(T(811), {}); break;
		case 1: e.L(TextNum) = Fmt(T(812), {}); break;
		case 2: e.L(TextNum) = Fmt(T(817), {}); break;
		default: break;
		}
		goto L_004C0E40;
	}
	if (Type == 0x1C9)
	{
		if (Level == 0)
		{
			e.L(TextNum) = Nome(p);
			goto L_004C0E40;
		}
		if (Level != 1)
			goto L_004C0E40;
		e.L(TextNum) = Fmt(T(108), {});
		goto L_004C0E40;
	}
	if (Type == 0x18B)
	{
		// The name comes from SkillAttribute[30 + Level] ((Level * 5 + 0x96) * 8 bytes); here, from the editor's
		// table with the same index.
		e.L(TextNum) = Fmt(L"%s %s", { NomeSkill(30 + Level), T(102) });
		goto L_004C0E40;
	}
	if (Type == 0x1AA)
	{
		// DAT_00555000[Level] without a cap in the original; here outside the 6 it finds no monster.
		Index = Level < 6 ? kTiposAnel[Level] : -1;
		for (i = 0; i < kMonstros; i++)		// 0x004C0D43
		{
			if (Index == (int)g_monstro[(size_t)i].Type)
			{
				// The name is the editor table's for the type (the NpcName one only if the type is not in it).
				const wchar_t* pTr = NomeMonstro(Index);
				const std::wstring nomeArq = DoCliente(g_monstro[(size_t)i].Name);
				e.L(TextNum) = Fmt(L"%s %s", { pTr ? pTr : nomeArq.c_str(), T(103) });
				break;
			}
		}
		goto L_004C0E40;
	}
	// 0x004C0D7E: IsWingItem_387.
	if (IsWingItem_387(Type) != 0)
	{
		if (Level == 0)
			e.L(TextNum) = Nome(p);
		else
			e.L(TextNum) = Fmt(L"%s +%d", { Nome(p).c_str(), Level });
		goto L_004C0E40;
	}
	if ((ip->Option1 & 0x3F) != 0)
	{
		if (Level == 0)
			e.L(TextNum) = Fmt(L"%s %s", { T(620), Nome(p).c_str() });
		else
			e.L(TextNum) = Fmt(L"%s %s +%d", { T(620), Nome(p).c_str(), Level });
		goto L_004C0E40;
	}
	if (Level == 0)
		e.L(TextNum) = Nome(p);
	else
		e.L(TextNum) = Fmt(L"%s +%d", { Nome(p).c_str(), Level });

	// ---- end of the name line (0x004C0E3B / 0x004C0E40) ----
L_004C0E40:
	e.B(TextNum) = 1;
	e.C(TextNum) = Color;
	TextNum = TextNum + 1;
	e.L(TextNum) = L"\n";
	TextNum = TextNum + 1;
	SkipNum = SkipNum + 1;
	if (ip->Type != 0x1B3)
		goto L_004C144C;

	// ---- Type 0x1B3: fixed text block ----
	e.C(TextNum) = 0;
	e.L(TextNum) = Fmt(T(730), {});
	e.B(TextNum) = 0;
	TextNum = TextNum + 1;
	e.C(TextNum) = 5;
	e.L(TextNum) = Fmt(T(815), {});
	e.B(TextNum) = 0;
	TextNum = TextNum + 1;
	e.L(TextNum) = L"\n";		// no color
	e.B(TextNum) = 0;
	TextNum = TextNum + 1;
	switch (Level)		// 0x004C0F3C
	{
	case 0:
		e.L(TextNum) = Fmt(L"%s: %d ~ %d", { T(42), 0x6B, 0x6E });
		e.C(TextNum) = 0;
		e.B(TextNum) = 0;
		TextNum = TextNum + 1;
		iA = 0x14; iB = 0x84; iC = 0x20;
		break;
	case 1:
		e.L(TextNum) = Fmt(L"%s: %d ~ %d", { T(40), 0x6E, 0x78 });
		e.C(TextNum) = 0;
		e.B(TextNum) = 0;
		TextNum = TextNum + 1;
		iA = 0x23; iB = 0x17D; iC = 0x95;
		break;
	case 2:
		e.L(TextNum) = Fmt(L"%s: %d ~ %d", { T(41), 0x78, 0x8C });
		e.C(TextNum) = 0;
		e.B(TextNum) = 0;
		TextNum = TextNum + 1;
		iA = 0x23; iB = 0x8C; iC = 0x15E;
		break;
	default:		// 0x004C1049: [S+0x38] not written (frame garbage in the original; here 0)
		iA = Slot38; iB = Slot38; iC = Slot38;
		break;
	}
	e.L(TextNum) = Fmt(T(64), { iA });
	e.C(TextNum) = 0;
	e.B(TextNum) = 0;
	TextNum = TextNum + 1;
	e.L(TextNum) = Fmt(T(73), { iB });
	e.C(TextNum) = 0;
	e.B(TextNum) = 0;
	TextNum = TextNum + 1;
	e.L(TextNum) = Fmt(T(75), { iC });
	e.C(TextNum) = 0;
	e.B(TextNum) = 0;
	TextNum = TextNum + 1;
	e.L(TextNum) = L"\n";		// no color
	e.B(TextNum) = 0;
	TextNum = TextNum + 1;
	e.L(TextNum) = Fmt(T(87), {});
	e.C(TextNum) = 1;
	e.B(TextNum) = 0;
	TextNum = TextNum + 1;
	e.L(TextNum) = Fmt(T(94), { 0x14 });
	e.C(TextNum) = 1;
	e.B(TextNum) = 0;
	TextNum = TextNum + 1;
	switch (Level)		// 0x004C117B
	{
	case 0: goto L_004C12D5;
	case 1: goto L_004C1249;
	case 2: break;
	default: goto L_004C1373;
	}
	// 0x004C11AC (Level == 2)
	GetSkillMana(0x18, &iMana);
	e.L(TextNum) = Fmt(T(86), { iMana });
	e.C(TextNum) = 1;
	e.B(TextNum) = 0;
	TextNum = TextNum + 1;
	e.L(TextNum) = Fmt(T(629), {});
	e.C(TextNum) = 1;
	e.B(TextNum) = 0;
	TextNum = TextNum + 1;
	pFmt = T(630);
	goto L_004C1352;

L_004C1249:		// Level == 1: the same with Type 0x16 and GlobalText[84]
	GetSkillMana(0x16, &iMana);
	e.L(TextNum) = Fmt(T(84), { iMana });
	e.C(TextNum) = 1;
	e.B(TextNum) = 0;
	TextNum = TextNum + 1;
	e.L(TextNum) = Fmt(T(629), {});
	e.C(TextNum) = 1;
	e.B(TextNum) = 0;
	TextNum = TextNum + 1;
	pFmt = T(630);
	goto L_004C1352;

L_004C12D5:		// Level == 0
	e.L(TextNum) = Fmt(T(79), { 0x35 });
	e.C(TextNum) = 1;
	e.B(TextNum) = 1;
	TextNum = TextNum + 1;
	e.L(TextNum) = Fmt(T(631), {});
	e.C(TextNum) = 1;
	e.B(TextNum) = 0;
	TextNum = TextNum + 1;
	pFmt = T(632);

L_004C1352:		// ONE CALL for the three paths
	e.L(TextNum) = Fmt(pFmt, {});
	e.C(TextNum) = 1;
	e.B(TextNum) = 0;
	TextNum = TextNum + 1;

L_004C1373:
	e.L(TextNum) = Fmt(T(628), {});
	e.C(TextNum) = 1;
	e.B(TextNum) = 0;
	TextNum = TextNum + 1;
	e.L(TextNum) = Fmt(T(633), { 7 });
	e.C(TextNum) = 1;
	e.B(TextNum) = 0;
	TextNum = TextNum + 1;
	e.L(TextNum) = Fmt(T(634), {});
	e.C(TextNum) = 1;
	e.B(TextNum) = 0;
	TextNum = TextNum + 1;
	e.L(TextNum) = Fmt(T(635), {});
	e.C(TextNum) = 1;
	e.B(TextNum) = 0;
	TextNum = TextNum + 1;

L_004C144C:
	Type = ip->Type;
	if (Type >= 0x1D7 && Type <= 0x1DA)
	{
		e.L(TextNum) = Fmt(T(730), {});
		e.C(TextNum) = 0;
		e.B(TextNum) = 0;
		TextNum = TextNum + 1;
		e.L(TextNum) = Fmt(T(731), {});
		e.C(TextNum) = 2;
		e.B(TextNum) = 0;
		TextNum = TextNum + 1;
		e.L(TextNum) = Fmt(T(732), {});
		e.C(TextNum) = 2;
		e.B(TextNum) = 0;
		TextNum = TextNum + 1;
		e.L(TextNum) = Fmt(T(733), {});
		e.C(TextNum) = 2;
		e.B(TextNum) = 0;
		TextNum = TextNum + 1;
	}
	else if (Type == 0x1CC)
	{
		if (Level <= 1)
		{
			e.L(TextNum) = Fmt(T(119), {});
			e.C(TextNum) = 0;
			e.B(TextNum) = 0;
			TextNum = TextNum + 1;
		}
	}

	// L_004C1591
	if (ip->Type == 0x1D3)
	{
		e.L(TextNum) = Fmt(T(638), {});
		e.C(TextNum) = 0;
		e.B(TextNum) = 0;
		TextNum = TextNum + 1;
		e.L(TextNum) = Fmt(T(639), {});
		e.C(TextNum) = 0;
		e.B(TextNum) = 0;
		TextNum = TextNum + 1;
	}

	// ---- damage line ----
	if (ip->DamageMin == 0)
		goto L_004C16F1;
	if (((WORD)ip->Type & 0xFFF0) == 0xF0)		// 0x004C1612: Types 0xF0..0xFF
	{
		e.L(TextNum) = Fmt(L"%s: %d ~ %d", { T(42), (int)ip->DamageMin, (int)ip->DamageMax });
		n = TextNum;
		goto L_004C16B7;
	}
	if (ip->Type == 0x1E5 || ip->Type == 0x1EE || ip->Type == 0x1EF)
	{
		n = TextNum - 1;		// 0x004C16B2: only repaints the previous line
		goto L_004C16B7;
	}
	e.L(TextNum) = Fmt(L"%s: %d ~ %d", { T(40 + p->TwoHand), (int)ip->DamageMin, (int)ip->DamageMax });	// TwoHand read as BYTE
	n = TextNum;
L_004C16B7:
	e.C(n) = ((ip->Option1 & 0x3F) != 0) ? 1 : 0;
	e.B(n) = 0;
	n = n + 1;
	TextNum = n;

L_004C16F1:		// defense line
	if (ip->Defense != 0)
	{
		e.L(TextNum) = Fmt(T(65), { (int)ip->Defense });
		Type = ip->Type;
		e.C(TextNum) = (Type >= 0xE0 && Type < 0x180 && (ip->Option1 & 0x3F) != 0) ? 1 : 0;
		e.B(TextNum) = 0;
		TextNum = TextNum + 1;
	}
	if (ip->MagicDefense != 0)
	{
		e.L(TextNum) = Fmt(T(66), { (int)ip->MagicDefense });
		e.C(TextNum) = 0;
		e.B(TextNum) = 0;
		TextNum = TextNum + 1;
	}
	if (p->Unknown24 != 0)
	{
		e.L(TextNum) = Fmt(T(67), { (int)ip->SuccessfulBlocking });
		e.C(TextNum) = ((ip->Option1 & 0x3F) != 0) ? 1 : 0;
		e.B(TextNum) = 0;
		TextNum = TextNum + 1;
	}
	if (p->Unknown27 != 0)
	{
		e.L(TextNum) = Fmt(T(64), { (int)p->Unknown27 });
		e.C(TextNum) = 0;
		e.B(TextNum) = 0;
		TextNum = TextNum + 1;
	}
	if (p->Unknown28 != 0)
	{
		e.L(TextNum) = Fmt(T(68), { (int)p->Unknown28 });
		e.C(TextNum) = 0;
		e.B(TextNum) = 0;
		TextNum = TextNum + 1;
	}
	if (ip->Type == 0x1CB)
	{
		if (Level == 7)
		{
			e.L(TextNum) = Fmt(T(112), {});
			e.C(TextNum) = 0;
			e.B(TextNum) = 0;
			TextNum = TextNum + 1;
			e.L(TextNum) = Fmt(T(113), {});
			e.C(TextNum) = 0;
			e.B(TextNum) = 0;
			TextNum = TextNum + 1;
			pFmt = T(114);
		}
		else
		{
			pFmt = T(571);
		}
		e.L(TextNum) = Fmt(pFmt, {});		// ONE CALL, two paths (0x004C191B)
		e.C(TextNum) = 0;
		e.B(TextNum) = 0;
		TextNum = TextNum + 1;
	}

	// L_004C193C
	{
		struct { short tipo; int texto; } const fixos[] =
		{
			{ 0x1CD, 572 }, { 0x1CE, 573 }, { 0x1D0, 621 }, { 0x1D1, 637 }, { 0x1D2, 637 }, { 0x18F, 574 }, { 0x1D6, 619 },
		};
		for (const auto& f : fixos)
		{
			if (ip->Type == f.tipo)
			{
				e.L(TextNum) = Fmt(T(f.texto), {});
				e.C(TextNum) = 0;
				e.B(TextNum) = 0;
				TextNum = TextNum + 1;
			}
		}
	}
	if (ip->Type == 0x1A0)
	{
		e.L(TextNum) = Fmt(T(578), { 0x14 });
		e.C(TextNum) = 0;
		e.B(TextNum) = 0;
		TextNum = TextNum + 1;
		e.L(TextNum) = Fmt(T(739), { 0x32 });
		e.C(TextNum) = 0;
		e.B(TextNum) = 0;
		TextNum = TextNum + 1;
	}
	if (ip->Type == 0x1A1)
	{
		e.L(TextNum) = Fmt(T(576), {});
		e.C(TextNum) = 0;
		e.B(TextNum) = 0;
		TextNum = TextNum + 1;
	}
	Type = ip->Type;		// L_004C1B5E
	if (Type < 0x180 || Type > 0x182)
		goto L_004C1C23;
	n = Level * 2 + 0xC;		// 0x004C1B7B
	e.L(TextNum) = Fmt(T(577), { n });
	e.C(TextNum) = 0;
	e.B(TextNum) = 0;
	TextNum = TextNum + 1;
	e.L(TextNum) = Fmt(T(578), { n });
	e.C(TextNum) = 0;
	e.B(TextNum) = 0;
	TextNum = TextNum + 1;
	e.L(TextNum) = Fmt(T(579), {});
	e.C(TextNum) = 0;
	e.B(TextNum) = 0;
	TextNum = TextNum + 1;
	goto L_004C1F41;

L_004C1C23:
	// 0x004C1C25: IsWingItem_387.
	if (IsWingItem_387(Type) == 0)
		goto L_004C1CDC;
	e.L(TextNum) = Fmt(T(577), { Level + 0x20 });
	e.C(TextNum) = 0;
	e.B(TextNum) = 0;
	TextNum = TextNum + 1;
	e.L(TextNum) = Fmt(T(578), { Level + 0x19 });
	e.C(TextNum) = 0;
	e.B(TextNum) = 0;
	TextNum = TextNum + 1;
	pFmt = T(579);
L_004C1CBC:		// ONE CALL, three paths (wing, 0x1B2)
	e.L(TextNum) = Fmt(pFmt, {});
L_004C1CC4:
	e.C(TextNum) = 0;
	e.B(TextNum) = 0;
	goto L_004C1F3B;

L_004C1CDC:
	if (Type != 0x1A3)
		goto L_004C1D38;
	e.L(TextNum) = Fmt(T(577), { 0xF });
	e.C(TextNum) = 0;
	e.B(TextNum) = 0;
	TextNum = TextNum + 1;
	e.L(TextNum) = Fmt(T(578), { 0xA });
	goto L_004C1CC4;

L_004C1D38:
	if (Type != 0x1AE)
		goto L_004C1D6B;
	e.C(TextNum) = 0;		// only the color; bold is NOT written
	e.L(TextNum) = T(748);
	goto L_004C1F3B;

L_004C1D6B:
	if (Type != 0x1AF)
		goto L_004C1E20;
	e.C(TextNum) = 5;
	if ((unsigned int)Level > 3)
		goto L_004C1F3B;		// empty line with color 5
	switch (Level)		// 0x004C1D8A: table 0x004C4384
	{
	case 0: e.L(TextNum) = Fmt(L"%s %s", { T(168), T(636) }); break;
	case 1: e.L(TextNum) = Fmt(L"%s %s", { T(169), T(636) }); break;
	case 2: e.L(TextNum) = Fmt(L"%s %s", { T(167), T(636) }); break;
	default: e.L(TextNum) = Fmt(L"%s %s", { T(166), T(636) }); break;
	}
	goto L_004C1F3B;

L_004C1E20:
	if (Type == 0x1B0 || Type == 0x1B1)
	{
		e.C(TextNum) = 0;
		pFmt = T(816);		// the same text in both, separate paths in the original
		goto L_004C1F20;
	}
	if (Type != 0x1B2)
		goto L_004C1F08;
	e.C(TextNum) = 0;
	e.L(TextNum) = Fmt(T(814), {});
	TextNum = TextNum + 1;		// no color or bold
	e.L(TextNum) = L"\n";
	TextNum = TextNum + 1;		// no color or bold
	e.L(TextNum) = Fmt(T(638), {});
	e.C(TextNum) = 0;
	e.B(TextNum) = 0;
	TextNum = TextNum + 1;
	pFmt = T(639);		// 0x004C1EEB
	goto L_004C1CBC;

L_004C1F08:
	if (Type != 0x1D5)
		goto L_004C1F41;
	e.C(TextNum) = 0;
	if (Level != 1)
		goto L_004C1F3B;
	pFmt = T(813);
L_004C1F20:		// ONE CALL: 0x1B0, 0x1B1 and 0x1D5
	e.L(TextNum) = Fmt(pFmt, {});
L_004C1F3B:
	TextNum = TextNum + 1;

	// ---- durability / quantity ----
L_004C1F41:
	bShowDurability = 0;
	if (p->Durability == 0)
	{
		if (p->Unknown2A[0] == 0)
			goto L_004C1F6A;
	}
	Type = ip->Type;
	if (Type >= 0x180 && Type < 0x1A0)
		goto L_004C1F6A;
	if (Type < 0x1C0)
		goto L_004C1F7C;
L_004C1F6A:
	Type = ip->Type;
	// 0x004C1F70: IsWingOrBelow390. Distribution bug, kept: the routine returns the EAX that CAME IN
	// (TextNum), and the JZ at 0x004C1F7A decides by TextNum == 0, which here never is.
	IsWingOrBelow390(Type);
	if (TextNum == 0)
		goto L_004C1F83;
L_004C1F7C:
	bShowDurability = 1;
	goto L_004C1F89;
L_004C1F83:
	if (ip->Durability == 0)
		goto L_004C1F97;
L_004C1F89:
	if (Type < 0x1AE || Type > 0x1B3)
		goto L_004C1FB2;
L_004C1F97:
	if (Type != 0x1AA)
		goto L_004C2074;
	e.L(TextNum) = Fmt(T(95), { (int)ip->Durability });
	goto L_004C205B;
L_004C1FB2:
	if ((Type >= 0x1C0 && Type <= 0x1C8) || Type == 0x87 || Type == 0x8F)
		goto L_004C203A;
	if (Type >= 0x1A0 && Type <= 0x1A7)
	{
		e.L(TextNum) = Fmt(T(70), { (int)ip->Durability });
		goto L_004C205B;
	}
	if (Type == 0x1AA)
	{
		e.L(TextNum) = Fmt(T(95), { (int)ip->Durability });
		goto L_004C205B;
	}
	if (bShowDurability == 0)
		goto L_004C2074;
	MaxDurability = ItemGetMaxDurability(ip, p, Level) & 0xFFFF;		// 0x004C2004
	e.L(TextNum) = Fmt(T(71), { (int)ip->Durability, MaxDurability });
	goto L_004C205B;
L_004C203A:
	e.L(TextNum) = Fmt(T(69), { (int)ip->Durability });
L_004C205B:
	e.C(TextNum) = 0;
	e.B(TextNum) = 0;
	TextNum = TextNum + 1;

L_004C2074:
	Type = ip->Type;
	if ((Type == 0x87 || Type == 0x8F) && Level >= 1)
	{
		e.L(TextNum) = Fmt(T(577), { Level * 2 + 1 });
		e.C(TextNum) = 1;
		e.B(TextNum) = 0;
		TextNum = TextNum + 1;
		e.L(TextNum) = Fmt(T(88), { 1 });
		e.C(TextNum) = 1;
		e.B(TextNum) = 0;
		TextNum = TextNum + 1;
	}

	// ---- resistances (loop of 4: GlobalText[48..51]) ----
	for (i = 0; i < 4; i++)		// 0x004C20FD
	{
		if (p->Unknown3C[i] != 0)
		{
			e.L(TextNum) = Fmt(T(72), { T(48 + i), Level + 1 });	// Level + 1, not the byte read
			e.C(TextNum) = 0;
			e.B(TextNum) = 0;
			TextNum = TextNum + 1;
		}
	}
	Slot38 = i;		// 0x004C215E: [S+0x38] = 4

	// ---- requirements (strength, agility, level; unsigned 16 bits) ----
	if (ip->RequireStrength != 0)
		LinhaRequisito(e, T(73), ip->RequireStrength, h.Strength, h);
	if (ip->RequireDexterity != 0)
		LinhaRequisito(e, T(75), ip->RequireDexterity, h.Dexterity, h);
	if (ip->RequireLevel != 0 && ip->Type != 0x1AE)
		LinhaRequisito(e, T(76), ip->RequireLevel, h.Level, h);

	// ---- energy requirement ----
	if (ip->Type == 0x18B)
	{
		// Type 0x18B: without the zero test; SIGNED 32-bit comparison.
		iRequire = (int)ip->RequireEnergy;
		e.L(TextNum) = Fmt(T(77), { iRequire });
		iEnergy = (int)h.Energy;
		n = TextNum;
		if (!h.tem || iEnergy >= iRequire)
		{
			e.C(n) = 0;
			e.B(n) = 0;
			TextNum = n + 1;
		}
		else
		{
			e.C(n) = 2;
			e.B(n) = 0;
			TextNum = n + 1;
			e.L(TextNum) = Fmt(T(74), { iRequire - iEnergy });
			e.C(TextNum) = 2;
			e.B(TextNum) = 0;
			TextNum = TextNum + 1;
		}
	}
	else if (ip->RequireEnergy != 0)
	{
		LinhaRequisito(e, T(77), ip->RequireEnergy, h.Energy, h);
	}

	// L_004C3BC5
	if (ip->Type != 0x1B3)
		RenderItemInfo_ClassLines(e, p, h);		// 0x004C3BD8

	// ---- boots +5 (0x160..0x17F) ----
	Type = ip->Type;
	if (Type >= 0x160 && Type < 0x180 && Level >= 5)
	{
		e.L(TextNum) = L"\n";		// only the line, without color or bold
		TextNum = TextNum + 1;
		SkipNum = SkipNum + 1;
		e.L(TextNum) = Fmt(T(78), {});
		e.C(TextNum) = 1;
		e.B(TextNum) = 1;
		TextNum = TextNum + 1;
	}

	// ---- gloves +5 (0x140..0x15F) ----
	Type = ip->Type;
	if (Type >= 0x140 && Type < 0x160 && Level >= 5)
	{
		e.L(TextNum) = L"\n";
		TextNum = TextNum + 1;
		SkipNum = SkipNum + 1;
		e.L(TextNum) = Fmt(T(93), {});
		e.C(TextNum) = 1;
		e.B(TextNum) = 1;
		TextNum = TextNum + 1;
	}

	// ---- staff magic bonus (0xA0..0xBF) ----
	Type = ip->Type;
	if (Type >= 0xA0 && Type < 0xC0)
	{
		e.L(TextNum) = L"\n";
		TextNum = TextNum + 1;
		SkipNum = SkipNum + 1;
		iBonus = (ip->DamageMin >> 1) + Level * 2;		// unsigned SHR of the WORD
		e.L(TextNum) = Fmt(T(79), { iBonus });
		e.C(TextNum) = 1;
		e.B(TextNum) = 1;
		TextNum = TextNum + 1;
	}

	// ---- separator before the effects ----
	if (ip->SpecialNum != 0)
	{
		e.L(TextNum) = L"\n";		// no color
		TextNum = TextNum + 1;
		SkipNum = SkipNum + 1;
	}

	// 0x004C3DF2: GetSkillInformation(Special[Slot38]) with the result discarded: not done here.
	(void)Slot38;

	// ---- special effects: one line per Special[i] ----
	for (i = 0; i < (int)ip->SpecialNum; i++)		// JL (signed)
	{
		skillId = Special[i];
		const int v = SpecialValue[i];
		switch (skillId)		// 0x004C3E26
		{
		case 0x12: GetSkillMana(skillId, &SkillOut); e.L(TextNum) = Fmt(T(80), { SkillOut }); break;
		case 0x13: GetSkillMana(skillId, &SkillOut); e.L(TextNum) = Fmt(T(81), { SkillOut }); break;
		case 0x14: GetSkillMana(skillId, &SkillOut); e.L(TextNum) = Fmt(T(82), { SkillOut }); break;
		case 0x15: GetSkillMana(skillId, &SkillOut); e.L(TextNum) = Fmt(T(83), { SkillOut }); break;
		case 0x16: GetSkillMana(skillId, &SkillOut); e.L(TextNum) = Fmt(T(84), { SkillOut }); break;
		case 0x17: GetSkillMana(skillId, &SkillOut); e.L(TextNum) = Fmt(T(85), { SkillOut }); break;
		case 0x18: GetSkillMana(skillId, &SkillOut); e.L(TextNum) = Fmt(T(86), { SkillOut }); break;
		case 0x31: GetSkillMana(skillId, &SkillOut); e.L(TextNum) = Fmt(T(745), { SkillOut }); break;
		case 0x3C: e.L(TextNum) = Fmt(T(88), { v }); break;
		case 0x3D: e.L(TextNum) = Fmt(T(89), { v }); break;
		case 0x3E: e.L(TextNum) = Fmt(T(90), { v }); break;
		case 0x3F: e.L(TextNum) = Fmt(T(91), { v }); break;
		case 0x40: e.L(TextNum) = Fmt(T(87), {}); break;
		case 0x41:
			Type = ip->Type;
			if (Type >= 0x1AE && Type <= 0x1B2)		// this range does NOT write the line
				break;
			e.L(TextNum) = Fmt(T(92), { v });
			break;
		case 0x42: e.L(TextNum) = Fmt(T(622), {}); break;
		case 0x43: e.L(TextNum) = Fmt(T(623), {}); break;
		case 0x44: e.L(TextNum) = Fmt(T(624), {}); break;
		case 0x45: e.L(TextNum) = Fmt(T(625), {}); break;
		case 0x46: e.L(TextNum) = Fmt(T(626), {}); break;
		case 0x47: e.L(TextNum) = Fmt(T(627), {}); break;
		case 0x48: e.L(TextNum) = Fmt(T(628), {}); break;
		case 0x49: e.L(TextNum) = Fmt(T(629), {}); break;
		case 0x4A: e.L(TextNum) = Fmt(T(630), {}); break;
		case 0x4B: e.L(TextNum) = Fmt(T(631), {}); break;
		case 0x4C: e.L(TextNum) = Fmt(T(632), {}); break;
		case 0x4D: e.L(TextNum) = Fmt(T(633), { v }); break;
		case 0x4E: e.L(TextNum) = Fmt(T(634), {}); break;
		case 0x4F: e.L(TextNum) = Fmt(T(635), {}); break;
		case 0x50: e.L(TextNum) = Fmt(T(740), { v }); break;
		case 0x51: e.L(TextNum) = Fmt(T(741), { v }); break;
		case 0x52: e.L(TextNum) = Fmt(T(742), { v }); break;
		case 0x53: e.L(TextNum) = Fmt(T(743), { v }); break;
		case 0x54: e.L(TextNum) = Fmt(T(744), { v }); break;
		case 0x5A: e.L(TextNum) = Fmt(T(746), {}); break;
		default: break;		// without sprintf: the line keeps what it had (empty)
		}

		// L_004C41D9 / L_004C41DE: end of each iteration
		e.C(TextNum) = 1;
		e.B(TextNum) = 0;
		TextNum = TextNum + 1;
		if (Special[i] == 0x40)
		{
			e.L(TextNum) = Fmt(T(94), { (int)SpecialValue[i] });
			e.C(TextNum) = 1;
			e.B(TextNum) = 0;
			TextNum = TextNum + 1;
		}
		else if (Special[i] == 0x31)
		{
			e.L(TextNum) = Fmt(T(179), {});
			e.C(TextNum) = 5;
			e.B(TextNum) = 0;
			TextNum = TextNum + 1;
		}
	}

	// ---- last line ----
	e.L(TextNum) = L"\n";
	TextNum = TextNum + 1;
	SkipNum = SkipNum + 1;
}

// Color of the TextListColor index (RenderTipTextList, glColor3f): false = index outside 0..6, the previous
// color stays.
bool CorDoIndice(int indice, COLORREF& cor)
{
	auto c = [](float r, float g, float b) { return RGB((int)(r * 255.f + 0.5f), (int)(g * 255.f + 0.5f), (int)(b * 255.f + 0.5f)); };
	switch (indice)
	{
	case 0:
	case 5: cor = c(1.f, 1.f, 1.f); return true;
	case 1: cor = c(0.5f, 0.7f, 1.f); return true;
	case 2: cor = c(1.f, 0.2f, 0.1f); return true;
	case 3: cor = c(1.f, 0.8f, 0.1f); return true;
	case 4: cor = c(0.1f, 1.f, 0.5f); return true;
	case 6: cor = c(1.f, 0.1f, 1.f); return true;
	default: return false;
	}
}

// ---- Fonts ----

void LiberaFontes()
{
	if (g_fonteNormal) DeleteObject(g_fonteNormal);
	if (g_fonteNegrito) DeleteObject(g_fonteNegrito);
	g_fonteNormal = g_fonteNegrito = nullptr;
}

// Winmain.cpp:1678-1680: CreateFont(FontHeight - 1, 0, 0, 0, peso, 0, 0, 0, g_dwFontCharSet, ...,
// GlobalText[0][0] ? GlobalText[0] : NULL). FontHeight 13 (800x600) -> 12.
void CriaFontes()
{
	LiberaFontes();
	const std::wstring face = DoCliente(GTcli(0));
	const wchar_t* pFace = face.empty() ? nullptr : face.c_str();
	g_fonteNormal = CreateFontW(12, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
		NONANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, pFace);
	g_fonteNegrito = CreateFontW(12, 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
		NONANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, pFace);
}

HFONT Fonte(bool negrito)
{
	if (!g_fonteNormal)
		CriaFontes();
	return negrito ? g_fonteNegrito : g_fonteNormal;
}

SIZE MedeLinha(HDC dc, const Linha& l)
{
	SIZE s = { 0, 0 };
	SelectObject(dc, Fonte(l.negrito));
	GetTextExtentPoint32W(dc, l.texto.c_str(), (int)l.texto.size(), &s);
	return s;
}

// The RenderTipTextList measurements in pixels (rate 1): the width and height of the background (without the frame) and
// the cy of the last measured line, which holds for all of them.
struct Caixa
{
	float	Width = 0.f;
	float	Height = 0.f;
};

Caixa MedeCaixa(HDC dc, const std::vector<Linha>& linhas)
{
	Caixa c;
	SIZE Size = { 0, 0 };
	float MaxWidth = 0.f;
	int EmptyLines = 0, TextLines = 0;
	HGDIOBJ antiga = SelectObject(dc, Fonte(false));
	for (const Linha& l : linhas)
	{
		Size = MedeLinha(dc, l);
		if (MaxWidth < (float)Size.cx)
			MaxWidth = (float)Size.cx;
		if (l.meia)
			EmptyLines++;
		else
			TextLines++;
	}
	SelectObject(dc, antiga);
	c.Height = (float)(((double)EmptyLines * Size.cy * 0.5f + TextLines * Size.cy) / (1.0 * 0.9090909f));
	c.Width = (float)((double)MaxWidth + 4.f);		// Tab == 0
	return c;
}

} // namespace

// ---- Interface ----

bool CarregaCliente(const std::wstring& pastaData, std::wstring& erro)
{
	g_carregado = false;
	erro.clear();
	std::wstring base = pastaData;
	if (!base.empty() && base.back() != L'\\' && base.back() != L'/')
		base += L'\\';
	if (!LoadGlobalText(base + L"Local\\Text.bmd", erro))
		return false;
	if (!LoadItemBmd(base + L"Local\\Item.bmd", erro))
		return false;
	if (!OpenSkillScript(base + L"Local\\Skill.bmd", erro))
		return false;
	LoadNpcNameTable(base + L"Local\\NpcName(Chs).txt");
	CriaFontes();
	g_carregado = true;
	return true;
}

bool Carregado()
{
	return g_carregado;
}

void DefineNomeItem(std::function<std::wstring(int tipo)> f)
{
	g_nomeItem = std::move(f);
}

std::vector<Linha> Monta(const itens::Item& it, const Personagem& pers)
{
	std::vector<Linha> linhas;
	if (!g_carregado || it.Vazio() || it.tipo >= kItens)
		return linhas;

	// Bytes 1 and 3 of the packet (bytes 1 and 7 of the database, Itens.cpp Codifica) and what
	// InsertItemIntoInterface does with them.
	const int a1 = ((it.nivel & 0x0F) << 3) | (it.skill ? 0x80 : 0) | (it.sorte ? 0x04 : 0) | (it.opcao & 0x03);
	const int a3 = (it.tipo > 0xFF ? 0x80 : 0) | (it.opcao > 3 ? 0x40 : 0) | (it.exc & 0x3F);
	ITEM item = {};
	item.Type = (short)it.tipo;
	item.Durability = (BYTE)it.dur;
	item.Option1 = (BYTE)a3;
	item.Unknown38 = 1;
	ItemBuildStats(&item, a1, a3, pers.tem ? (WORD)pers.nivel : 0);

	Heroi h;
	h.tem = pers.tem;
	h.Class = (BYTE)(((pers.classe >> 4) & 7) | ((pers.classe & 1) << 3));
	h.Strength = (WORD)pers.forca;
	h.Dexterity = (WORD)pers.agilidade;
	h.Level = (WORD)pers.nivel;
	h.Energy = (WORD)pers.energia;

	Estado e;
	BuildItemTooltipLines(e, &item, h);

	// RenderTipTextList: cuts at the first empty line; the color starts black (the glColor4f(0, 0, 0, 0.8)
	// of the background) and an index outside 0..6 keeps the previous one.
	int num = e.TextNum < Estado::kMax ? e.TextNum : Estado::kMax;
	for (int i = 0; i < num; i++)
	{
		if (e.TextList[i].empty())
		{
			num = i;
			break;
		}
	}
	COLORREF cor = RGB(0, 0, 0);
	for (int i = 0; i < num; i++)
	{
		Linha l;
		const std::wstring& t = e.TextList[i];
		l.texto = t;
		l.negrito = e.TextBold[i] != 0;
		l.meia = t[0] == L'\n';
		if (!(t[0] == L'\n' || (t[0] == L' ' && t.size() == 1)))
		{
			CorDoIndice(e.TextListColor[i], cor);
			l.tarja = e.TextListColor[i] == 5;
		}
		l.cor = cor;
		linhas.push_back(l);
	}
	return linhas;
}

SIZE Mede(HDC dc, const std::vector<Linha>& linhas)
{
	SIZE s = { 0, 0 };
	if (linhas.empty())
		return s;
	const Caixa c = MedeCaixa(dc, linhas);
	s.cx = (LONG)c.Width + 2;
	s.cy = (LONG)(c.Height + 0.5f) + 2;
	return s;
}

void Desenha(HDC dc, int x, int y, const std::vector<Linha>& linhas)
{
	if (linhas.empty())
		return;
	const Caixa c = MedeCaixa(dc, linhas);
	const SIZE tam = Mede(dc, linhas);
	const int W = tam.cx, H = tam.cy;

	// Copies what is on the DC into a 32-bit DIB, darkens it and writes into it, and returns it.
	BITMAPINFO bi = {};
	bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
	bi.bmiHeader.biWidth = W;
	bi.bmiHeader.biHeight = -H;
	bi.bmiHeader.biPlanes = 1;
	bi.bmiHeader.biBitCount = 32;
	bi.bmiHeader.biCompression = BI_RGB;
	void* bits = nullptr;
	HDC mem = CreateCompatibleDC(dc);
	HBITMAP dib = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
	if (!mem || !dib || !bits)
	{
		if (dib) DeleteObject(dib);
		if (mem) DeleteDC(mem);
		return;
	}
	HGDIOBJ dibAntigo = SelectObject(mem, dib);
	BitBlt(mem, 0, 0, W, H, dc, x, y, SRCCOPY);
	GdiFlush();

	// Opaque black 1-pixel frame and the black background with alpha 0.8 (the destination keeps 0.2).
	DWORD* px = static_cast<DWORD*>(bits);
	for (int yy = 0; yy < H; yy++)
	{
		for (int xx = 0; xx < W; xx++)
		{
			DWORD& p = px[yy * W + xx];
			if (xx == 0 || yy == 0 || xx == W - 1 || yy == H - 1)
			{
				p = 0;
				continue;
			}
			const int b = (int)(p & 0xFF), g = (int)((p >> 8) & 0xFF), r = (int)((p >> 16) & 0xFF);
			p = (DWORD)((int)(b * 0.2f + 0.5f) | ((int)(g * 0.2f + 0.5f) << 8) | ((int)(r * 0.2f + 0.5f) << 16));
		}
	}

	// The lines: PosX = x + 1 (the background starts at 1, inside the frame), text box of Width - 2,
	// centered; advance of cy x 1.1 (cy / 2 on "\n").
	SetBkMode(mem, TRANSPARENT);
	HGDIOBJ fonteAntiga = SelectObject(mem, Fonte(false));
	const int PosX = 1 + 1;
	float PosY = 1.f;
	const int iBoxWidth = (int)((double)c.Width - 2.f);
	for (const Linha& l : linhas)
	{
		const SIZE s = MedeLinha(mem, l);
		double LineHeight;
		if (l.meia || l.texto == L" ")
		{
			LineHeight = (double)s.cy / (l.meia ? 2.f : 1.f);
		}
		else
		{
			const int iTab = (iBoxWidth - s.cx) / 2;
			const int iWidth = s.cx + iTab * 2;
			if (l.tarja)
			{
				RECT r = { PosX, (int)PosY, PosX + iWidth, (int)PosY + s.cy };
				HBRUSH br = CreateSolidBrush(RGB(0xA0, 0, 0));
				FillRect(mem, &r, br);
				DeleteObject(br);
			}
			SetTextColor(mem, l.cor);
			TextOutW(mem, PosX + iTab, (int)PosY, l.texto.c_str(), (int)l.texto.size());
			LineHeight = s.cy;
		}
		PosY = (float)(LineHeight * 1.1f + PosY);
	}
	SelectObject(mem, fonteAntiga);

	BitBlt(dc, x, y, W, H, mem, 0, 0, SRCCOPY);
	SelectObject(mem, dibAntigo);
	DeleteObject(dib);
	DeleteDC(mem);
}

} // namespace dica
