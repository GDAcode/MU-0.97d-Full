// ZoneEditor: editor for accounts, characters, inventory and chest for a MU 0.97d server built
// with the GameServer 0.96.40 and the Spider EMU (JoinServer and DataServer over SQL Server). Window
// of the ZoneEmu kit (ui/zoneui), modeled on CheckSumGen (tools/checksum).
//
// Usage: put ZoneEditor.exe in the server folder (MuServer\). It climbs up to 4 folders looking for
// EMU\config.xml (the database) and Data\lang\kor\item(Kor).txt (item names and sizes).
//
// Data safety
//   - The GameServer keeps the character in memory and rewrites it on exit: with the account online
//     (MEMB_STAT.ConnectStat = 1), character, inventory and chest are not saved. Account data
//     (e-mail, ban) can be saved with the account online, after confirmation.
//   - Nothing is saved without Save; the pending change is marked in the sidebar and asked about
//     before switching screen, account, character or closing.
//   - Before writing Inventory or Items, the blob in the database goes to backup\ next to the exe;
//     "Restore" loads one of those files back (and only saves with Save).
//   - Every write goes to the window log and to ZoneEditor.log, without passwords.
//   - Every query is parameterized (Banco.h).

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <commdlg.h>
#include <commctrl.h>
#include <shellapi.h>
#include <shlobj.h>
#include <shlwapi.h>

#include <algorithm>
#include <climits>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cwchar>
#include <string>
#include <vector>

#include "zoneui.h"
#include "resource.h"
#include "Banco.h"
#include "Controles.h"
#include "Itens.h"
#include "Render.h"
#include "Dica.h"

#pragma comment(lib, "comdlg32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "shlwapi.lib")

namespace {

const wchar_t* Tr(const wchar_t* en, const wchar_t* pt, const wchar_t* es, const wchar_t* vi)
{
	return ZuiTr(en, pt, es, vi);
}

std::wstring Fmt(const wchar_t* fmt, ...)
{
	wchar_t buf[1024];
	va_list ap;
	va_start(ap, fmt);
	_vsnwprintf_s(buf, _TRUNCATE, fmt, ap);
	va_end(ap);
	return buf;
}

using banco::DeAnsi;
using banco::ParaAnsi;

//---------------------------------------------------------------------------------------------
// GS 0.96.40 constants (where each one came from, in the comment)

constexpr int kNivelMax = 350;				// MAX_LEVEL, Include/define.h:51
constexpr int kMapas = 17;					// MAX_MAP, Include/define.h:150
constexpr int kPkPadrao = 3;				// PK_LEVEL_DEFAULT, Include/define.h:135
constexpr long long kZenBauMax = 100000000;	// chest deposit cap, Source/ProtocolWarehouse.cpp:178
constexpr int kStatMax = 32767;				// the attribute columns are smallint (schema.sql)
// Lorencia: the middle of the rectangle of gate 17 ("move to Lorencia", Data/gate.txt), inside the
// gRegenRect of map 0 (Source/MapClass.cpp:57). If the cell is not walkable, the GS picks another
// one on entry (Source/user.cpp:1041-1047).
constexpr int kLorenciaX = 142, kLorenciaY = 126;
// CtlCode (Source/DSProtocol.cpp:686, Source/user.cpp:1333 and 1364).
constexpr int kCtlBloqueado = 0x01, kCtlItensTravados = 0x02, kCtlGm = 0x08;

//---------------------------------------------------------------------------------------------
// Commands and IDs

enum : UINT
{
	CMD_CONEXAO = 100, CMD_RECONECTAR, CMD_SAIR, CMD_SOBRE, CMD_SALVAR, CMD_ATUALIZAR, CMD_PASTA_BACKUP,
	CMD_TELA_CONTAS = 120, CMD_TELA_PERSONAGENS, CMD_TELA_INVENTARIO, CMD_TELA_BAU,
	CMD_NOVA_CONTA = 130, CMD_EXPORTAR, CMD_RESTAURAR,
	CMD_MODO3D = 140, CMD_PASTA_CLIENTE,
};

enum
{
	ID_C_BUSCA = 300, ID_C_LISTA, ID_C_CONTA, ID_C_EMAIL, ID_C_SNO, ID_C_SENHA, ID_C_BANIDA, ID_C_SALVAR,
	ID_C_PERSONAGENS, ID_C_BAU, ID_C_APAGAR,
	ID_P_BUSCA = 340, ID_P_LISTA, ID_P_NOME, ID_P_CONTA, ID_P_CLASSE, ID_P_GUILD, ID_P_NIVEL, ID_P_PONTOS,
	ID_P_EXP, ID_P_ZEN, ID_P_FOR, ID_P_AGI, ID_P_VIT, ID_P_ENE, ID_P_MAPA, ID_P_X, ID_P_Y, ID_P_PKNIVEL,
	ID_P_PKCONT, ID_P_BLOQ, ID_P_TRAVA, ID_P_GM, ID_P_SALVAR, ID_P_LORENCIA, ID_P_ZERAPK, ID_P_INVENTARIO,
	ID_P_APAGAR,
	ID_INV = 400, ID_BAU = 500,		// base of the two item editors (+ I_*)
};

// Offsets of the controls of an item editor.
enum
{
	I_GRADE = 0, I_GRUPO, I_ITEM, I_NIVEL, I_OPCAO, I_DUR, I_SKILL, I_SORTE, I_EXC0,
	I_SERIAL = I_EXC0 + 6, I_NOVO, I_DUPLICAR, I_REMOVER, I_COPIAR, I_LIMPAR, I_ZEN, I_SENHA, I_SALVAR,
	I_3D, I_FIM,
};

constexpr UINT_PTR TIMER_BUSCA_CONTA = 1, TIMER_BUSCA_PERSONAGEM = 2;

enum Tela { TELA_CONTAS, TELA_PERSONAGENS, TELA_INVENTARIO, TELA_BAU };

//---------------------------------------------------------------------------------------------
// State

HINSTANCE g_inst;
HWND g_janela;
ZuiWindow* g_zui;
banco::Banco g_db;
bool g_md5;					// <JoinServer><MD5> of config.xml
std::wstring g_config;		// path of the config.xml found
itens::Catalogo g_cat;
Tela g_tela = TELA_CONTAS;
bool g_carregando;			// filling fields from code: does not mark a pending change
bool g_temSerial;			// WZ_GetItemSerial exists
bool g_temGuild;			// Guild and GuildMember exist
RECT g_area;				// the host area (zoneui)
std::string g_conta;		// chosen account (CP1252)
std::string g_personagem;	// chosen character
wchar_t g_totais[4][32];	// card texts

struct Conta
{
	std::string id, email, sno;
	bool banida = false;
	int online = 0;
	std::string ip, entrou, saiu;
};

struct Personagem
{
	std::string nome, conta, guild;
	int classe = 0, nivel = 1, forca = 0, agi = 0, vit = 0, ene = 0;
	long long pontos = 0, exp = 0, zen = 0, pkCont = 0, pkTempo = 0;
	int mapa = 0, x = 0, y = 0, pkNivel = kPkPadrao, ctl = 0, dbVersion = 1;
};

// Accounts screen
struct TelaContas
{
	HWND pLista, pForm;
	HWND rBusca, eBusca, lista;
	HWND rConta, eConta, rEmail, eEmail, rSno, eSno, rSenha, eSenha, rSenhaAjuda, mBanida, rEstado;
	HWND bSalvar, bPersonagens, bBau, bApagar;
	Conta atual;
	bool nova = false;
	bool pendente = false;
} g_c;

// Characters screen
struct TelaPersonagens
{
	HWND pLista, pForm;
	HWND rBusca, eBusca, lista;
	HWND rNome, eNome, rConta, eConta, rClasse, sClasse, rGuild, eGuild;
	HWND rNivel, eNivel, rPontos, ePontos, rExp, eExp, rZen, eZen;
	HWND rFor, eFor, rAgi, eAgi, rVit, eVit, rEne, eEne;
	HWND rMapa, sMapa, rX, eX, rY, eY, rPkNivel, ePkNivel, rPkCont, ePkCont;
	HWND mBloq, mTrava, mGm;
	HWND bSalvar, bLorencia, bZeraPk, bInventario, bApagar;
	Personagem atual;
	long long pkTempo = 0;		// the PkTime that will be saved (Clear PK zeroes it)
	bool carregado = false;
	bool pendente = false;
} g_p;

// Item editor (inventory or chest)
struct EditorItens
{
	bool bau = false;
	int base = 0;
	HWND pGrade = nullptr, pEdit = nullptr, grade = nullptr;
	HWND rGrupo, sGrupo, rItem, sItem, rNivel, sNivel, rOpcao, sOpcao, rDur, eDur, rDurMax;
	HWND mSkill, mSorte, rExc, mExc[6], rSerial, eSerial, rInfo;
	HWND bNovo, bDuplicar, bRemover, bCopiar, bLimpar;
	HWND rZen, eZen, rSenha = nullptr, eSenha = nullptr, bSalvar;
	HWND m3d = nullptr;			// "3D items as in the game"
	itens::Grade dados;
	std::vector<uint8_t> original;	// the blob as it came from the database (empty: NULL)
	bool originalNulo = false;
	long long zenOriginal = 0;
	int senhaOriginal = 0;
	std::string dono;			// character (inventory) or account (chest)
	std::string conta;
	bool carregado = false, pendente = false, somenteLeitura = false, linhaExiste = true;
	itens::Item modelo;			// the item in the fields when nothing is selected
};
EditorItens g_inv, g_bau;

// 3D mode (the item drawn as in the game) and the client's Data folder; saved in ZoneEditor.ini.
bool g_modo3d = true;
std::wstring g_cliente;			// ...\Client\Data (empty: not found)
std::wstring g_motivo3d;		// why 3D is not on (for the sidebar and the log)

//---------------------------------------------------------------------------------------------
// Files next to the exe

std::wstring PastaDoPrograma()
{
	wchar_t buf[MAX_PATH * 2];
	GetModuleFileNameW(nullptr, buf, ARRAYSIZE(buf));
	PathRemoveFileSpecW(buf);
	return buf;
}

std::wstring Ini()
{
	return PastaDoPrograma() + L"\\ZoneEditor.ini";
}

// Climbs up to 4 folders from the program's one looking for the relative path (like CheckSumGen).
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

std::string Utf8(const std::wstring& s)
{
	if (s.empty())
		return "";
	const int n = WideCharToMultiByte(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0, nullptr, nullptr);
	std::string r(n, '\0');
	WideCharToMultiByte(CP_UTF8, 0, s.data(), (int)s.size(), &r[0], n, nullptr, nullptr);
	return r;
}

std::wstring Agora(bool paraArquivo)
{
	SYSTEMTIME t;
	GetLocalTime(&t);
	return paraArquivo ? Fmt(L"%04d%02d%02d-%02d%02d%02d", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond)
		: Fmt(L"%04d-%02d-%02d %02d:%02d:%02d", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
}

// A line in the window log and, if arquivo, in ZoneEditor.log.
void Log(int tipo, const std::wstring& texto, bool arquivo = false)
{
	if (g_zui)
		ZuiLogAdd(g_zui, tipo, nullptr, texto.c_str());
	if (!arquivo)
		return;
	const std::wstring caminho = PastaDoPrograma() + L"\\ZoneEditor.log";
	FILE* f = nullptr;
	if (_wfopen_s(&f, caminho.c_str(), L"ab") != 0 || !f)
		return;
	const std::string linha = Utf8(Agora(false) + L"  " + texto) + "\r\n";
	fwrite(linha.data(), 1, linha.size(), f);
	fclose(f);
}

void LogErroBanco(const std::wstring& oque)
{
	Log(ZUI_LOG_ERROR, oque + L": " + g_db.Erro(), true);
}

bool LeArquivo(const std::wstring& caminho, std::vector<uint8_t>& dados)
{
	FILE* f = nullptr;
	if (_wfopen_s(&f, caminho.c_str(), L"rb") != 0 || !f)
		return false;
	dados.clear();
	uint8_t buf[4096];
	size_t n;
	while ((n = fread(buf, 1, sizeof(buf), f)) > 0 && dados.size() < (1u << 20))
		dados.insert(dados.end(), buf, buf + n);
	fclose(f);
	return true;
}

bool GravaArquivo(const std::wstring& caminho, const std::vector<uint8_t>& dados)
{
	FILE* f = nullptr;
	if (_wfopen_s(&f, caminho.c_str(), L"wb") != 0 || !f)
		return false;
	const bool ok = dados.empty() || fwrite(dados.data(), 1, dados.size(), f) == dados.size();
	return fclose(f) == 0 && ok;
}

std::wstring PastaBackup()
{
	const std::wstring p = PastaDoPrograma() + L"\\backup";
	SHCreateDirectoryExW(nullptr, p.c_str(), nullptr);
	return p;
}

// Only letters, digits, "_" and "-" in the file name.
std::wstring NomeArquivo(const std::string& s)
{
	std::wstring r;
	for (char c : s)
		r += (isalnum((unsigned char)c) || c == '_' || c == '-') ? (wchar_t)c : L'_';
	return r.empty() ? L"_" : r;
}

//---------------------------------------------------------------------------------------------
// Domain texts

std::wstring NomeClasse(int c)
{
	switch (c)
	{
	case 0: return L"Dark Wizard";
	case 1: return L"Soul Master";
	case 16: return L"Dark Knight";
	case 17: return L"Blade Knight";
	case 32: return L"Fairy Elf";
	case 33: return L"Muse Elf";
	case 48: return L"Magic Gladiator";
	}
	return Fmt(Tr(L"Class %d", L"Classe %d", L"Clase %d", L"Lớp %d"), c);
}

std::wstring NomeMapa(int m)
{
	switch (m)
	{
	case 0: return L"Lorencia";
	case 1: return L"Dungeon";
	case 2: return L"Devias";
	case 3: return L"Noria";
	case 4: return L"Lost Tower";
	case 7: return L"Atlans";
	case 8: return L"Tarkan";
	case 9: return L"Devil Square";
	}
	if (m >= 11 && m <= 16)
		return Fmt(L"Blood Castle %d", m - 10);
	return Fmt(Tr(L"Map %d", L"Mapa %d", L"Mapa %d", L"Bản đồ %d"), m);
}

std::wstring NomeGrupo(int g)
{
	switch (g)
	{
	case 0: return Tr(L"Swords", L"Espadas", L"Espadas", L"Kiếm");
	case 1: return Tr(L"Axes", L"Machados", L"Hachas", L"Rìu");
	case 2: return Tr(L"Maces", L"Maças", L"Mazas", L"Chùy");
	case 3: return Tr(L"Spears", L"Lanças", L"Lanzas", L"Giáo");
	case 4: return Tr(L"Bows and crossbows", L"Arcos e bestas", L"Arcos y ballestas", L"Cung và nỏ");
	case 5: return Tr(L"Staffs", L"Cajados", L"Bastones", L"Gậy phép");
	case 6: return Tr(L"Shields", L"Escudos", L"Escudos", L"Khiên");
	case 7: return Tr(L"Helms", L"Elmos", L"Yelmos", L"Mũ");
	case 8: return Tr(L"Armors", L"Armaduras", L"Armaduras", L"Giáp");
	case 9: return Tr(L"Pants", L"Calças", L"Pantalones", L"Quần");
	case 10: return Tr(L"Gloves", L"Luvas", L"Guantes", L"Găng");
	case 11: return Tr(L"Boots", L"Botas", L"Botas", L"Giày");
	case 12: return Tr(L"Wings and orbs", L"Asas e orbes", L"Alas y orbes", L"Cánh và ngọc kỹ năng");
	case 13: return Tr(L"Pets, rings and pendants", L"Ajudantes, anéis e colares", L"Mascotas, anillos y collares", L"Thú, nhẫn và dây chuyền");
	case 14: return Tr(L"Potions and jewels", L"Poções e joias", L"Pociones y joyas", L"Bình máu và ngọc");
	case 15: return Tr(L"Scrolls", L"Pergaminhos", L"Pergaminos", L"Sách phép");
	}
	return Fmt(L"%d", g);
}

// The name of each excellent bit (0x20 first), according to the type (zzzitem.cpp:392-433 and
// zzzitem.cpp:902-1015).
std::wstring NomeExcellent(int tipo, int bit)
{
	switch (itens::TipoExcellent(tipo))
	{
	case 1:
		switch (bit)
		{
		case 0: return Tr(L"Max HP +4%", L"Vida máx. +4%", L"Vida máx. +4%", L"Máu tối đa +4%");
		case 1: return Tr(L"Max mana +4%", L"Mana máx. +4%", L"Maná máx. +4%", L"Mana tối đa +4%");
		case 2: return Tr(L"Damage decrease +4%", L"Reduz dano +4%", L"Reduce daño +4%", L"Giảm sát thương +4%");
		case 3: return Tr(L"Reflect damage +5%", L"Reflete dano +5%", L"Refleja daño +5%", L"Phản đòn +5%");
		case 4: return Tr(L"Defense success +10%", L"Taxa de defesa +10%", L"Tasa de defensa +10%", L"Tỉ lệ phòng thủ +10%");
		default: return Tr(L"Zen from monsters +40%", L"Zen dos monstros +40%", L"Zen de monstruos +40%", L"Zen từ quái +40%");
		}
	case 2:
	case 3:
	{
		const bool magia = itens::TipoExcellent(tipo) == 3;
		switch (bit)
		{
		case 0: return Tr(L"Excellent damage +10%", L"Dano excelente +10%", L"Daño excelente +10%", L"Sát thương hoàn hảo +10%");
		case 1: return magia ? Tr(L"Wizardry +level/20", L"Magia +nível/20", L"Magia +nivel/20", L"Phép +cấp/20")
			: Tr(L"Damage +level/20", L"Dano +nível/20", L"Daño +nivel/20", L"Sát thương +cấp/20");
		case 2: return magia ? Tr(L"Wizardry +2%", L"Magia +2%", L"Magia +2%", L"Phép +2%")
			: Tr(L"Damage +2%", L"Dano +2%", L"Daño +2%", L"Sát thương +2%");
		case 3: return Tr(L"Attack speed +7", L"Velocidade +7", L"Velocidad +7", L"Tốc độ đánh +7");
		case 4: return Tr(L"Life after kill", L"Vida ao matar", L"Vida al matar", L"Máu khi giết quái");
		default: return Tr(L"Mana after kill", L"Mana ao matar", L"Maná al matar", L"Mana khi giết quái");
		}
	}
	case 4:
		switch (bit)
		{
		case 0: return Tr(L"Alternate option type", L"Troca o tipo da opção", L"Cambia el tipo de opción", L"Đổi loại tùy chọn");
		case 1: return Tr(L"0x10 (no effect)", L"0x10 (sem efeito)", L"0x10 (sin efecto)", L"0x10 (không tác dụng)");
		case 2: return Tr(L"0x08 (no effect)", L"0x08 (sem efeito)", L"0x08 (sin efecto)", L"0x08 (không tác dụng)");
		case 3: return Tr(L"Ignore defense 3%", L"Ignora defesa 3%", L"Ignora defensa 3%", L"Bỏ qua phòng thủ 3%");
		case 4: return Tr(L"Max mana +", L"Mana máx. +", L"Maná máx. +", L"Mana tối đa +");
		default: return Tr(L"Max HP +", L"Vida máx. +", L"Vida máx. +", L"Máu tối đa +");
		}
	}
	return Fmt(L"Excellent 0x%02X", 0x20 >> bit);
}

// The item description (grid tooltip).
std::wstring Descreve(const itens::Item& it)
{
	std::wstring s = g_cat.Nome(it.tipo);
	if (it.nivel > 0)
		s += Fmt(L" +%d", it.nivel);
	s += L"\n";
	if (it.skill)
		s += Tr(L"Skill\n", L"Skill\n", L"Habilidad\n", L"Kỹ năng\n");
	if (it.sorte)
		s += Tr(L"Luck\n", L"Sorte\n", L"Suerte\n", L"May mắn\n");
	if (it.opcao > 0)
		s += Fmt(Tr(L"Option %d (+%d)\n", L"Opção %d (+%d)\n", L"Opción %d (+%d)\n", L"Tùy chọn %d (+%d)\n"), it.opcao, it.opcao * 4);
	for (int b = 0; b < 6; ++b)
		if (it.exc & (0x20 >> b))
			s += L"• " + NomeExcellent(it.tipo, b) + L"\n";
	s += Fmt(Tr(L"Durability %d / %d\n", L"Durabilidade %d / %d\n", L"Durabilidad %d / %d\n", L"Độ bền %d / %d\n"),
		it.dur, itens::DurabilidadeMax(g_cat, it.tipo, it.nivel, it.exc != 0));
	s += Fmt(Tr(L"Serial %08X", L"Serial %08X", L"Serie %08X", L"Số sê-ri %08X"), it.serial);
	int w, h;
	g_cat.Tamanho(it.tipo, w, h);
	s += Fmt(L"\n%s %d/%d · %dx%d", Tr(L"Item", L"Item", L"Objeto", L"Vật phẩm"), it.Grupo(), it.Indice(), w, h);
	if (g_cat.Carregado() && !g_cat[it.tipo].existe)
		s += Tr(L"\nNot in item(Kor).txt: the GameServer drops it on load.", L"\nNão está no item(Kor).txt: o GameServer descarta ao carregar.",
			L"\nNo está en item(Kor).txt: el GameServer lo descarta al cargar.", L"\nKhông có trong item(Kor).txt: GameServer sẽ bỏ khi tải.");
	return s;
}

//---------------------------------------------------------------------------------------------
// Common queries

// 1 online, 0 offline, -1 error.
int Online(const std::string& conta)
{
	banco::Consulta q(g_db);
	q.Texto(conta);
	if (!q.Executa(L"SELECT ConnectStat FROM MEMB_STAT WHERE memb___id = ?"))
		return -1;
	if (!q.Proxima())
		return 0;
	return q.LeInt(1) == 1 ? 1 : 0;
}

// Next GS serial (WZ_GetItemSerial), or 0 without the procedure.
uint32_t NovoSerial()
{
	if (!g_temSerial)
		return 0;
	banco::Consulta q(g_db);
	if (!q.Executa(L"{CALL WZ_GetItemSerial}"))
		return 0;
	do
	{
		if (q.Proxima())
		{
			const long long v = q.LeInt(1);
			return v > 0 ? (uint32_t)v : 0;
		}
	} while (q.ProximoResultado());
	return 0;
}

// Escapes % _ [ and \ for LIKE ... ESCAPE '\'.
std::string Like(const std::wstring& s)
{
	std::string a = ParaAnsi(s), r = "%";
	for (char c : a)
	{
		if (c == '%' || c == '_' || c == '[' || c == '\\')
			r += '\\';
		r += c;
	}
	return r + "%";
}

// Account/character/password name that the JoinServer accepts: 1 to 10 characters, no spaces and no
// quotes (SQLSyntexCheck and SpaceSyntexCheck, servers/spider-emu/Libs/WzaTool/WzaTool.cpp).
bool NomeValido(const std::wstring& s, size_t max = 10)
{
	if (s.empty() || s.size() > max)
		return false;
	for (wchar_t c : s)
		if (c <= 32 || c >= 127 || c == L'\'' || c == L'"')
			return false;
	return true;
}

//---------------------------------------------------------------------------------------------
// Sidebar, title, buttons, cards

int Pergunta(const std::wstring& titulo, const std::wstring& texto, const std::vector<std::wstring>& botoes, int padrao, int cancelar, bool perigo = false)
{
	std::vector<ui::CampoDlg> nada;
	return ui::Dialogo(g_janela, titulo, texto, nada, botoes, padrao, cancelar, perigo);
}

void Aviso(const std::wstring& titulo, const std::wstring& texto)
{
	Pergunta(titulo, texto, { L"OK" }, 0, 0);
}

bool PendenteTela(Tela t)
{
	switch (t)
	{
	case TELA_CONTAS: return g_c.pendente;
	case TELA_PERSONAGENS: return g_p.pendente;
	case TELA_INVENTARIO: return g_inv.pendente;
	case TELA_BAU: return g_bau.pendente;
	}
	return false;
}

void AtualizaBarra()
{
	if (!g_zui)
		return;
	static std::wstring st[6];
	st[0] = g_totais[0][0] ? g_totais[0] : L"";
	st[1] = g_conta.empty() ? L"" : DeAnsi(g_conta);
	st[2] = g_personagem.empty() ? L"" : DeAnsi(g_personagem);
	st[3] = g_conta.empty() ? L"" : DeAnsi(g_conta);
	const wchar_t* editado = Tr(L"edited", L"editado", L"editado", L"đã sửa");
	ZuiServerItem s[6]{};
	const wchar_t* nomes[4] = { Tr(L"Accounts", L"Contas", L"Cuentas", L"Tài khoản"),
		Tr(L"Characters", L"Personagens", L"Personajes", L"Nhân vật"),
		Tr(L"Inventory", L"Inventário", L"Inventario", L"Hành trang"),
		Tr(L"Vault", L"Baú", L"Baúl", L"Rương") };
	for (int i = 0; i < 4; ++i)
	{
		s[i].name = nomes[i];
		s[i].cmd = CMD_TELA_CONTAS + i;
		s[i].current = (g_tela == i);
		const bool pend = PendenteTela((Tela)i);
		s[i].status = pend ? editado : st[i].c_str();
		s[i].state = pend ? ZUI_STATE_OFF : ZUI_STATE_NONE;
	}
	st[4] = g_db.Conectado() ? L"on" : L"off";
	s[4].name = L"SQL Server";
	s[4].status = st[4].c_str();
	s[4].state = g_db.Conectado() ? ZUI_STATE_ON : ZUI_STATE_OFF;
	s[4].cmd = CMD_CONEXAO;
	const bool tem3d = render::Ativo();
	st[5] = !tem3d ? std::wstring(Tr(L"no client", L"sem cliente", L"sin cliente", L"không có client"))
		: (g_modo3d ? L"3D" : std::wstring(Tr(L"simple", L"simples", L"simple", L"đơn giản")));
	s[5].name = Tr(L"Client (items)", L"Cliente (itens)", L"Cliente (objetos)", L"Client (vật phẩm)");
	s[5].status = st[5].c_str();
	s[5].state = tem3d && g_modo3d ? ZUI_STATE_ON : ZUI_STATE_OFF;
	s[5].cmd = CMD_PASTA_CLIENTE;
	ZuiSetServers(g_zui, s, 6);

	static std::wstring rod1, rod2;
	rod1 = g_db.Conectado() ? g_db.Dados().banco : L"-";
	rod2 = g_db.Conectado() ? (g_db.Dados().host + L" · " + g_db.Driver()) : Tr(L"not connected", L"desconectado", L"desconectado", L"chưa kết nối");
	ZuiSetFooter(g_zui, Tr(L"Database", L"Banco", L"Base", L"CSDL"), rod1.c_str(), rod2.c_str());
	ZuiInvalidate(g_zui);
}

void AtualizaCartoes()
{
	if (!g_zui)
		return;
	if (g_tela != TELA_CONTAS)
	{
		ZuiSetCards(g_zui, nullptr, 0);
		return;
	}
	ZuiCard c[4]{};
	c[0].label = Tr(L"Accounts", L"Contas", L"Cuentas", L"Tài khoản");
	c[1].label = Tr(L"Online now", L"Online agora", L"En línea ahora", L"Đang trực tuyến");
	c[2].label = Tr(L"Banned", L"Banidas", L"Bloqueadas", L"Bị khóa");
	c[3].label = Tr(L"Characters", L"Personagens", L"Personajes", L"Nhân vật");
	for (int i = 0; i < 4; ++i)
		c[i].value = g_totais[i][0] ? g_totais[i] : L"-";
	ZuiSetCards(g_zui, c, 4);
}

void LeTotais()
{
	for (auto& t : g_totais)
		t[0] = 0;
	if (!g_db.Conectado())
		return;
	banco::Consulta q(g_db);
	if (q.Executa(L"SELECT (SELECT COUNT(*) FROM MEMB_INFO), (SELECT COUNT(*) FROM MEMB_STAT WHERE ConnectStat = 1), "
		L"(SELECT COUNT(*) FROM MEMB_INFO WHERE bloc_code <> '0'), (SELECT COUNT(*) FROM Character)") && q.Proxima())
		for (int i = 0; i < 4; ++i)
			swprintf_s(g_totais[i], L"%lld", q.LeInt(i + 1));
}

void AtualizaBotoes()
{
	if (!g_zui)
		return;
	ZuiAction a[3]{};
	int n = 0;
	switch (g_tela)
	{
	case TELA_CONTAS:
		ZuiSetTitle(g_zui, Tr(L"Accounts", L"Contas", L"Cuentas", L"Tài khoản"));
		a[n].label = Tr(L"New account", L"Nova conta", L"Nueva cuenta", L"Tài khoản mới");
		a[n++].cmd = CMD_NOVA_CONTA;
		break;
	case TELA_PERSONAGENS:
		ZuiSetTitle(g_zui, Tr(L"Characters", L"Personagens", L"Personajes", L"Nhân vật"));
		break;
	case TELA_INVENTARIO:
	case TELA_BAU:
		ZuiSetTitle(g_zui, g_tela == TELA_INVENTARIO ? Tr(L"Inventory", L"Inventário", L"Inventario", L"Hành trang") : Tr(L"Vault", L"Baú", L"Baúl", L"Rương"));
		a[n].label = Tr(L"Restore / import", L"Restaurar / importar", L"Restaurar / importar", L"Khôi phục / nhập");
		a[n++].cmd = CMD_RESTAURAR;
		a[n].label = Tr(L"Export", L"Exportar", L"Exportar", L"Xuất");
		a[n++].cmd = CMD_EXPORTAR;
		break;
	}
	a[n].label = Tr(L"Reload", L"Recarregar", L"Recargar", L"Tải lại");
	a[n++].cmd = CMD_ATUALIZAR;
	ZuiSetActions(g_zui, a, n);
	ZuiSetNavCaption(g_zui, Tr(L"EDITOR", L"EDITOR", L"EDITOR", L"TRÌNH SỬA"));
	ZuiSetSubtitle(g_zui, Tr(L"ZoneEditor · accounts and items for the GameServer 0.96.40",
		L"ZoneEditor · contas e itens do GameServer 0.96.40",
		L"ZoneEditor · cuentas y objetos del GameServer 0.96.40",
		L"ZoneEditor · tài khoản và vật phẩm cho GameServer 0.96.40"));
	ZuiSetLogTitle(g_zui, Tr(L"Log", L"Log", L"Registro", L"Nhật ký"));
}

//---------------------------------------------------------------------------------------------
// Layout: positions inside the panels

void Poe(HWND h, int x, int y, int w, int hh)
{
	MoveWindow(h, x, y, w, hh, TRUE);
}

void PoeCampoOuSeletor(HWND h, int x, int y, int w)
{
	wchar_t cls[16];
	GetClassNameW(h, cls, ARRAYSIZE(cls));
	if (_wcsicmp(cls, L"Edit") == 0)
		ui::PoeCampo(h, x, y, w, 32);
	else
		Poe(h, x, y, w, 32);
}

// Label on top, field below (52 px; the next row comes 58 px below).
void PoeRotuloCampo(HWND rot, HWND campo, int x, int y, int w)
{
	Poe(rot, x, y, w, 18);
	PoeCampoOuSeletor(campo, x, y + 20, w);
}

constexpr int kLinha = 58;

std::string TextoLista(HWND lv, int i, int col)
{
	wchar_t b[256] = {};
	ListView_GetItemText(lv, i, col, b, ARRAYSIZE(b));
	return ParaAnsi(b);
}

int InsereLinha(HWND lv, const std::vector<std::wstring>& cols, LPARAM p)
{
	LVITEMW it{};
	it.mask = LVIF_TEXT | LVIF_PARAM;
	it.iItem = ListView_GetItemCount(lv);
	it.pszText = const_cast<wchar_t*>(cols[0].c_str());
	it.lParam = p;
	const int i = ListView_InsertItem(lv, &it);
	for (size_t c = 1; c < cols.size(); ++c)
		ListView_SetItemText(lv, i, (int)c, const_cast<wchar_t*>(cols[c].c_str()));
	return i;
}

void SelecionaLinha(HWND lv, const std::string& texto)
{
	const int n = ListView_GetItemCount(lv);
	for (int i = 0; i < n; ++i)
		if (TextoLista(lv, i, 0) == texto)
		{
			ListView_SetItemState(lv, i, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
			ListView_EnsureVisible(lv, i, FALSE);
			return;
		}
}

std::wstring Num(long long v)
{
	return Fmt(L"%lld", v);
}

void Liga(HWND h, bool sim)
{
	if ((IsWindowEnabled(h) != FALSE) != sim)
		EnableWindow(h, sim);
}

void SomenteLeitura(HWND campo, bool sim)
{
	SendMessageW(campo, EM_SETREADONLY, sim, 0);
	InvalidateRect(GetParent(campo), nullptr, FALSE);
}

// Reads a number from a field within [min, max]. false: warns in the log with the field name.
bool LeNumero(HWND campo, const wchar_t* nome, long long min, long long max, long long& v)
{
	bool ok = false;
	v = ui::Numero(campo, &ok);
	if (!ok || v < min || v > max)
	{
		Log(ZUI_LOG_WARNING, Fmt(Tr(L"%s must be a number from %lld to %lld.", L"%s tem de ser um número de %lld a %lld.",
			L"%s debe ser un número de %lld a %lld.", L"%s phải là số từ %lld đến %lld."), nome, min, max));
		SetFocus(campo);
		return false;
	}
	return true;
}

//---------------------------------------------------------------------------------------------
// Pending changes

bool SalvaConta();
bool SalvaPersonagem();
bool SalvaItens(EditorItens& e);
void EntraTela(Tela t);

bool Salva(Tela t)
{
	switch (t)
	{
	case TELA_CONTAS: return SalvaConta();
	case TELA_PERSONAGENS: return SalvaPersonagem();
	case TELA_INVENTARIO: return SalvaItens(g_inv);
	case TELA_BAU: return SalvaItens(g_bau);
	}
	return false;
}

void Descarta(Tela t)
{
	switch (t)
	{
	case TELA_CONTAS: g_c.pendente = false; g_c.nova = false; break;
	case TELA_PERSONAGENS: g_p.pendente = false; g_p.carregado = false; break;
	case TELA_INVENTARIO: g_inv.pendente = false; g_inv.carregado = false; break;
	case TELA_BAU: g_bau.pendente = false; g_bau.carregado = false; break;
	}
}

const wchar_t* NomeTela(Tela t)
{
	switch (t)
	{
	case TELA_CONTAS: return Tr(L"the account", L"a conta", L"la cuenta", L"tài khoản");
	case TELA_PERSONAGENS: return Tr(L"the character", L"o personagem", L"el personaje", L"nhân vật");
	case TELA_INVENTARIO: return Tr(L"the inventory", L"o inventário", L"el inventario", L"hành trang");
	case TELA_BAU: return Tr(L"the vault", L"o baú", L"el baúl", L"rương");
	}
	return L"";
}

// Asks what to do with the screen's pending change. false: the user canceled (or the save failed).
bool Resolve(Tela t)
{
	if (!PendenteTela(t))
		return true;
	const int r = Pergunta(Tr(L"Unsaved changes", L"Alterações não salvas", L"Cambios sin guardar", L"Thay đổi chưa lưu"),
		Fmt(Tr(L"There are unsaved changes in %s.", L"Há alterações não salvas n%s.", L"Hay cambios sin guardar en %s.", L"Có thay đổi chưa lưu trong %s."),
			NomeTela(t)),
		{ Tr(L"Save", L"Salvar", L"Guardar", L"Lưu"), Tr(L"Discard", L"Descartar", L"Descartar", L"Bỏ"), Tr(L"Cancel", L"Cancelar", L"Cancelar", L"Hủy") }, 0, 2);
	if (r == 0)
		return Salva(t);
	if (r == 1)
	{
		Descarta(t);
		AtualizaBarra();
		return true;
	}
	return false;
}

bool ResolveTudo()
{
	return Resolve(TELA_CONTAS) && Resolve(TELA_PERSONAGENS) && Resolve(TELA_INVENTARIO) && Resolve(TELA_BAU);
}

void MarcaPendente(bool& flag)
{
	if (g_carregando || flag)
		return;
	flag = true;
	AtualizaBarra();
}

// Switches the chosen account (asks about the previous one's inventory and chest).
bool TrocaConta(const std::string& id)
{
	if (id == g_conta)
		return true;
	if (!Resolve(TELA_INVENTARIO) || !Resolve(TELA_BAU) || !Resolve(TELA_PERSONAGENS))
		return false;
	g_conta = id;
	g_personagem.clear();
	g_p.carregado = false;
	g_inv.carregado = false;
	g_bau.carregado = false;
	AtualizaBarra();
	return true;
}

bool TrocaPersonagem(const std::string& nome, const std::string& conta)
{
	if (nome == g_personagem && conta == g_conta)
		return true;
	if (!Resolve(TELA_INVENTARIO))
		return false;
	if (conta != g_conta && !TrocaConta(conta))
		return false;
	g_personagem = nome;
	g_inv.carregado = false;
	AtualizaBarra();
	return true;
}

//---------------------------------------------------------------------------------------------
// Accounts screen

void CriaContas()
{
	TelaContas& c = g_c;
	c.pLista = ui::Painel(g_janela);
	c.rBusca = ui::Rotulo(c.pLista, L"");
	c.eBusca = ui::Campo(c.pLista, ID_C_BUSCA, 0, 50);
	c.lista = ui::Lista(c.pLista, ID_C_LISTA);
	ui::ListaColunaEstado(c.lista, 2);

	c.pForm = ui::Painel(g_janela);
	c.rConta = ui::Rotulo(c.pForm, L"");
	c.eConta = ui::Campo(c.pForm, ID_C_CONTA, ES_READONLY, 10);
	c.rSno = ui::Rotulo(c.pForm, L"");
	c.eSno = ui::Campo(c.pForm, ID_C_SNO, 0, 7);
	c.rEmail = ui::Rotulo(c.pForm, L"");
	c.eEmail = ui::Campo(c.pForm, ID_C_EMAIL, 0, 50);
	c.rSenha = ui::Rotulo(c.pForm, L"");
	c.eSenha = ui::Campo(c.pForm, ID_C_SENHA, ES_PASSWORD, 10);
	c.rSenhaAjuda = ui::Rotulo(c.pForm, L"");
	c.mBanida = ui::Marca(c.pForm, ID_C_BANIDA, L"");
	c.rEstado = ui::Rotulo(c.pForm, L"");
	c.bSalvar = ui::Botao(c.pForm, ID_C_SALVAR, L"", true);
	c.bPersonagens = ui::Botao(c.pForm, ID_C_PERSONAGENS, L"");
	c.bBau = ui::Botao(c.pForm, ID_C_BAU, L"");
	c.bApagar = ui::Botao(c.pForm, ID_C_APAGAR, L"", false, true);
}

void EstadoFormConta()
{
	TelaContas& c = g_c;
	const bool tem = c.nova || !c.atual.id.empty();
	Liga(c.eEmail, tem);
	Liga(c.eSno, tem);
	Liga(c.eSenha, tem && !g_md5);
	Liga(c.mBanida, tem);
	Liga(c.bSalvar, tem);
	Liga(c.bPersonagens, !c.nova && tem);
	Liga(c.bBau, !c.nova && tem);
	Liga(c.bApagar, !c.nova && tem);
	SomenteLeitura(c.eConta, !c.nova);
	SetWindowTextW(c.bSalvar, c.nova ? Tr(L"Create account", L"Criar conta", L"Crear cuenta", L"Tạo tài khoản") : Tr(L"Save", L"Salvar", L"Guardar", L"Lưu"));
	ui::PainelTitulo(c.pForm, c.nova ? Tr(L"New account", L"Nova conta", L"Nueva cuenta", L"Tài khoản mới")
		: (c.atual.id.empty() ? Tr(L"Account", L"Conta", L"Cuenta", L"Tài khoản") : DeAnsi(c.atual.id).c_str()));
	std::wstring estado;
	if (!c.nova && !c.atual.id.empty())
	{
		estado = c.atual.online ? Tr(L"Online", L"Online", L"En línea", L"Trực tuyến") : Tr(L"Offline", L"Offline", L"Desconectada", L"Ngoại tuyến");
		if (!c.atual.ip.empty())
			estado += L" · " + DeAnsi(c.atual.ip);
		if (!c.atual.entrou.empty())
			estado += Fmt(Tr(L" · last login %s", L" · último acesso %s", L" · último acceso %s", L" · đăng nhập %s"), DeAnsi(c.atual.entrou).c_str());
	}
	SetWindowTextW(c.rEstado, estado.c_str());
	SetWindowTextW(c.rSenhaAjuda, g_md5
		? Tr(L"MD5 is on in config.xml: password change is disabled.", L"MD5 ligado no config.xml: troca de senha desligada.",
			L"MD5 activo en config.xml: cambio de contraseña desactivado.", L"Đang bật MD5 trong config.xml: không đổi mật khẩu.")
		: (c.nova ? Tr(L"Required: 1 to 10 characters.", L"Obrigatória: de 1 a 10 caracteres.", L"Obligatoria: de 1 a 10 caracteres.", L"Bắt buộc: 1 đến 10 ký tự.")
			: Tr(L"Empty: keeps the current password.", L"Vazio: mantém a senha atual.", L"Vacío: mantiene la contraseña actual.", L"Để trống: giữ mật khẩu hiện tại.")));
}

void TextosContas()
{
	TelaContas& c = g_c;
	SetWindowTextW(c.rBusca, Tr(L"Search account or e-mail", L"Buscar conta ou e-mail", L"Buscar cuenta o e-mail", L"Tìm tài khoản hoặc e-mail"));
	SetWindowTextW(c.rConta, Tr(L"Account", L"Conta", L"Cuenta", L"Tài khoản"));
	SetWindowTextW(c.rSno, Tr(L"Personal number", L"Nº pessoal", L"Nº personal", L"Số cá nhân"));
	SetWindowTextW(c.rEmail, L"E-mail");
	SetWindowTextW(c.rSenha, Tr(L"New password", L"Nova senha", L"Nueva contraseña", L"Mật khẩu mới"));
	SetWindowTextW(c.mBanida, Tr(L"Banned (bloc_code 1)", L"Banida (bloc_code 1)", L"Bloqueada (bloc_code 1)", L"Bị khóa (bloc_code 1)"));
	SetWindowTextW(c.bPersonagens, Tr(L"Characters", L"Personagens", L"Personajes", L"Nhân vật"));
	SetWindowTextW(c.bBau, Tr(L"Vault", L"Baú", L"Baúl", L"Rương"));
	SetWindowTextW(c.bApagar, Tr(L"Delete", L"Apagar", L"Borrar", L"Xóa"));
	ui::PainelTitulo(c.pLista, Tr(L"Accounts", L"Contas", L"Cuentas", L"Tài khoản"));
	ui::ListaColunas(c.lista, {
		{ Tr(L"Account", L"Conta", L"Cuenta", L"Tài khoản"), 110 },
		{ L"E-mail", 170 },
		{ Tr(L"State", L"Estado", L"Estado", L"Trạng thái"), 110 },
		{ Tr(L"Last login", L"Último acesso", L"Último acceso", L"Đăng nhập cuối"), 130 },
		{ L"IP", 110 } });
	EstadoFormConta();
}

void LayoutContas(const RECT& r)
{
	TelaContas& c = g_c;
	const int wForm = 380;
	Poe(c.pLista, r.left, r.top, r.right - r.left - wForm - 14, r.bottom - r.top);
	Poe(c.pForm, r.right - wForm, r.top, wForm, r.bottom - r.top);
	RECT a;
	GetClientRect(c.pLista, &a);
	PoeRotuloCampo(c.rBusca, c.eBusca, 18, 44, std::min(360, (int)a.right - 36));
	Poe(c.lista, 12, 44 + kLinha + 4, a.right - 24, a.bottom - (44 + kLinha + 4) - 12);

	GetClientRect(c.pForm, &a);
	const int x = 18, w = a.right - 36, meia = (w - 14) / 2;
	PoeRotuloCampo(c.rConta, c.eConta, x, 44, meia);
	PoeRotuloCampo(c.rSno, c.eSno, x + meia + 14, 44, meia);
	PoeRotuloCampo(c.rEmail, c.eEmail, x, 44 + kLinha, w);
	PoeRotuloCampo(c.rSenha, c.eSenha, x, 44 + kLinha * 2, w);
	Poe(c.rSenhaAjuda, x, 44 + kLinha * 3 - 4, w, 18);
	Poe(c.mBanida, x, 44 + kLinha * 3 + 20, w, 24);
	Poe(c.rEstado, x, 44 + kLinha * 3 + 50, w, 18);
	const int yb = a.bottom - 18 - 34;
	const int tres = (w - 16) / 3;
	Poe(c.bPersonagens, x, yb, tres, 34);
	Poe(c.bBau, x + tres + 8, yb, tres, 34);
	Poe(c.bApagar, x + (tres + 8) * 2, yb, w - (tres + 8) * 2, 34);
	Poe(c.bSalvar, x, yb - 8 - 34, w, 34);
}

void LimpaFormConta()
{
	g_carregando = true;
	g_c.atual = Conta();
	ui::Texto(g_c.eConta, L"");
	ui::Texto(g_c.eEmail, L"");
	ui::Texto(g_c.eSno, L"");
	ui::Texto(g_c.eSenha, L"");
	ui::Marca(g_c.mBanida, false);
	g_carregando = false;
	g_c.pendente = false;
	EstadoFormConta();
}

bool LeConta(const std::string& id, Conta& c)
{
	banco::Consulta q(g_db);
	q.Texto(id);
	if (!q.Executa(L"SELECT i.memb___id, i.mail_addr, i.sno__numb, i.bloc_code, s.ConnectStat, s.IP, "
		L"CONVERT(varchar(16), s.ConnectTM, 120), CONVERT(varchar(16), s.DisConnectTM, 120) "
		L"FROM MEMB_INFO i LEFT JOIN MEMB_STAT s ON s.memb___id = i.memb___id WHERE i.memb___id = ?"))
	{
		LogErroBanco(L"MEMB_INFO");
		return false;
	}
	if (!q.Proxima())
		return false;
	c = Conta();
	c.id = q.LeTexto(1);
	c.email = q.LeTexto(2);
	c.sno = q.LeTexto(3);
	const std::string bloc = q.LeTexto(4);
	c.banida = !bloc.empty() && bloc != "0";
	c.online = q.LeInt(5) == 1 ? 1 : 0;
	c.ip = q.LeTexto(6);
	c.entrou = q.LeTexto(7);
	c.saiu = q.LeTexto(8);
	return true;
}

void CarregaConta(const std::string& id)
{
	Conta c;
	if (!LeConta(id, c))
	{
		LimpaFormConta();
		return;
	}
	g_carregando = true;
	g_c.atual = c;
	g_c.nova = false;
	ui::Texto(g_c.eConta, DeAnsi(c.id));
	ui::Texto(g_c.eEmail, DeAnsi(c.email));
	ui::Texto(g_c.eSno, DeAnsi(c.sno));
	ui::Texto(g_c.eSenha, L"");
	ui::Marca(g_c.mBanida, c.banida);
	g_carregando = false;
	g_c.pendente = false;
	EstadoFormConta();
}

void ListaContas()
{
	if (!g_db.Conectado())
		return;
	const std::wstring busca = ui::Texto(g_c.eBusca);
	banco::Consulta q(g_db);
	q.Texto(busca.empty() ? "" : "x").Texto(Like(busca)).Texto(Like(busca));
	if (!q.Executa(L"SELECT TOP 1000 i.memb___id, i.mail_addr, i.bloc_code, s.ConnectStat, CONVERT(varchar(16), s.ConnectTM, 120), s.IP "
		L"FROM MEMB_INFO i LEFT JOIN MEMB_STAT s ON s.memb___id = i.memb___id "
		L"WHERE ? = '' OR i.memb___id LIKE ? ESCAPE '\\' OR i.mail_addr LIKE ? ESCAPE '\\' ORDER BY i.memb___id"))
	{
		LogErroBanco(L"MEMB_INFO");
		return;
	}
	g_carregando = true;
	SendMessageW(g_c.lista, WM_SETREDRAW, FALSE, 0);
	ListView_DeleteAllItems(g_c.lista);
	while (q.Proxima())
	{
		const std::string id = q.LeTexto(1), email = q.LeTexto(2), bloc = q.LeTexto(3);
		const bool online = q.LeInt(4) == 1;
		const std::string quando = q.LeTexto(5), ip = q.LeTexto(6);
		const bool banida = !bloc.empty() && bloc != "0";
		std::wstring estado = banida ? Tr(L"banned", L"banida", L"bloqueada", L"bị khóa") : L"";
		if (online)
			estado += std::wstring(estado.empty() ? L"" : L" · ") + Tr(L"online", L"online", L"en línea", L"trực tuyến");
		else if (!banida)
			estado = Tr(L"offline", L"offline", L"desconectada", L"ngoại tuyến");
		InsereLinha(g_c.lista, { DeAnsi(id), DeAnsi(email), estado, DeAnsi(quando), DeAnsi(ip) }, banida ? 3 : (online ? 1 : 0));
	}
	SelecionaLinha(g_c.lista, g_conta);
	SendMessageW(g_c.lista, WM_SETREDRAW, TRUE, 0);
	g_carregando = false;
}

void NovaConta()
{
	if (!Resolve(TELA_CONTAS))
		return;
	if (g_md5)
	{
		Aviso(Tr(L"New account", L"Nova conta", L"Nueva cuenta", L"Tài khoản mới"),
			Tr(L"MD5 is on in the JoinServer (config.xml). The password would have to be stored as the JoinServer's MD5 hash, and the MEMB_INFO of this database keeps it as text: create the account another way.",
				L"O MD5 está ligado no JoinServer (config.xml). A senha teria de ir como o hash MD5 do JoinServer, e o MEMB_INFO deste banco guarda texto: crie a conta por outro meio.",
				L"MD5 está activo en el JoinServer (config.xml). La contraseña tendría que ir como el hash MD5 del JoinServer y el MEMB_INFO de esta base guarda texto: crea la cuenta por otro medio.",
				L"JoinServer đang bật MD5 (config.xml). Mật khẩu phải lưu bằng hàm băm MD5 của JoinServer, còn MEMB_INFO của CSDL này lưu dạng chữ: hãy tạo tài khoản cách khác."));
		return;
	}
	ListView_SetItemState(g_c.lista, -1, 0, LVIS_SELECTED);
	LimpaFormConta();
	g_c.nova = true;
	g_carregando = true;
	ui::Texto(g_c.eSno, L"1111111");
	g_carregando = false;
	EstadoFormConta();
	SetFocus(g_c.eConta);
}

bool SalvaConta()
{
	TelaContas& c = g_c;
	if (!c.nova && c.atual.id.empty())
		return true;
	const std::wstring wId = ui::Texto(c.eConta), wEmail = ui::Texto(c.eEmail), wSno = ui::Texto(c.eSno);
	std::wstring wSenha = ui::Texto(c.eSenha);
	const bool banida = ui::Marcado(c.mBanida);
	if (c.nova && !NomeValido(wId))
	{
		Log(ZUI_LOG_WARNING, Tr(L"Account: 1 to 10 characters, no spaces or quotes.", L"Conta: de 1 a 10 caracteres, sem espaço nem aspas.",
			L"Cuenta: de 1 a 10 caracteres, sin espacios ni comillas.", L"Tài khoản: 1 đến 10 ký tự, không dấu cách, không dấu nháy."));
		SetFocus(c.eConta);
		return false;
	}
	if ((c.nova || !wSenha.empty()) && !NomeValido(wSenha))
	{
		Log(ZUI_LOG_WARNING, Tr(L"Password: 1 to 10 characters, no spaces or quotes.", L"Senha: de 1 a 10 caracteres, sem espaço nem aspas.",
			L"Contraseña: de 1 a 10 caracteres, sin espacios ni comillas.", L"Mật khẩu: 1 đến 10 ký tự, không dấu cách, không dấu nháy."));
		SetFocus(c.eSenha);
		return false;
	}
	if (wSno.empty() || wSno.size() > 7 || ParaAnsi(wEmail).size() > 50)
	{
		Log(ZUI_LOG_WARNING, Tr(L"Personal number: 1 to 7 characters; e-mail: up to 50.", L"Nº pessoal: de 1 a 7 caracteres; e-mail: até 50.",
			L"Nº personal: de 1 a 7 caracteres; e-mail: hasta 50.", L"Số cá nhân: 1 đến 7 ký tự; e-mail: tối đa 50."));
		return false;
	}
	const std::string id = c.nova ? ParaAnsi(wId) : c.atual.id;
	const std::string senha = ParaAnsi(wSenha);
	SecureZeroMemory(&wSenha[0], wSenha.size() * sizeof(wchar_t));
	bool ok;
	if (c.nova)
	{
		Conta existe;
		if (LeConta(id, existe))
		{
			Log(ZUI_LOG_WARNING, Fmt(Tr(L"The account %s already exists.", L"A conta %s já existe.", L"La cuenta %s ya existe.", L"Tài khoản %s đã tồn tại."), wId.c_str()));
			return false;
		}
		banco::Consulta q(g_db);
		q.Texto(id).Texto(senha).Texto(ParaAnsi(wSno));
		if (wEmail.empty()) q.Nulo(); else q.Texto(ParaAnsi(wEmail));
		q.Texto(banida ? "1" : "0");
		ok = q.Executa(L"INSERT INTO MEMB_INFO (memb___id, memb__pwd, sno__numb, mail_addr, bloc_code) VALUES (?, ?, ?, ?, ?)");
		if (!ok)
		{
			LogErroBanco(L"INSERT MEMB_INFO");
			return false;
		}
		Log(ZUI_LOG_EVENT, Fmt(Tr(L"Account %s created.", L"Conta %s criada.", L"Cuenta %s creada.", L"Đã tạo tài khoản %s."), wId.c_str()), true);
	}
	else
	{
		const int on = Online(id);
		if (on == 1)
		{
			const int r = Pergunta(Tr(L"Account online", L"Conta online", L"Cuenta en línea", L"Tài khoản đang trực tuyến"),
				Tr(L"This account is online. Account data (e-mail, number, password, ban) is read by the JoinServer at login, so it is safe to save; a ban takes effect on the next login.",
					L"Esta conta está online. Os dados da conta (e-mail, número, senha, banimento) são lidos pelo JoinServer no login, então gravar é seguro; o banimento vale no próximo login.",
					L"Esta cuenta está en línea. Los datos de la cuenta (e-mail, número, contraseña, bloqueo) los lee el JoinServer al iniciar sesión, así que guardar es seguro; el bloqueo vale en el próximo inicio.",
					L"Tài khoản đang trực tuyến. Dữ liệu tài khoản (e-mail, số, mật khẩu, khóa) được JoinServer đọc khi đăng nhập nên lưu an toàn; khóa có hiệu lực ở lần đăng nhập sau."),
				{ Tr(L"Save anyway", L"Gravar mesmo assim", L"Guardar igualmente", L"Vẫn lưu"), Tr(L"Cancel", L"Cancelar", L"Cancelar", L"Hủy") }, 1, 1);
			if (r != 0)
				return false;
		}
		banco::Consulta q(g_db);
		if (wEmail.empty()) q.Nulo(); else q.Texto(ParaAnsi(wEmail));
		q.Texto(ParaAnsi(wSno)).Texto(banida ? "1" : "0");
		if (!senha.empty())
			q.Texto(senha);
		q.Texto(id);
		ok = q.Executa(senha.empty()
			? L"UPDATE MEMB_INFO SET mail_addr = ?, sno__numb = ?, bloc_code = ? WHERE memb___id = ?"
			: L"UPDATE MEMB_INFO SET mail_addr = ?, sno__numb = ?, bloc_code = ?, memb__pwd = ? WHERE memb___id = ?");
		if (!ok)
		{
			LogErroBanco(L"UPDATE MEMB_INFO");
			return false;
		}
		std::vector<std::wstring> mudou;
		if (ParaAnsi(wEmail) != c.atual.email)
			mudou.push_back(L"e-mail");
		if (ParaAnsi(wSno) != c.atual.sno)
			mudou.push_back(Tr(L"personal number", L"nº pessoal", L"nº personal", L"số cá nhân"));
		if (banida != c.atual.banida)
			mudou.push_back(banida ? Tr(L"banned", L"banida", L"bloqueada", L"khóa") : Tr(L"unbanned", L"desbanida", L"desbloqueada", L"mở khóa"));
		if (!senha.empty())
			mudou.push_back(Tr(L"password changed", L"senha trocada", L"contraseña cambiada", L"đổi mật khẩu"));
		std::wstring lista;
		for (const std::wstring& m : mudou)
			lista += (lista.empty() ? L"" : L", ") + m;
		Log(ZUI_LOG_EVENT, Fmt(Tr(L"Account %s saved: %s.", L"Conta %s gravada: %s.", L"Cuenta %s guardada: %s.", L"Đã lưu tài khoản %s: %s."),
			DeAnsi(id).c_str(), lista.empty() ? Tr(L"no change", L"nada mudou", L"sin cambios", L"không đổi") : lista.c_str()), true);
	}
	c.nova = false;
	c.pendente = false;
	g_conta = id;
	LeTotais();
	AtualizaCartoes();
	ListaContas();
	CarregaConta(id);
	AtualizaBarra();
	return true;
}

// Characters of the account (name).
std::vector<std::string> PersonagensDe(const std::string& conta)
{
	std::vector<std::string> v;
	banco::Consulta q(g_db);
	q.Texto(conta);
	if (q.Executa(L"SELECT Name FROM Character WHERE AccountID = ? ORDER BY Name"))
		while (q.Proxima())
			v.push_back(q.LeTexto(1));
	return v;
}

// Stores a blob in backup\. Returns the path (empty: failed).
std::wstring Backup(const wchar_t* tipo, const std::string& dono, const std::vector<uint8_t>& blob)
{
	// Milliseconds in the name and a suffix if it already exists: two saves in the same second
	// must not overwrite the first backup.
	SYSTEMTIME t;
	GetLocalTime(&t);
	const std::wstring base = PastaBackup() + L"\\" + Agora(true) + Fmt(L"%03d", t.wMilliseconds) + L"-" + tipo + L"-" + NomeArquivo(dono);
	std::wstring caminho = base + L".bin";
	for (int n = 2; GetFileAttributesW(caminho.c_str()) != INVALID_FILE_ATTRIBUTES; ++n)
	{
		if (n > 999)
			return L"";
		caminho = base + Fmt(L"-%d", n) + L".bin";
	}
	return GravaArquivo(caminho, blob) ? caminho : L"";
}

// Backup of the blob column (first column of sql, one ? = chave) before deleting.
// false: could not read or write the backup (the caller must not delete anything).
bool BackupColuna(const wchar_t* sql, const wchar_t* tipo, const std::string& chave)
{
	banco::Consulta q(g_db);
	q.Texto(chave);
	if (!q.Executa(sql))
	{
		LogErroBanco(tipo);
		return false;
	}
	if (!q.Proxima())
		return true;
	bool nulo = true;
	const std::vector<uint8_t> b = q.LeBinario(1, &nulo);
	if (nulo)
		return true;
	const std::wstring arq = Backup(tipo, chave, b);
	if (arq.empty())
	{
		Log(ZUI_LOG_ERROR, Fmt(Tr(L"Could not write the backup of %s (%s) next to the exe.", L"Não deu para gravar o backup de %s (%s) ao lado do exe.",
			L"No se pudo grabar la copia de %s (%s) junto al exe.", L"Không ghi được bản sao lưu %s (%s) cạnh exe."), DeAnsi(chave).c_str(), tipo), true);
		return false;
	}
	Log(ZUI_LOG_NORMAL, L"Backup: " + arq, true);
	return true;
}

// Opens a transaction. false: could not (logged; nothing was done).
bool IniciaTransacao()
{
	if (g_db.Inicia())
		return true;
	LogErroBanco(L"BEGIN TRANSACTION");
	g_db.Fim(false);
	return false;
}

// Closes the transaction: commit if ok, otherwise rollback. Returns true only if it was committed.
bool FimTransacao(bool ok)
{
	if (!ok)
	{
		if (!g_db.Fim(false))
			LogErroBanco(L"ROLLBACK");
		return false;
	}
	if (g_db.Fim(true))
		return true;
	LogErroBanco(L"COMMIT");
	return false;
}

// Guild the character is master of (empty: none).
std::string GuildDoMestre(const std::string& nome)
{
	if (!g_temGuild)
		return "";
	banco::Consulta q(g_db);
	q.Texto(nome);
	if (q.Executa(L"SELECT G_Name FROM Guild WHERE G_Master = ?") && q.Proxima())
		return q.LeTexto(1);
	return "";
}

// Deletes the character's rows in the tables that point to it and its own row. Inside a
// transaction opened by the caller.
bool ApagaLinhasPersonagem(const std::string& nome)
{
	struct { const wchar_t* tabela; const wchar_t* sql; } kTabs[] = {
		{ L"GuildMember", L"DELETE FROM GuildMember WHERE Name = ?" },
		{ L"OptionData", L"DELETE FROM OptionData WHERE Name = ?" },
		{ L"EVENT_INFO", L"DELETE FROM EVENT_INFO WHERE CharacterName = ?" },
		{ L"Character", L"DELETE FROM Character WHERE Name = ?" },
	};
	for (const auto& t : kTabs)
	{
		if (!g_db.TabelaExiste(t.tabela))
			continue;
		banco::Consulta q(g_db);
		q.Texto(nome);
		if (!q.Executa(t.sql))
		{
			LogErroBanco(t.tabela);
			return false;
		}
	}
	return true;
}

void ApagaConta()
{
	TelaContas& c = g_c;
	if (c.atual.id.empty())
		return;
	const std::wstring wId = DeAnsi(c.atual.id);
	const std::vector<std::string> pers = PersonagensDe(c.atual.id);
	std::vector<ui::CampoDlg> campos(1);
	campos[0].rotulo = Fmt(Tr(L"Type %s to confirm", L"Digite %s para confirmar", L"Escribe %s para confirmar", L"Nhập %s để xác nhận"), wId.c_str());
	campos[0].limite = 10;
	const int r = ui::Dialogo(g_janela, Tr(L"Delete account", L"Apagar conta", L"Borrar cuenta", L"Xóa tài khoản"),
		Fmt(Tr(L"Deletes the account %s, its %d character(s), the vault, AccountCharacter and MEMB_STAT. The inventories and the vault go to backup\\ first.",
			L"Apaga a conta %s, os %d personagem(ns), o baú, o AccountCharacter e o MEMB_STAT. Os inventários e o baú vão antes para backup\\.",
			L"Borra la cuenta %s, sus %d personaje(s), el baúl, AccountCharacter y MEMB_STAT. Los inventarios y el baúl van antes a backup\\.",
			L"Xóa tài khoản %s, %d nhân vật, rương, AccountCharacter và MEMB_STAT. Hành trang và rương được sao lưu vào backup\\ trước."), wId.c_str(), (int)pers.size()),
		campos, { Tr(L"Delete", L"Apagar", L"Borrar", L"Xóa"), Tr(L"Cancel", L"Cancelar", L"Cancelar", L"Hủy") }, 0, 1, true);
	if (r != 0)
		return;
	if (campos[0].valor != wId)
	{
		Log(ZUI_LOG_WARNING, Tr(L"The name did not match: nothing was deleted.", L"O nome não bateu: nada foi apagado.",
			L"El nombre no coincide: no se borró nada.", L"Tên không khớp: không xóa gì."));
		return;
	}
	if (Online(c.atual.id) != 0)
	{
		Aviso(Tr(L"Delete account", L"Apagar conta", L"Borrar cuenta", L"Xóa tài khoản"),
			Tr(L"The account is online (or its state could not be read). Disconnect it first.", L"A conta está online (ou não deu para ler o estado). Desconecte antes.",
				L"La cuenta está en línea (o no se pudo leer el estado). Desconéctala antes.", L"Tài khoản đang trực tuyến (hoặc không đọc được trạng thái). Hãy ngắt kết nối trước."));
		return;
	}
	for (const std::string& p : pers)
	{
		const std::string g = GuildDoMestre(p);
		if (!g.empty())
		{
			Aviso(Tr(L"Delete account", L"Apagar conta", L"Borrar cuenta", L"Xóa tài khoản"),
				Fmt(Tr(L"%s is the master of the guild %s. Disband the guild in the game first.", L"%s é mestre da guild %s. Desfaça a guild no jogo antes.",
					L"%s es maestro del guild %s. Disuelve el guild en el juego antes.", L"%s là chủ guild %s. Hãy giải tán guild trong game trước."),
					DeAnsi(p).c_str(), DeAnsi(g).c_str()));
			return;
		}
	}
	// Backups: if any fails, nothing is deleted.
	bool backupOk = true;
	for (const std::string& p : pers)
		backupOk = backupOk && BackupColuna(L"SELECT Inventory FROM Character WHERE Name = ?", L"inv", p);
	backupOk = backupOk && (!g_db.TabelaExiste(L"warehouse") || BackupColuna(L"SELECT Items FROM warehouse WHERE AccountID = ?", L"bau", c.atual.id));
	if (!backupOk)
	{
		Aviso(Tr(L"Delete account", L"Apagar conta", L"Borrar cuenta", L"Xóa tài khoản"),
			Tr(L"The backup failed: nothing was deleted.", L"O backup falhou: nada foi apagado.", L"La copia falló: no se borró nada.", L"Sao lưu thất bại: không xóa gì."));
		return;
	}
	if (!IniciaTransacao())
	{
		Log(ZUI_LOG_ERROR, Tr(L"Account not deleted.", L"Conta não apagada.", L"Cuenta no borrada.", L"Chưa xóa tài khoản."), true);
		return;
	}
	bool ok = true;
	for (const std::string& p : pers)
		ok = ok && ApagaLinhasPersonagem(p);
	struct { const wchar_t* tabela; const wchar_t* sql; } kTabs[] = {
		{ L"EVENT_INFO", L"DELETE FROM EVENT_INFO WHERE AccountID = ?" },
		{ L"AccountCharacter", L"DELETE FROM AccountCharacter WHERE Id = ?" },
		{ L"warehouse", L"DELETE FROM warehouse WHERE AccountID = ?" },
		{ L"MEMB_STAT", L"DELETE FROM MEMB_STAT WHERE memb___id = ?" },
		{ L"MEMB_INFO", L"DELETE FROM MEMB_INFO WHERE memb___id = ?" },
	};
	for (const auto& t : kTabs)
	{
		if (!ok)
			break;
		if (!g_db.TabelaExiste(t.tabela))
			continue;
		banco::Consulta q(g_db);
		q.Texto(c.atual.id);
		ok = q.Executa(t.sql);
		if (!ok)
			LogErroBanco(t.tabela);
	}
	if (!FimTransacao(ok))
	{
		Log(ZUI_LOG_ERROR, Tr(L"Account not deleted (rolled back).", L"Conta não apagada (desfeito).", L"Cuenta no borrada (deshecho).", L"Chưa xóa tài khoản (đã hoàn tác)."), true);
		return;
	}
	Log(ZUI_LOG_EVENT, Fmt(Tr(L"Account %s deleted with %d character(s).", L"Conta %s apagada com %d personagem(ns).",
		L"Cuenta %s borrada con %d personaje(s).", L"Đã xóa tài khoản %s cùng %d nhân vật."), wId.c_str(), (int)pers.size()), true);
	g_conta.clear();
	g_personagem.clear();
	g_p.carregado = g_inv.carregado = g_bau.carregado = false;
	LimpaFormConta();
	LeTotais();
	AtualizaCartoes();
	ListaContas();
	AtualizaBarra();
}

//---------------------------------------------------------------------------------------------
// Characters screen

void CriaPersonagens()
{
	TelaPersonagens& p = g_p;
	p.pLista = ui::Painel(g_janela);
	p.rBusca = ui::Rotulo(p.pLista, L"");
	p.eBusca = ui::Campo(p.pLista, ID_P_BUSCA, 0, 10);
	p.lista = ui::Lista(p.pLista, ID_P_LISTA);
	ui::ListaColunaEstado(p.lista, 5);

	HWND f = p.pForm = ui::Painel(g_janela);
	auto campo = [f](HWND& rot, HWND& c, int id, DWORD estilo, int lim) {
		rot = ui::Rotulo(f, L"");
		c = ui::Campo(f, id, estilo, lim);
	};
	campo(p.rNome, p.eNome, ID_P_NOME, ES_READONLY, 10);
	campo(p.rConta, p.eConta, ID_P_CONTA, ES_READONLY, 10);
	campo(p.rGuild, p.eGuild, ID_P_GUILD, ES_READONLY, 8);
	p.rClasse = ui::Rotulo(f, L"");
	p.sClasse = ui::Seletor(f, ID_P_CLASSE);
	campo(p.rNivel, p.eNivel, ID_P_NIVEL, ES_NUMBER, 3);
	campo(p.rPontos, p.ePontos, ID_P_PONTOS, ES_NUMBER, 10);
	campo(p.rExp, p.eExp, ID_P_EXP, ES_NUMBER, 10);
	campo(p.rZen, p.eZen, ID_P_ZEN, ES_NUMBER, 10);
	campo(p.rFor, p.eFor, ID_P_FOR, ES_NUMBER, 5);
	campo(p.rAgi, p.eAgi, ID_P_AGI, ES_NUMBER, 5);
	campo(p.rVit, p.eVit, ID_P_VIT, ES_NUMBER, 5);
	campo(p.rEne, p.eEne, ID_P_ENE, ES_NUMBER, 5);
	campo(p.rPkNivel, p.ePkNivel, ID_P_PKNIVEL, ES_NUMBER, 3);
	campo(p.rPkCont, p.ePkCont, ID_P_PKCONT, ES_NUMBER, 6);
	p.rMapa = ui::Rotulo(f, L"");
	p.sMapa = ui::Seletor(f, ID_P_MAPA);
	campo(p.rX, p.eX, ID_P_X, ES_NUMBER, 3);
	campo(p.rY, p.eY, ID_P_Y, ES_NUMBER, 3);
	p.mBloq = ui::Marca(f, ID_P_BLOQ, L"");
	p.mTrava = ui::Marca(f, ID_P_TRAVA, L"");
	p.mGm = ui::Marca(f, ID_P_GM, L"");
	p.bSalvar = ui::Botao(f, ID_P_SALVAR, L"", true);
	p.bLorencia = ui::Botao(f, ID_P_LORENCIA, L"");
	p.bZeraPk = ui::Botao(f, ID_P_ZERAPK, L"");
	p.bInventario = ui::Botao(f, ID_P_INVENTARIO, L"");
	p.bApagar = ui::Botao(f, ID_P_APAGAR, L"", false, true);
}

void OpcoesClasse(int atual)
{
	static const int kClasses[] = { 0, 1, 16, 17, 32, 33, 48 };
	std::vector<ui::Opcao> v;
	bool tem = false;
	for (int c : kClasses)
	{
		v.push_back({ NomeClasse(c), c });
		tem = tem || c == atual;
	}
	if (!tem)
		v.push_back({ NomeClasse(atual), atual });
	ui::SeletorItens(g_p.sClasse, v);
	ui::SeletorValor(g_p.sClasse, atual);
}

void OpcoesMapa(int atual)
{
	std::vector<ui::Opcao> v;
	for (int m = 0; m < kMapas; ++m)
		v.push_back({ Fmt(L"%d · %s", m, NomeMapa(m).c_str()), m });
	if (atual < 0 || atual >= kMapas)
		v.push_back({ Fmt(L"%d · %s", atual, NomeMapa(atual).c_str()), atual });
	ui::SeletorItens(g_p.sMapa, v);
	ui::SeletorValor(g_p.sMapa, atual);
}

void EstadoFormPersonagem()
{
	TelaPersonagens& p = g_p;
	const bool tem = p.carregado;
	for (HWND h : { p.sClasse, p.eNivel, p.ePontos, p.eExp, p.eZen, p.eFor, p.eAgi, p.eVit, p.eEne, p.sMapa, p.eX, p.eY,
		p.ePkNivel, p.ePkCont, p.mBloq, p.mTrava, p.mGm, p.bSalvar, p.bLorencia, p.bZeraPk, p.bInventario, p.bApagar })
		Liga(h, tem);
	ui::PainelTitulo(p.pForm, tem ? DeAnsi(p.atual.nome).c_str() : Tr(L"Character", L"Personagem", L"Personaje", L"Nhân vật"));
}

void TextosPersonagens()
{
	TelaPersonagens& p = g_p;
	SetWindowTextW(p.rBusca, Tr(L"Search a character in the whole database", L"Buscar personagem em todo o banco",
		L"Buscar personaje en toda la base", L"Tìm nhân vật trong toàn bộ CSDL"));
	SetWindowTextW(p.rNome, Tr(L"Name", L"Nome", L"Nombre", L"Tên"));
	SetWindowTextW(p.rConta, Tr(L"Account", L"Conta", L"Cuenta", L"Tài khoản"));
	SetWindowTextW(p.rGuild, L"Guild");
	SetWindowTextW(p.rClasse, Tr(L"Class", L"Classe", L"Clase", L"Lớp"));
	SetWindowTextW(p.rNivel, Fmt(Tr(L"Level (1-%d)", L"Nível (1-%d)", L"Nivel (1-%d)", L"Cấp (1-%d)"), kNivelMax).c_str());
	SetWindowTextW(p.rPontos, Tr(L"Points", L"Pontos", L"Puntos", L"Điểm"));
	SetWindowTextW(p.rExp, Tr(L"Experience", L"Experiência", L"Experiencia", L"Kinh nghiệm"));
	SetWindowTextW(p.rZen, L"Zen");
	SetWindowTextW(p.rFor, Tr(L"Strength", L"Força", L"Fuerza", L"Sức mạnh"));
	SetWindowTextW(p.rAgi, Tr(L"Agility", L"Agilidade", L"Agilidad", L"Nhanh nhẹn"));
	SetWindowTextW(p.rVit, Tr(L"Vitality", L"Vitalidade", L"Vitalidad", L"Thể lực"));
	SetWindowTextW(p.rEne, Tr(L"Energy", L"Energia", L"Energía", L"Năng lượng"));
	SetWindowTextW(p.rPkNivel, Tr(L"PK level (3 normal)", L"Nível PK (3 normal)", L"Nivel PK (3 normal)", L"Cấp PK (3 bình thường)"));
	SetWindowTextW(p.rPkCont, Tr(L"PK count", L"Contagem PK", L"Conteo PK", L"Số lần PK"));
	SetWindowTextW(p.rMapa, Tr(L"Map", L"Mapa", L"Mapa", L"Bản đồ"));
	SetWindowTextW(p.rX, L"X");
	SetWindowTextW(p.rY, L"Y");
	SetWindowTextW(p.mBloq, Tr(L"Blocked (0x01)", L"Bloqueado (0x01)", L"Bloqueado (0x01)", L"Bị khóa (0x01)"));
	SetWindowTextW(p.mTrava, Tr(L"Items locked (0x02)", L"Itens travados (0x02)", L"Bloq. objetos (0x02)", L"Khóa vật phẩm (0x02)"));
	SetWindowTextW(p.mGm, L"GM (0x08)");
	SetWindowTextW(p.bSalvar, Tr(L"Save", L"Salvar", L"Guardar", L"Lưu"));
	SetWindowTextW(p.bLorencia, Tr(L"Move to Lorencia", L"Mover para Lorencia", L"Mover a Lorencia", L"Về Lorencia"));
	SetWindowTextW(p.bZeraPk, Tr(L"Clear PK", L"Zerar PK", L"Borrar PK", L"Xóa PK"));
	SetWindowTextW(p.bInventario, Tr(L"Inventory", L"Inventário", L"Inventario", L"Hành trang"));
	SetWindowTextW(p.bApagar, Tr(L"Delete", L"Apagar", L"Borrar", L"Xóa"));
	ui::ListaColunas(p.lista, {
		{ Tr(L"Name", L"Nome", L"Nombre", L"Tên"), 110 },
		{ Tr(L"Account", L"Conta", L"Cuenta", L"Tài khoản"), 100 },
		{ Tr(L"Level", L"Nível", L"Nivel", L"Cấp"), 70 },
		{ Tr(L"Class", L"Classe", L"Clase", L"Lớp"), 120 },
		{ Tr(L"Map", L"Mapa", L"Mapa", L"Bản đồ"), 110 },
		{ Tr(L"State", L"Estado", L"Estado", L"Trạng thái"), 90 } });
	OpcoesClasse(g_p.atual.classe);
	OpcoesMapa(g_p.atual.mapa);
	EstadoFormPersonagem();
}

void LayoutPersonagens(const RECT& r)
{
	TelaPersonagens& p = g_p;
	const int wForm = std::min(580, (int)(r.right - r.left) * 55 / 100);
	Poe(p.pLista, r.left, r.top, r.right - r.left - wForm - 14, r.bottom - r.top);
	Poe(p.pForm, r.right - wForm, r.top, wForm, r.bottom - r.top);
	RECT a;
	GetClientRect(p.pLista, &a);
	PoeRotuloCampo(p.rBusca, p.eBusca, 18, 44, std::min(360, (int)a.right - 36));
	Poe(p.lista, 12, 44 + kLinha + 4, a.right - 24, a.bottom - (44 + kLinha + 4) - 12);

	GetClientRect(p.pForm, &a);
	const int x = 18, w = a.right - 36, c = (w - 28) / 3;
	auto col = [&](int i) { return x + i * (c + 14); };
	int y = 44;
	PoeRotuloCampo(p.rNome, p.eNome, col(0), y, c);
	PoeRotuloCampo(p.rConta, p.eConta, col(1), y, c);
	PoeRotuloCampo(p.rGuild, p.eGuild, col(2), y, c);
	y += kLinha;
	PoeRotuloCampo(p.rClasse, p.sClasse, col(0), y, c);
	PoeRotuloCampo(p.rNivel, p.eNivel, col(1), y, c);
	PoeRotuloCampo(p.rPontos, p.ePontos, col(2), y, c);
	y += kLinha;
	PoeRotuloCampo(p.rExp, p.eExp, col(0), y, c);
	PoeRotuloCampo(p.rZen, p.eZen, col(1), y, c);
	PoeRotuloCampo(p.rPkCont, p.ePkCont, col(2), y, c);
	y += kLinha;
	PoeRotuloCampo(p.rFor, p.eFor, col(0), y, c);
	PoeRotuloCampo(p.rAgi, p.eAgi, col(1), y, c);
	PoeRotuloCampo(p.rVit, p.eVit, col(2), y, c);
	y += kLinha;
	PoeRotuloCampo(p.rEne, p.eEne, col(0), y, c);
	PoeRotuloCampo(p.rPkNivel, p.ePkNivel, col(1), y, c);
	y += kLinha;
	PoeRotuloCampo(p.rMapa, p.sMapa, col(0), y, c);
	PoeRotuloCampo(p.rX, p.eX, col(1), y, c);
	PoeRotuloCampo(p.rY, p.eY, col(2), y, c);
	y += kLinha + 4;
	Poe(p.mBloq, col(0), y, c, 24);
	Poe(p.mTrava, col(1), y, c, 24);
	Poe(p.mGm, col(2), y, c, 24);
	const int yb = a.bottom - 18 - 34;
	Poe(p.bInventario, col(0), yb, c, 34);
	Poe(p.bZeraPk, col(1), yb, c, 34);
	Poe(p.bApagar, col(2), yb, c, 34);
	Poe(p.bSalvar, col(0), yb - 42, c, 34);
	Poe(p.bLorencia, col(1), yb - 42, c * 2 + 14, 34);
}

void ListaPersonagens()
{
	if (!g_db.Conectado())
		return;
	const std::wstring busca = ui::Texto(g_p.eBusca);
	banco::Consulta q(g_db);
	bool ok;
	if (!busca.empty())
	{
		q.Texto(Like(busca));
		ok = q.Executa(L"SELECT TOP 1000 Name, AccountID, cLevel, Class, MapNumber, CtlCode FROM Character WHERE Name LIKE ? ESCAPE '\\' ORDER BY Name");
		ui::PainelTitulo(g_p.pLista, Tr(L"Search results", L"Resultado da busca", L"Resultado de la búsqueda", L"Kết quả tìm"));
	}
	else
	{
		q.Texto(g_conta);
		ok = q.Executa(L"SELECT Name, AccountID, cLevel, Class, MapNumber, CtlCode FROM Character WHERE AccountID = ? ORDER BY Name");
		ui::PainelTitulo(g_p.pLista, g_conta.empty() ? Tr(L"Characters: choose an account or search", L"Personagens: escolha uma conta ou busque",
			L"Personajes: elige una cuenta o busca", L"Nhân vật: chọn tài khoản hoặc tìm")
			: Fmt(Tr(L"Characters of %s", L"Personagens de %s", L"Personajes de %s", L"Nhân vật của %s"), DeAnsi(g_conta).c_str()).c_str());
	}
	if (!ok)
	{
		LogErroBanco(L"Character");
		return;
	}
	g_carregando = true;
	SendMessageW(g_p.lista, WM_SETREDRAW, FALSE, 0);
	ListView_DeleteAllItems(g_p.lista);
	while (q.Proxima())
	{
		const std::string nome = q.LeTexto(1), conta = q.LeTexto(2);
		const long long nivel = q.LeInt(3), classe = q.LeInt(4), mapa = q.LeInt(5), ctl = q.LeInt(6);
		std::wstring estado;
		if (ctl & kCtlBloqueado) estado = Tr(L"blocked", L"bloqueado", L"bloqueado", L"bị khóa");
		else if (ctl & kCtlGm) estado = L"GM";
		InsereLinha(g_p.lista, { DeAnsi(nome), DeAnsi(conta), Num(nivel), NomeClasse((int)classe), NomeMapa((int)mapa), estado },
			(ctl & kCtlBloqueado) ? 3 : ((ctl & kCtlGm) ? 1 : 0));
	}
	SelecionaLinha(g_p.lista, g_personagem);
	SendMessageW(g_p.lista, WM_SETREDRAW, TRUE, 0);
	g_carregando = false;
}

void MostraPersonagem()
{
	TelaPersonagens& p = g_p;
	const Personagem& c = p.atual;
	g_carregando = true;
	ui::Texto(p.eNome, DeAnsi(c.nome));
	ui::Texto(p.eConta, DeAnsi(c.conta));
	ui::Texto(p.eGuild, DeAnsi(c.guild));
	OpcoesClasse(c.classe);
	ui::Texto(p.eNivel, Num(c.nivel));
	ui::Texto(p.ePontos, Num(c.pontos));
	ui::Texto(p.eExp, Num(c.exp));
	ui::Texto(p.eZen, Num(c.zen));
	ui::Texto(p.eFor, Num(c.forca));
	ui::Texto(p.eAgi, Num(c.agi));
	ui::Texto(p.eVit, Num(c.vit));
	ui::Texto(p.eEne, Num(c.ene));
	OpcoesMapa(c.mapa);
	ui::Texto(p.eX, Num(c.x));
	ui::Texto(p.eY, Num(c.y));
	ui::Texto(p.ePkNivel, Num(c.pkNivel));
	ui::Texto(p.ePkCont, Num(c.pkCont));
	ui::Marca(p.mBloq, (c.ctl & kCtlBloqueado) != 0);
	ui::Marca(p.mTrava, (c.ctl & kCtlItensTravados) != 0);
	ui::Marca(p.mGm, (c.ctl & kCtlGm) != 0);
	g_carregando = false;
	EstadoFormPersonagem();
}

bool LePersonagem(const std::string& nome, Personagem& c)
{
	banco::Consulta q(g_db);
	q.Texto(nome);
	if (!q.Executa(L"SELECT AccountID, Name, cLevel, LevelUpPoint, Class, Experience, Strength, Dexterity, Vitality, Energy, Money, "
		L"MapNumber, MapPosX, MapPosY, PkLevel, PkCount, PkTime, CtlCode, DbVersion FROM Character WHERE Name = ?"))
	{
		LogErroBanco(L"Character");
		return false;
	}
	if (!q.Proxima())
		return false;
	c = Personagem();
	c.conta = q.LeTexto(1);
	c.nome = q.LeTexto(2);
	c.nivel = (int)q.LeInt(3);
	c.pontos = q.LeInt(4);
	c.classe = (int)q.LeInt(5);
	c.exp = q.LeInt(6);
	c.forca = (int)q.LeInt(7);
	c.agi = (int)q.LeInt(8);
	c.vit = (int)q.LeInt(9);
	c.ene = (int)q.LeInt(10);
	c.zen = q.LeInt(11);
	c.mapa = (int)q.LeInt(12);
	c.x = (int)q.LeInt(13);
	c.y = (int)q.LeInt(14);
	c.pkNivel = (int)q.LeInt(15);
	c.pkCont = q.LeInt(16);
	c.pkTempo = q.LeInt(17);
	c.ctl = (int)q.LeInt(18);
	c.dbVersion = (int)q.LeInt(19);
	if (g_temGuild)
	{
		banco::Consulta g(g_db);
		g.Texto(nome);
		if (g.Executa(L"SELECT G_Name FROM GuildMember WHERE Name = ?") && g.Proxima())
			c.guild = g.LeTexto(1);
	}
	return true;
}

void CarregaPersonagem(const std::string& nome)
{
	Personagem c;
	if (nome.empty() || !LePersonagem(nome, c))
	{
		g_p.atual = Personagem();
		g_p.carregado = false;
		g_p.pendente = false;
		MostraPersonagem();
		return;
	}
	g_p.atual = c;
	g_p.pkTempo = c.pkTempo;
	g_p.carregado = true;
	g_p.pendente = false;
	MostraPersonagem();
}

// The zen of a character is on two screens (Characters and Inventory). After one saves it, the
// other takes the new value as its original; the field only changes if the user had not edited it.
void SincronizaZen(bool mesmo, HWND campo, long long& original, long long novo)
{
	if (!mesmo || original == novo)
		return;
	bool ok = false;
	const long long noCampo = ui::Numero(campo, &ok);
	if (ok && noCampo == original)
	{
		const bool antes = g_carregando;
		g_carregando = true;
		ui::Texto(campo, Num(novo));
		g_carregando = antes;
	}
	original = novo;
}

bool SalvaPersonagem()
{
	TelaPersonagens& p = g_p;
	if (!p.carregado)
		return true;
	Personagem n = p.atual;
	long long v;
	if (!LeNumero(p.eNivel, Tr(L"Level", L"Nível", L"Nivel", L"Cấp"), 1, kNivelMax, v)) return false;
	n.nivel = (int)v;
	if (!LeNumero(p.ePontos, Tr(L"Points", L"Pontos", L"Puntos", L"Điểm"), 0, INT_MAX, v)) return false;
	n.pontos = v;
	if (!LeNumero(p.eExp, Tr(L"Experience", L"Experiência", L"Experiencia", L"Kinh nghiệm"), 0, INT_MAX, v)) return false;
	n.exp = v;
	if (!LeNumero(p.eZen, L"Zen", 0, INT_MAX, v)) return false;
	n.zen = v;
	if (!LeNumero(p.eFor, Tr(L"Strength", L"Força", L"Fuerza", L"Sức mạnh"), 0, kStatMax, v)) return false;
	n.forca = (int)v;
	if (!LeNumero(p.eAgi, Tr(L"Agility", L"Agilidade", L"Agilidad", L"Nhanh nhẹn"), 0, kStatMax, v)) return false;
	n.agi = (int)v;
	if (!LeNumero(p.eVit, Tr(L"Vitality", L"Vitalidade", L"Vitalidad", L"Thể lực"), 0, kStatMax, v)) return false;
	n.vit = (int)v;
	if (!LeNumero(p.eEne, Tr(L"Energy", L"Energia", L"Energía", L"Năng lượng"), 0, kStatMax, v)) return false;
	n.ene = (int)v;
	if (!LeNumero(p.eX, L"X", 0, 255, v)) return false;
	n.x = (int)v;
	if (!LeNumero(p.eY, L"Y", 0, 255, v)) return false;
	n.y = (int)v;
	if (!LeNumero(p.ePkNivel, Tr(L"PK level", L"Nível PK", L"Nivel PK", L"Cấp PK"), 0, 255, v)) return false;
	n.pkNivel = (int)v;
	if (!LeNumero(p.ePkCont, Tr(L"PK count", L"Contagem PK", L"Conteo PK", L"Số lần PK"), 0, INT_MAX, v)) return false;
	n.pkCont = v;
	n.pkTempo = p.pkTempo;
	n.classe = ui::SeletorValor(p.sClasse);
	n.mapa = ui::SeletorValor(p.sMapa);
	if (n.classe < 0 || n.mapa < 0)
		return false;
	n.ctl = (p.atual.ctl & ~(kCtlBloqueado | kCtlItensTravados | kCtlGm)) |
		(ui::Marcado(p.mBloq) ? kCtlBloqueado : 0) | (ui::Marcado(p.mTrava) ? kCtlItensTravados : 0) | (ui::Marcado(p.mGm) ? kCtlGm : 0);

	const int on = Online(n.conta);
	if (on != 0)
	{
		Aviso(Tr(L"Account online", L"Conta online", L"Cuenta en línea", L"Tài khoản đang trực tuyến"),
			on == 1 ? Tr(L"The account is online: the GameServer keeps the character in memory and saves it on logout, overwriting the edit. Save after the player leaves.",
				L"A conta está online: o GameServer guarda o personagem na memória e grava ao sair, por cima da edição. Grave depois que o jogador sair.",
				L"La cuenta está en línea: el GameServer guarda el personaje en memoria y lo graba al salir, encima de la edición. Guarda cuando el jugador salga.",
				L"Tài khoản đang trực tuyến: GameServer giữ nhân vật trong bộ nhớ và ghi khi thoát, đè lên chỉnh sửa. Hãy lưu sau khi người chơi thoát.")
			: Tr(L"Could not read MEMB_STAT: nothing was saved.", L"Não deu para ler o MEMB_STAT: nada foi gravado.", L"No se pudo leer MEMB_STAT: no se guardó nada.", L"Không đọc được MEMB_STAT: chưa lưu gì."));
		return false;
	}
	// Money is also edited on the Inventory screen: only written if it was changed here, otherwise
	// the value read when the character was loaded would undo the other screen's save.
	const bool mudouZen = n.zen != p.atual.zen;
	banco::Consulta q(g_db);
	q.Int(n.nivel).Int(n.pontos).Int(n.classe).Int(n.exp).Int(n.forca).Int(n.agi).Int(n.vit).Int(n.ene).Int(mudouZen ? 1 : 0).Int(n.zen)
		.Int(n.mapa).Int(n.x).Int(n.y).Int(n.pkNivel).Int(n.pkCont).Int(n.pkTempo).Int(n.ctl).Texto(n.nome).Texto(n.conta);
	if (!q.Executa(L"UPDATE Character SET cLevel = ?, LevelUpPoint = ?, Class = ?, Experience = ?, Strength = ?, Dexterity = ?, "
		L"Vitality = ?, Energy = ?, Money = CASE WHEN ? = 1 THEN ? ELSE Money END, MapNumber = ?, MapPosX = ?, MapPosY = ?, PkLevel = ?, PkCount = ?, PkTime = ?, CtlCode = ? "
		L"WHERE Name = ? AND AccountID = ?") || q.Afetadas() != 1)
	{
		LogErroBanco(L"UPDATE Character");
		return false;
	}
	// What changed, for the log.
	std::wstring m;
	auto dif = [&m](const wchar_t* nome, long long a, long long b) {
		if (a != b)
			m += Fmt(L" %s %lld→%lld", nome, a, b);
	};
	const Personagem& a = p.atual;
	dif(L"cLevel", a.nivel, n.nivel);
	dif(L"LevelUpPoint", a.pontos, n.pontos);
	dif(L"Class", a.classe, n.classe);
	dif(L"Experience", a.exp, n.exp);
	dif(L"Strength", a.forca, n.forca);
	dif(L"Dexterity", a.agi, n.agi);
	dif(L"Vitality", a.vit, n.vit);
	dif(L"Energy", a.ene, n.ene);
	dif(L"Money", a.zen, n.zen);
	dif(L"MapNumber", a.mapa, n.mapa);
	dif(L"MapPosX", a.x, n.x);
	dif(L"MapPosY", a.y, n.y);
	dif(L"PkLevel", a.pkNivel, n.pkNivel);
	dif(L"PkCount", a.pkCont, n.pkCont);
	dif(L"PkTime", a.pkTempo, n.pkTempo);
	dif(L"CtlCode", a.ctl, n.ctl);
	Log(ZUI_LOG_EVENT, Fmt(Tr(L"Character %s/%s saved:%s.", L"Personagem %s/%s gravado:%s.", L"Personaje %s/%s guardado:%s.", L"Đã lưu nhân vật %s/%s:%s."),
		DeAnsi(n.conta).c_str(), DeAnsi(n.nome).c_str(), m.empty() ? Tr(L" no change", L" nada mudou", L" sin cambios", L" không đổi") : m.c_str()), true);
	p.pendente = false;
	CarregaPersonagem(n.nome);
	if (mudouZen)
		SincronizaZen(g_inv.carregado && !g_inv.bau && g_inv.dono == n.nome, g_inv.eZen, g_inv.zenOriginal, n.zen);
	ListaPersonagens();
	AtualizaBarra();
	return true;
}

void MoveLorencia()
{
	g_carregando = true;
	ui::SeletorValor(g_p.sMapa, 0);
	ui::Texto(g_p.eX, Num(kLorenciaX));
	ui::Texto(g_p.eY, Num(kLorenciaY));
	g_carregando = false;
	MarcaPendente(g_p.pendente);
	Log(ZUI_LOG_NORMAL, Fmt(Tr(L"Position set to Lorencia %d,%d (not saved yet).", L"Posição trocada para Lorencia %d,%d (ainda não gravado).",
		L"Posición cambiada a Lorencia %d,%d (aún sin guardar).", L"Đã đặt vị trí Lorencia %d,%d (chưa lưu)."), kLorenciaX, kLorenciaY));
}

void ZeraPk()
{
	g_carregando = true;
	ui::Texto(g_p.ePkNivel, Num(kPkPadrao));
	ui::Texto(g_p.ePkCont, L"0");
	g_carregando = false;
	g_p.pkTempo = 0;	// saved with the rest (PkTime)
	MarcaPendente(g_p.pendente);
	Log(ZUI_LOG_NORMAL, Tr(L"PK cleared: level 3, count 0, time 0 (not saved yet).", L"PK zerado: nível 3, contagem 0, tempo 0 (ainda não gravado).",
		L"PK borrado: nivel 3, conteo 0, tiempo 0 (aún sin guardar).", L"Đã xóa PK: cấp 3, số 0, thời gian 0 (chưa lưu)."));
}

void ApagaPersonagem()
{
	TelaPersonagens& p = g_p;
	if (!p.carregado)
		return;
	const Personagem c = p.atual;
	const std::wstring wNome = DeAnsi(c.nome);
	std::vector<ui::CampoDlg> campos(1);
	campos[0].rotulo = Fmt(Tr(L"Type %s to confirm", L"Digite %s para confirmar", L"Escribe %s para confirmar", L"Nhập %s để xác nhận"), wNome.c_str());
	campos[0].limite = 10;
	const int r = ui::Dialogo(g_janela, Tr(L"Delete character", L"Apagar personagem", L"Borrar personaje", L"Xóa nhân vật"),
		Fmt(Tr(L"Deletes %s and takes it out of the account's slots (AccountCharacter). The inventory goes to backup\\ first.",
			L"Apaga %s e tira dos lugares da conta (AccountCharacter). O inventário vai antes para backup\\.",
			L"Borra %s y lo quita de los lugares de la cuenta (AccountCharacter). El inventario va antes a backup\\.",
			L"Xóa %s và bỏ khỏi các ô của tài khoản (AccountCharacter). Hành trang được sao lưu vào backup\\ trước."), wNome.c_str()),
		campos, { Tr(L"Delete", L"Apagar", L"Borrar", L"Xóa"), Tr(L"Cancel", L"Cancelar", L"Cancelar", L"Hủy") }, 0, 1, true);
	if (r != 0)
		return;
	if (campos[0].valor != wNome)
	{
		Log(ZUI_LOG_WARNING, Tr(L"The name did not match: nothing was deleted.", L"O nome não bateu: nada foi apagado.",
			L"El nombre no coincide: no se borró nada.", L"Tên không khớp: không xóa gì."));
		return;
	}
	if (Online(c.conta) != 0)
	{
		Aviso(Tr(L"Delete character", L"Apagar personagem", L"Borrar personaje", L"Xóa nhân vật"),
			Tr(L"The account is online (or its state could not be read). Disconnect it first.", L"A conta está online (ou não deu para ler o estado). Desconecte antes.",
				L"La cuenta está en línea (o no se pudo leer el estado). Desconéctala antes.", L"Tài khoản đang trực tuyến (hoặc không đọc được trạng thái). Hãy ngắt kết nối trước."));
		return;
	}
	const std::string g = GuildDoMestre(c.nome);
	if (!g.empty())
	{
		Aviso(Tr(L"Delete character", L"Apagar personagem", L"Borrar personaje", L"Xóa nhân vật"),
			Fmt(Tr(L"%s is the master of the guild %s. Disband the guild in the game first.", L"%s é mestre da guild %s. Desfaça a guild no jogo antes.",
				L"%s es maestro del guild %s. Disuelve el guild en el juego antes.", L"%s là chủ guild %s. Hãy giải tán guild trong game trước."),
				wNome.c_str(), DeAnsi(g).c_str()));
		return;
	}
	if (!BackupColuna(L"SELECT Inventory FROM Character WHERE Name = ?", L"inv", c.nome))
	{
		Aviso(Tr(L"Delete character", L"Apagar personagem", L"Borrar personaje", L"Xóa nhân vật"),
			Tr(L"The backup failed: nothing was deleted.", L"O backup falhou: nada foi apagado.", L"La copia falló: no se borró nada.", L"Sao lưu thất bại: không xóa gì."));
		return;
	}
	if (!IniciaTransacao())
	{
		Log(ZUI_LOG_ERROR, Tr(L"Character not deleted.", L"Personagem não apagado.", L"Personaje no borrado.", L"Chưa xóa nhân vật."), true);
		return;
	}
	bool ok = ApagaLinhasPersonagem(c.nome);
	if (ok && g_db.TabelaExiste(L"AccountCharacter"))
	{
		banco::Consulta q(g_db);
		for (int i = 0; i < 6; ++i)
			q.Texto(c.nome);
		q.Texto(c.conta);
		ok = q.Executa(L"UPDATE AccountCharacter SET "
			L"GameID1 = CASE WHEN GameID1 = ? THEN NULL ELSE GameID1 END, GameID2 = CASE WHEN GameID2 = ? THEN NULL ELSE GameID2 END, "
			L"GameID3 = CASE WHEN GameID3 = ? THEN NULL ELSE GameID3 END, GameID4 = CASE WHEN GameID4 = ? THEN NULL ELSE GameID4 END, "
			L"GameID5 = CASE WHEN GameID5 = ? THEN NULL ELSE GameID5 END, GameIDC = CASE WHEN GameIDC = ? THEN NULL ELSE GameIDC END WHERE Id = ?");
		if (!ok)
			LogErroBanco(L"AccountCharacter");
	}
	if (!FimTransacao(ok))
	{
		Log(ZUI_LOG_ERROR, Tr(L"Character not deleted (rolled back).", L"Personagem não apagado (desfeito).", L"Personaje no borrado (deshecho).", L"Chưa xóa nhân vật (đã hoàn tác)."), true);
		return;
	}
	Log(ZUI_LOG_EVENT, Fmt(Tr(L"Character %s/%s deleted.", L"Personagem %s/%s apagado.", L"Personaje %s/%s borrado.", L"Đã xóa nhân vật %s/%s."),
		DeAnsi(c.conta).c_str(), wNome.c_str()), true);
	g_personagem.clear();
	g_inv.carregado = false;
	CarregaPersonagem("");
	LeTotais();
	ListaPersonagens();
	AtualizaBarra();
}

//---------------------------------------------------------------------------------------------
// Item editor (inventory and chest)

EditorItens* EditorDoId(int id)
{
	if (id >= ID_INV && id < ID_INV + I_FIM) return &g_inv;
	if (id >= ID_BAU && id < ID_BAU + I_FIM) return &g_bau;
	return nullptr;
}

void CriaEditor(EditorItens& e, bool bau)
{
	e.bau = bau;
	e.base = bau ? ID_BAU : ID_INV;
	e.dados.Limpa(bau);
	e.pGrade = ui::Painel(g_janela);
	e.grade = ui::Grade(e.pGrade, e.base + I_GRADE);
	e.rZen = ui::Rotulo(e.pGrade, L"");
	e.eZen = ui::Campo(e.pGrade, e.base + I_ZEN, ES_NUMBER, 10);
	if (bau)
	{
		e.rSenha = ui::Rotulo(e.pGrade, L"");
		e.eSenha = ui::Campo(e.pGrade, e.base + I_SENHA, ES_NUMBER, 5);
	}
	HWND f = e.pEdit = ui::Painel(g_janela);
	e.rGrupo = ui::Rotulo(f, L"");
	e.sGrupo = ui::Seletor(f, e.base + I_GRUPO);
	e.rItem = ui::Rotulo(f, L"");
	e.sItem = ui::Seletor(f, e.base + I_ITEM, ui::F().coreano);
	e.rNivel = ui::Rotulo(f, L"");
	e.sNivel = ui::Seletor(f, e.base + I_NIVEL);
	e.rOpcao = ui::Rotulo(f, L"");
	e.sOpcao = ui::Seletor(f, e.base + I_OPCAO);
	e.rDur = ui::Rotulo(f, L"");
	e.eDur = ui::Campo(f, e.base + I_DUR, ES_NUMBER, 3);
	e.rDurMax = nullptr;
	e.rSerial = ui::Rotulo(f, L"");
	e.eSerial = ui::Campo(f, e.base + I_SERIAL, ES_READONLY, 8);
	e.mSkill = ui::Marca(f, e.base + I_SKILL, L"");
	e.mSorte = ui::Marca(f, e.base + I_SORTE, L"");
	e.rExc = ui::Rotulo(f, L"");
	for (int i = 0; i < 6; ++i)
		e.mExc[i] = ui::Marca(f, e.base + I_EXC0 + i, L"");
	e.rInfo = ui::Rotulo(f, L"");
	e.bNovo = ui::Botao(f, e.base + I_NOVO, L"");
	e.bDuplicar = ui::Botao(f, e.base + I_DUPLICAR, L"");
	e.bRemover = ui::Botao(f, e.base + I_REMOVER, L"");
	e.bCopiar = ui::Botao(f, e.base + I_COPIAR, L"");
	e.bLimpar = ui::Botao(f, e.base + I_LIMPAR, L"", false, true);
	e.bSalvar = ui::Botao(f, e.base + I_SALVAR, L"", true);
	e.m3d = ui::Marca(e.pGrade, e.base + I_3D, L"");
	e.modelo.tipo = itens::Tipo(0, 0);
	e.modelo.dur = itens::DurabilidadeMax(g_cat, e.modelo.tipo, 0, false);
	ui::GradeDados(e.grade, &e.dados, &g_cat, Descreve);
}

void LayoutEditor(EditorItens& e, const RECT& r)
{
	const int wEdit = 400;
	Poe(e.pGrade, r.left, r.top, r.right - r.left - wEdit - 14, r.bottom - r.top);
	Poe(e.pEdit, r.right - wEdit, r.top, wEdit, r.bottom - r.top);

	// Grid: as large as fits; zen (and chest password) beside it if there is width left, otherwise below.
	RECT a;
	GetClientRect(e.pGrade, &a);
	Poe(e.m3d, a.right - 18 - 230, 12, 230, 24);
	// The grid has a margin of one cell around it (the 3D item leaves its box): the window starts at the left
	// edge of the panel and right below the title.
	const int gx = 0, gy = 36;
	const int livreW = a.right - 18 - gx, livreH = a.bottom - gy - 40;
	SIZE s = ui::GradeTamanho(e.grade, livreW, livreH - kLinha - 8);
	const int ladoW = 220;
	if (livreW - s.cx >= ladoW + 24)
	{
		s = ui::GradeTamanho(e.grade, livreW - ladoW - 24, livreH);
		Poe(e.grade, gx, gy, s.cx, s.cy);
		const int x = gx + s.cx + 8;
		PoeRotuloCampo(e.rZen, e.eZen, x, 48, ladoW);
		if (e.bau)
			PoeRotuloCampo(e.rSenha, e.eSenha, x, 48 + kLinha, ladoW);
	}
	else
	{
		Poe(e.grade, gx, gy, s.cx, s.cy);
		const int y = gy + s.cy;
		const int w = e.bau ? (std::min(livreW, 460) - 14) / 2 : std::min(livreW, 240);
		PoeRotuloCampo(e.rZen, e.eZen, 18, y, w);
		if (e.bau)
			PoeRotuloCampo(e.rSenha, e.eSenha, 18 + w + 14, y, w);
	}

	GetClientRect(e.pEdit, &a);
	const int x = 18, w = a.right - 36, meia = (w - 14) / 2;
	int y = 44;
	PoeRotuloCampo(e.rGrupo, e.sGrupo, x, y, w);
	y += kLinha;
	PoeRotuloCampo(e.rItem, e.sItem, x, y, w);
	y += kLinha;
	PoeRotuloCampo(e.rNivel, e.sNivel, x, y, meia);
	PoeRotuloCampo(e.rOpcao, e.sOpcao, x + meia + 14, y, meia);
	y += kLinha;
	PoeRotuloCampo(e.rDur, e.eDur, x, y, meia);
	PoeRotuloCampo(e.rSerial, e.eSerial, x + meia + 14, y, meia);
	y += kLinha + 2;
	Poe(e.mSkill, x, y, meia, 24);
	Poe(e.mSorte, x + meia + 14, y, meia, 24);
	y += 32;
	Poe(e.rExc, x, y, w, 18);
	y += 22;
	for (int i = 0; i < 6; ++i)
		Poe(e.mExc[i], x + (i % 2) * (meia + 14), y + (i / 2) * 28, meia, 24);
	y += 3 * 28 + 6;
	Poe(e.rInfo, x, y, w, 18);
	const int tres = (w - 16) / 3;
	const int yb = a.bottom - 18 - 34;
	Poe(e.bSalvar, x, yb, w, 34);
	Poe(e.bCopiar, x, yb - 42, meia, 34);
	Poe(e.bLimpar, x + meia + 14, yb - 42, meia, 34);
	Poe(e.bNovo, x, yb - 84, tres, 34);
	Poe(e.bDuplicar, x + tres + 8, yb - 84, tres, 34);
	Poe(e.bRemover, x + (tres + 8) * 2, yb - 84, w - (tres + 8) * 2, 34);
}

// The item the fields show: the selected one or the template.
itens::Item& ItemAtual(EditorItens& e)
{
	const int sel = ui::GradeSelecao(e.grade);
	return (sel >= 0 && sel < (int)e.dados.slots.size() && !e.dados.slots[sel].Vazio()) ? e.dados.slots[sel] : e.modelo;
}

void OpcoesItens(EditorItens& e, int grupo, int tipoAtual)
{
	std::vector<ui::Opcao> v;
	bool tem = false;
	for (int i = 0; i < itens::kIndices; ++i)
	{
		const int t = itens::Tipo(grupo, i);
		if (g_cat.Carregado() && !g_cat[t].existe && t != tipoAtual)
			continue;
		std::wstring nome = g_cat.Carregado() && g_cat[t].existe ? g_cat[t].nome : Tr(L"(not in item(Kor).txt)", L"(fora do item(Kor).txt)", L"(no está en item(Kor).txt)", L"(không có trong item(Kor).txt)");
		if (!g_cat.Carregado())
			nome = Fmt(L"%d/%d", grupo, i);
		v.push_back({ Fmt(L"%d · %s", i, nome.c_str()), t });
		tem = tem || t == tipoAtual;
	}
	ui::SeletorItens(e.sItem, v);
	ui::SeletorValor(e.sItem, tem ? tipoAtual : (v.empty() ? -1 : v[0].valor));
}

void EstadoEditor(EditorItens& e);

void MostraItem(EditorItens& e)
{
	const itens::Item& it = ItemAtual(e);
	const int sel = ui::GradeSelecao(e.grade);
	g_carregando = true;
	std::vector<ui::Opcao> grupos;
	for (int g = 0; g < itens::kGrupos; ++g)
		grupos.push_back({ Fmt(L"%d · %s", g, NomeGrupo(g).c_str()), g });
	ui::SeletorItens(e.sGrupo, grupos);
	ui::SeletorValor(e.sGrupo, it.tipo >= 0 ? it.Grupo() : 0);
	OpcoesItens(e, it.tipo >= 0 ? it.Grupo() : 0, it.tipo);
	std::vector<ui::Opcao> niveis;
	const int nmax = std::max(itens::NivelMax(it.tipo), it.nivel);
	for (int n = 0; n <= nmax; ++n)
		niveis.push_back({ Fmt(L"+%d", n), n });
	ui::SeletorItens(e.sNivel, niveis);
	ui::SeletorValor(e.sNivel, it.nivel);
	std::vector<ui::Opcao> opcoes;
	for (int o = 0; o <= itens::kOpcaoMax; ++o)
		opcoes.push_back({ o == 0 ? std::wstring(Tr(L"0 (none)", L"0 (nenhuma)", L"0 (ninguna)", L"0 (không)")) : Fmt(L"%d (+%d)", o, o * 4), o });
	ui::SeletorItens(e.sOpcao, opcoes);
	ui::SeletorValor(e.sOpcao, it.opcao);
	ui::Texto(e.eDur, Num(it.dur));
	ui::Texto(e.eSerial, Fmt(L"%08X", it.serial));
	SetWindowTextW(e.rDur, Fmt(Tr(L"Durability (max %d)", L"Durabilidade (máx. %d)", L"Durabilidad (máx. %d)", L"Độ bền (tối đa %d)"),
		itens::DurabilidadeMax(g_cat, it.tipo, it.nivel, it.exc != 0)).c_str());
	ui::Marca(e.mSkill, it.skill);
	ui::Marca(e.mSorte, it.sorte);
	for (int b = 0; b < 6; ++b)
	{
		SetWindowTextW(e.mExc[b], NomeExcellent(it.tipo, b).c_str());
		ui::Marca(e.mExc[b], (it.exc & (0x20 >> b)) != 0);
	}
	std::wstring info;
	if (sel >= 0 && !e.dados.slots[sel].Vazio())
		info = e.dados.NaGrade(sel) ? Fmt(Tr(L"Selected: slot %d, cell %d,%d", L"Selecionado: slot %d, célula %d,%d", L"Seleccionado: ranura %d, celda %d,%d", L"Đang chọn: ô %d, vị trí %d,%d"),
			sel, e.dados.X(sel), e.dados.Y(sel)) : Fmt(Tr(L"Selected: equipment slot %d", L"Selecionado: equipamento, lugar %d", L"Seleccionado: equipo, ranura %d", L"Đang chọn: trang bị, ô %d"), sel);
	else
	{
		const int alvo = ui::GradeAlvo(e.grade);
		info = alvo >= 0 ? Fmt(Tr(L"New item goes to slot %d", L"Item novo vai para o slot %d", L"El objeto nuevo va a la ranura %d", L"Vật phẩm mới vào ô %d"), alvo)
			: std::wstring(Tr(L"New item goes to the first free space", L"Item novo vai para o primeiro espaço livre", L"El objeto nuevo va al primer espacio libre", L"Vật phẩm mới vào chỗ trống đầu tiên"));
	}
	SetWindowTextW(e.rInfo, info.c_str());
	g_carregando = false;
	EstadoEditor(e);
}

void EstadoEditor(EditorItens& e)
{
	const bool ok = e.carregado && !e.somenteLeitura;
	const int sel = ui::GradeSelecao(e.grade);
	const bool temSel = sel >= 0 && sel < (int)e.dados.slots.size() && !e.dados.slots[sel].Vazio();
	const itens::Item& it = ItemAtual(e);
	for (HWND h : { e.sGrupo, e.sItem, e.sNivel, e.sOpcao, e.eDur, e.mSkill, e.mSorte, e.eZen })
		Liga(h, ok);
	if (e.eSenha)
		Liga(e.eSenha, ok);
	// Without OptionFlag in item(Kor).txt, the GS zeroes the excellent on load (zzzitem.cpp:85-86).
	const bool excOk = ok && (!g_cat.Carregado() || g_cat[it.tipo].optionFlag != 0 || it.exc != 0);
	for (HWND h : e.mExc)
		Liga(h, excOk);
	Liga(e.bNovo, ok && it.tipo >= 0);
	Liga(e.bDuplicar, ok && temSel);
	Liga(e.bRemover, ok && temSel);
	Liga(e.bCopiar, ok && temSel);
	Liga(e.bLimpar, ok);
	Liga(e.bSalvar, ok);
	ui::GradeSomenteLeitura(e.grade, !ok);
}

void TextosEditor(EditorItens& e)
{
	SetWindowTextW(e.rZen, e.bau ? Fmt(Tr(L"Vault zen (max %lld)", L"Zen do baú (máx. %lld)", L"Zen del baúl (máx. %lld)", L"Zen trong rương (tối đa %lld)"), kZenBauMax).c_str()
		: Tr(L"Character zen", L"Zen do personagem", L"Zen del personaje", L"Zen của nhân vật"));
	if (e.bau)
		SetWindowTextW(e.rSenha, Tr(L"Vault password (0 = none)", L"Senha do baú (0 = sem senha)", L"Contraseña del baúl (0 = ninguna)", L"Mật khẩu rương (0 = không)"));
	SetWindowTextW(e.rGrupo, Tr(L"Group", L"Grupo", L"Grupo", L"Nhóm"));
	SetWindowTextW(e.rItem, Tr(L"Item (type to search)", L"Item (digite para buscar)", L"Objeto (escribe para buscar)", L"Vật phẩm (gõ để tìm)"));
	SetWindowTextW(e.rNivel, Tr(L"Level", L"Nível", L"Nivel", L"Cấp"));
	SetWindowTextW(e.rOpcao, Tr(L"Option", L"Opção", L"Opción", L"Tùy chọn"));
	SetWindowTextW(e.rSerial, Tr(L"Serial (read only)", L"Serial (só leitura)", L"Serie (solo lectura)", L"Số sê-ri (chỉ đọc)"));
	SetWindowTextW(e.mSkill, Tr(L"Skill", L"Skill", L"Habilidad", L"Kỹ năng"));
	SetWindowTextW(e.mSorte, Tr(L"Luck", L"Sorte", L"Suerte", L"May mắn"));
	SetWindowTextW(e.m3d, Tr(L"Items in 3D, as in the game", L"Itens em 3D, como no jogo", L"Objetos en 3D, como en el juego", L"Vật phẩm 3D như trong game"));
	ui::Marca(e.m3d, g_modo3d && render::Ativo());
	SetWindowTextW(e.rExc, L"Excellent");
	SetWindowTextW(e.bNovo, Tr(L"New item", L"Novo item", L"Nuevo objeto", L"Vật phẩm mới"));
	SetWindowTextW(e.bDuplicar, Tr(L"Duplicate", L"Duplicar", L"Duplicar", L"Nhân bản"));
	SetWindowTextW(e.bRemover, Tr(L"Remove", L"Remover", L"Quitar", L"Bỏ"));
	SetWindowTextW(e.bCopiar, e.bau ? Tr(L"Copy to inventory", L"Copiar p/ inventário", L"Copiar al inventario", L"Chép sang hành trang")
		: Tr(L"Copy to vault", L"Copiar para o baú", L"Copiar al baúl", L"Chép vào rương"));
	SetWindowTextW(e.bLimpar, e.bau ? Tr(L"Empty vault", L"Esvaziar baú", L"Vaciar baúl", L"Làm trống rương")
		: Tr(L"Clear inventory", L"Limpar inventário", L"Vaciar inventario", L"Xóa hành trang"));
	SetWindowTextW(e.bSalvar, Tr(L"Save", L"Salvar", L"Guardar", L"Lưu"));
	ui::PainelTitulo(e.pEdit, L"Item");
	if (e.carregado)
		ui::PainelTitulo(e.pGrade, Fmt(e.bau ? Tr(L"Vault of %s", L"Baú de %s", L"Baúl de %s", L"Rương của %s")
			: Tr(L"Inventory of %s", L"Inventário de %s", L"Inventario de %s", L"Hành trang của %s"), DeAnsi(e.dono).c_str()).c_str());
	else
		ui::PainelTitulo(e.pGrade, e.bau ? Tr(L"Vault: choose an account", L"Baú: escolha uma conta", L"Baúl: elige una cuenta", L"Rương: chọn tài khoản")
			: Tr(L"Inventory: choose a character", L"Inventário: escolha um personagem", L"Inventario: elige un personaje", L"Hành trang: chọn nhân vật"));
	MostraItem(e);
}

// Reads the inventory (character) or the chest (account) from the database.
bool CarregaEditor(EditorItens& e, const std::string& dono)
{
	e.carregado = false;
	e.pendente = false;
	e.somenteLeitura = false;
	e.dados.Limpa(e.bau);
	e.dono = dono;
	e.conta.clear();
	e.original.clear();
	e.originalNulo = true;
	e.linhaExiste = true;
	ui::PainelAviso(e.pGrade, L"");
	if (dono.empty() || !g_db.Conectado())
	{
		ui::GradeDados(e.grade, &e.dados, &g_cat, Descreve);
		TextosEditor(e);
		return false;
	}
	banco::Consulta q(g_db);
	q.Texto(dono);
	const bool ok = e.bau ? q.Executa(L"SELECT AccountID, Items, Money, DbVersion, pw FROM warehouse WHERE AccountID = ?")
		: q.Executa(L"SELECT AccountID, Inventory, Money, DbVersion FROM Character WHERE Name = ?");
	if (!ok)
	{
		LogErroBanco(e.bau ? L"warehouse" : L"Character");
		TextosEditor(e);
		return false;
	}
	bool dbvNulo = true;
	int dbv = 1;
	if (q.Proxima())
	{
		e.conta = q.LeTexto(1);
		e.original = q.LeBinario(2, &e.originalNulo);
		e.zenOriginal = q.LeInt(3);
		dbv = (int)q.LeInt(4, &dbvNulo);
		if (e.bau)
			e.senhaOriginal = (int)q.LeInt(5);
	}
	else if (e.bau)
	{
		// Without the row: the DataServer creates it empty the first time the chest is opened (DSProtocol.cpp:884-889).
		e.conta = dono;
		e.linhaExiste = false;
		e.zenOriginal = 0;
		e.senhaOriginal = 0;
		dbvNulo = false;
	}
	else
	{
		Log(ZUI_LOG_WARNING, Fmt(Tr(L"Character %s not found.", L"Personagem %s não achado.", L"Personaje %s no encontrado.", L"Không thấy nhân vật %s."), DeAnsi(dono).c_str()));
		TextosEditor(e);
		return false;
	}
	const size_t tam = e.bau ? itens::kBlobBau : itens::kBlobInventario;
	std::wstring aviso;
	// Editable: the 10-byte format (DbVersion 1) with the column size, or NULL (the DataServer
	// sends all 0xFF, empty), or the chest that has no row yet.
	const bool formatoNovo = !dbvNulo && dbv == 1;
	if (!e.linhaExiste || (formatoNovo && (e.originalNulo || e.original.size() == tam)))
	{
		if (!e.originalNulo)
			e.dados.Le(e.original, e.bau);
	}
	else
	{
		e.somenteLeitura = true;
		if (dbv == 0 && !e.originalNulo)
		{
			e.dados.LeAntigo(e.original, e.bau);
			aviso = Fmt(Tr(L"Old format (DbVersion 0, 7 bytes): read only. The GameServer converts it on the next save.",
				L"Formato antigo (DbVersion 0, 7 bytes): só leitura. O GameServer converte na próxima gravação.",
				L"Formato antiguo (DbVersion 0, 7 bytes): solo lectura. El GameServer lo convierte al guardar.",
				L"Định dạng cũ (DbVersion 0, 7 byte): chỉ đọc. GameServer sẽ chuyển khi lưu lần tới."));
		}
		else
			aviso = Fmt(Tr(L"Unknown format (DbVersion %d, %d bytes): read only.", L"Formato desconhecido (DbVersion %d, %d bytes): só leitura.",
				L"Formato desconocido (DbVersion %d, %d bytes): solo lectura.", L"Định dạng lạ (DbVersion %d, %d byte): chỉ đọc."), dbvNulo ? -1 : dbv, (int)e.original.size());
	}
	g_carregando = true;
	ui::Texto(e.eZen, Num(e.zenOriginal));
	if (e.eSenha)
		ui::Texto(e.eSenha, Num(e.senhaOriginal));
	g_carregando = false;
	e.carregado = true;
	ui::GradeDados(e.grade, &e.dados, &g_cat, Descreve);
	const std::wstring problema = e.dados.Valida(g_cat);
	if (aviso.empty() && !problema.empty())
		aviso = problema;
	if (aviso.empty() && !g_cat.Carregado())
		aviso = Tr(L"item(Kor).txt not found: names and sizes unknown (1x1).", L"item(Kor).txt não achado: nomes e tamanhos desconhecidos (1x1).",
			L"item(Kor).txt no encontrado: nombres y tamaños desconocidos (1x1).", L"Không thấy item(Kor).txt: không rõ tên và kích thước (1x1).");
	ui::PainelAviso(e.pGrade, aviso);
	TextosEditor(e);
	return true;
}

void MarcaEditor(EditorItens& e)
{
	if (g_carregando)
		return;
	if (!e.pendente)
	{
		e.pendente = true;
		AtualizaBarra();
	}
	InvalidateRect(e.grade, nullptr, FALSE);
	ui::PainelAviso(e.pGrade, e.dados.Valida(g_cat));
}

// The fields changed: builds the item and puts it in the selected one (if it fits) or in the template.
void AplicaCampos(EditorItens& e, int origem)
{
	if (g_carregando || !e.carregado || e.somenteLeitura)
		return;
	const int sel = ui::GradeSelecao(e.grade);
	const bool temSel = sel >= 0 && sel < (int)e.dados.slots.size() && !e.dados.slots[sel].Vazio();
	const itens::Item antes = temSel ? e.dados.slots[sel] : e.modelo;
	itens::Item it = antes;
	if (origem == I_GRUPO)
	{
		g_carregando = true;
		OpcoesItens(e, ui::SeletorValor(e.sGrupo), -1);
		g_carregando = false;
	}
	const int tipo = ui::SeletorValor(e.sItem);
	if (tipo >= 0)
		it.tipo = tipo;
	it.nivel = std::max(0, std::min(itens::NivelMax(it.tipo), ui::SeletorValor(e.sNivel)));
	it.opcao = std::max(0, ui::SeletorValor(e.sOpcao));
	it.skill = ui::Marcado(e.mSkill);
	it.sorte = ui::Marcado(e.mSorte);
	it.exc = 0;
	for (int b = 0; b < 6; ++b)
		if (ui::Marcado(e.mExc[b]))
			it.exc |= 0x20 >> b;
	if (origem == I_DUR)
	{
		bool ok = false;
		const long long d = ui::Numero(e.eDur, &ok);
		if (!ok || d < 0 || d > 255)
			return;
		it.dur = (int)d;
	}
	else
	{
		// Type, level or excellent changed with full durability: it stays full.
		const int maxAntes = itens::DurabilidadeMax(g_cat, antes.tipo, antes.nivel, antes.exc != 0);
		if (origem == I_GRUPO || origem == I_ITEM || antes.dur == maxAntes)
			it.dur = itens::DurabilidadeMax(g_cat, it.tipo, it.nivel, it.exc != 0);
	}
	if (temSel)
	{
		// Checks that the new item fits in the same place.
		bool cabe;
		if (e.dados.NaGrade(sel))
			cabe = e.dados.Cabe(g_cat, it, sel, sel);
		else
		{
			const int outraPos = sel == itens::EQ_ARMA_DIREITA ? itens::EQ_ARMA_ESQUERDA : (sel == itens::EQ_ARMA_ESQUERDA ? itens::EQ_ARMA_DIREITA : -1);
			cabe = itens::CabeNoEquipamento(g_cat, it.tipo, sel, outraPos >= 0 ? e.dados.slots[outraPos].tipo : -1);
		}
		if (!cabe)
		{
			Log(ZUI_LOG_WARNING, Fmt(Tr(L"%s does not fit there: change refused.", L"%s não cabe ali: troca recusada.",
				L"%s no cabe ahí: cambio rechazado.", L"%s không vừa chỗ đó: không đổi."), g_cat.Nome(it.tipo).c_str()));
			MostraItem(e);
			return;
		}
		e.dados.slots[sel] = it;
		MarcaEditor(e);
	}
	else
		e.modelo = it;
	if (origem != I_DUR)
		MostraItem(e);
	else
		EstadoEditor(e);
}

void NovoItem(EditorItens& e)
{
	if (!e.carregado || e.somenteLeitura)
		return;
	itens::Item it = ui::GradeSelecao(e.grade) >= 0 ? ItemAtual(e) : e.modelo;
	if (it.tipo < 0)
		return;
	int pos = -1;
	const int alvo = ui::GradeAlvo(e.grade);
	if (alvo >= 0 && ui::GradeSelecao(e.grade) < 0)
	{
		if (e.dados.NaGrade(alvo))
			pos = e.dados.Cabe(g_cat, it, alvo, -1) ? alvo : -1;
		else if (e.dados.slots[alvo].Vazio())
		{
			const int outraPos = alvo == itens::EQ_ARMA_DIREITA ? itens::EQ_ARMA_ESQUERDA : (alvo == itens::EQ_ARMA_ESQUERDA ? itens::EQ_ARMA_DIREITA : -1);
			pos = itens::CabeNoEquipamento(g_cat, it.tipo, alvo, outraPos >= 0 ? e.dados.slots[outraPos].tipo : -1) ? alvo : -1;
		}
		if (pos < 0)
		{
			Log(ZUI_LOG_WARNING, Fmt(Tr(L"%s does not fit in the chosen slot.", L"%s não cabe no lugar escolhido.", L"%s no cabe en la ranura elegida.", L"%s không vừa ô đã chọn."),
				g_cat.Nome(it.tipo).c_str()));
			return;
		}
	}
	else
		pos = e.dados.Livre(g_cat, it);
	if (pos < 0)
	{
		Log(ZUI_LOG_WARNING, Tr(L"No free space for this item.", L"Não há espaço livre para este item.", L"No hay espacio libre para este objeto.", L"Không còn chỗ cho vật phẩm này."));
		return;
	}
	it.serial = NovoSerial();
	it.extra[0] = it.extra[1] = 0;
	e.dados.slots[pos] = it;
	ui::GradeSelecao(e.grade, pos);
	MarcaEditor(e);
	MostraItem(e);
	Log(ZUI_LOG_NORMAL, Fmt(Tr(L"Added %s at slot %d (not saved yet).", L"%s adicionado no slot %d (ainda não gravado).",
		L"%s añadido en la ranura %d (aún sin guardar).", L"Đã thêm %s vào ô %d (chưa lưu)."), g_cat.Nome(it.tipo).c_str(), pos));
}

void DuplicaItem(EditorItens& e)
{
	const int sel = ui::GradeSelecao(e.grade);
	if (!e.carregado || e.somenteLeitura || sel < 0 || e.dados.slots[sel].Vazio())
		return;
	itens::Item it = e.dados.slots[sel];
	const int pos = e.dados.Livre(g_cat, it);
	if (pos < 0)
	{
		Log(ZUI_LOG_WARNING, Tr(L"No free space for this item.", L"Não há espaço livre para este item.", L"No hay espacio libre para este objeto.", L"Không còn chỗ cho vật phẩm này."));
		return;
	}
	it.serial = NovoSerial();
	it.extra[0] = it.extra[1] = 0;
	e.dados.slots[pos] = it;
	ui::GradeSelecao(e.grade, pos);
	MarcaEditor(e);
	MostraItem(e);
	Log(ZUI_LOG_NORMAL, Fmt(Tr(L"Duplicated %s to slot %d (not saved yet).", L"%s duplicado no slot %d (ainda não gravado).",
		L"%s duplicado en la ranura %d (aún sin guardar).", L"Đã nhân bản %s vào ô %d (chưa lưu)."), g_cat.Nome(it.tipo).c_str(), pos));
}

void RemoveItem(EditorItens& e)
{
	const int sel = ui::GradeSelecao(e.grade);
	if (!e.carregado || e.somenteLeitura || sel < 0 || e.dados.slots[sel].Vazio())
		return;
	const std::wstring nome = g_cat.Nome(e.dados.slots[sel].tipo);
	e.dados.slots[sel] = itens::Item();
	ui::GradeSelecao(e.grade, -1);
	MarcaEditor(e);
	MostraItem(e);
	Log(ZUI_LOG_NORMAL, Fmt(Tr(L"Removed %s from slot %d (not saved yet).", L"%s removido do slot %d (ainda não gravado).",
		L"%s quitado de la ranura %d (aún sin guardar).", L"Đã bỏ %s khỏi ô %d (chưa lưu)."), nome.c_str(), sel));
}

void LimpaEditor(EditorItens& e)
{
	if (!e.carregado || e.somenteLeitura)
		return;
	int r;
	if (e.bau)
		r = Pergunta(Tr(L"Empty vault", L"Esvaziar baú", L"Vaciar baúl", L"Làm trống rương"),
			Tr(L"Removes every item of the vault (only in the editor until you save).", L"Tira todos os itens do baú (só no editor, até salvar).",
				L"Quita todos los objetos del baúl (solo en el editor hasta guardar).", L"Bỏ hết vật phẩm trong rương (chỉ trong trình sửa, đến khi lưu)."),
			{ Tr(L"Empty", L"Esvaziar", L"Vaciar", L"Làm trống"), Tr(L"Cancel", L"Cancelar", L"Cancelar", L"Hủy") }, 0, 1, true);
	else
	{
		r = Pergunta(Tr(L"Clear inventory", L"Limpar inventário", L"Vaciar inventario", L"Xóa hành trang"),
			Tr(L"Removes the items of the inventory (only in the editor until you save). Keep the equipment?",
				L"Tira os itens do inventário (só no editor, até salvar). Manter o equipamento?",
				L"Quita los objetos del inventario (solo en el editor hasta guardar). ¿Mantener el equipo?",
				L"Bỏ vật phẩm trong hành trang (chỉ trong trình sửa, đến khi lưu). Giữ trang bị?"),
			{ Tr(L"Grid only", L"Só a grade", L"Solo la cuadrícula", L"Chỉ lưới"), Tr(L"Everything", L"Tudo", L"Todo", L"Tất cả"), Tr(L"Cancel", L"Cancelar", L"Cancelar", L"Hủy") }, 0, 2, true);
		if (r == 2)
			return;
	}
	if (e.bau && r != 0)
		return;
	const int de = (!e.bau && r == 0) ? itens::kEquipamento : 0;
	for (int i = de; i < (int)e.dados.slots.size(); ++i)
		e.dados.slots[i] = itens::Item();
	ui::GradeSelecao(e.grade, -1);
	MarcaEditor(e);
	MostraItem(e);
	Log(ZUI_LOG_NORMAL, Tr(L"Items removed (not saved yet).", L"Itens removidos (ainda não gravado).", L"Objetos quitados (aún sin guardar).", L"Đã bỏ vật phẩm (chưa lưu)."));
}

void CopiaParaOutro(EditorItens& e)
{
	const int sel = ui::GradeSelecao(e.grade);
	if (!e.carregado || sel < 0 || e.dados.slots[sel].Vazio())
		return;
	EditorItens& o = e.bau ? g_inv : g_bau;
	if (!e.bau)
	{
		if (!o.carregado || o.dono != e.conta)
		{
			if (!Resolve(TELA_BAU))
				return;
			CarregaEditor(o, e.conta);
		}
	}
	else if (!o.carregado || o.conta != e.dono)
	{
		Aviso(Tr(L"Copy to inventory", L"Copiar para o inventário", L"Copiar al inventario", L"Chép sang hành trang"),
			Tr(L"Open the inventory of a character of this account first (Characters screen).", L"Abra antes o inventário de um personagem desta conta (tela Personagens).",
				L"Abre antes el inventario de un personaje de esta cuenta (pantalla Personajes).", L"Hãy mở hành trang một nhân vật của tài khoản này trước (màn hình Nhân vật)."));
		return;
	}
	if (!o.carregado || o.somenteLeitura)
		return;
	itens::Item it = e.dados.slots[sel];
	const int pos = o.dados.Livre(g_cat, it);
	if (pos < 0)
	{
		Log(ZUI_LOG_WARNING, Tr(L"No free space on the other side.", L"Não há espaço livre do outro lado.", L"No hay espacio libre del otro lado.", L"Bên kia không còn chỗ."));
		return;
	}
	it.serial = NovoSerial();
	it.extra[0] = it.extra[1] = 0;
	o.dados.slots[pos] = it;
	MarcaEditor(o);
	Log(ZUI_LOG_NORMAL, Fmt(Tr(L"%s copied to the %s of %s, slot %d, with a new serial (not saved yet).", L"%s copiado para o %s de %s, slot %d, com serial novo (ainda não gravado).",
		L"%s copiado al %s de %s, ranura %d, con serie nueva (aún sin guardar).", L"Đã chép %s sang %s của %s, ô %d, số sê-ri mới (chưa lưu)."),
		g_cat.Nome(it.tipo).c_str(), o.bau ? Tr(L"vault", L"baú", L"baúl", L"rương") : Tr(L"inventory", L"inventário", L"inventario", L"hành trang"),
		DeAnsi(o.dono).c_str(), pos));
}

// What changed between two blobs, for the log: "+name", "-name", "~name".
std::wstring Diferencas(const itens::Grade& antes, const itens::Grade& depois)
{
	std::wstring r;
	int n = 0;
	for (size_t i = 0; i < depois.slots.size() && i < antes.slots.size(); ++i)
	{
		const itens::Item& a = antes.slots[i];
		const itens::Item& d = depois.slots[i];
		uint8_t ba[10], bd[10];
		itens::Codifica(a, ba);
		itens::Codifica(d, bd);
		if (memcmp(ba, bd, sizeof(ba)) == 0)
			continue;
		if (++n > 8)
			continue;
		if (a.Vazio())
			r += L" +" + g_cat.Nome(d.tipo);
		else if (d.Vazio())
			r += L" -" + g_cat.Nome(a.tipo);
		else
			r += L" ~" + g_cat.Nome(d.tipo);
		r += Fmt(L"[%d]", (int)i);
	}
	if (n > 8)
		r += Fmt(L" (+%d)", n - 8);
	return n ? r : std::wstring(Tr(L" no item changed", L" nenhum item mudou", L" ningún objeto cambió", L" không vật phẩm nào đổi"));
}

bool SalvaItens(EditorItens& e)
{
	if (!e.carregado || e.somenteLeitura)
		return true;
	const wchar_t* oque = e.bau ? Tr(L"Vault", L"Baú", L"Baúl", L"Rương") : Tr(L"Inventory", L"Inventário", L"Inventario", L"Hành trang");
	const std::wstring problema = e.dados.Valida(g_cat);
	if (!problema.empty())
	{
		Aviso(oque, problema + L"\n" + Tr(L"Nothing was saved.", L"Nada foi gravado.", L"No se guardó nada.", L"Chưa lưu gì."));
		return false;
	}
	const std::vector<uint8_t> blob = e.dados.Blob();
	if (blob.size() != (size_t)(e.bau ? itens::kBlobBau : itens::kBlobInventario))
		return false;
	// Without item(Kor).txt every item is 1x1 and overlaps cannot be checked: only saves if the
	// items are the ones read (the zen/password may still be changed).
	itens::Grade vazia;
	vazia.Limpa(e.bau);
	if (!g_cat.Carregado() && blob != (e.originalNulo ? vazia.Blob() : e.original))
	{
		Aviso(oque, std::wstring(Tr(L"item(Kor).txt not found: without the item sizes the editor cannot check for overlapping items.",
			L"item(Kor).txt não achado: sem os tamanhos dos itens o editor não consegue conferir itens sobrepostos.",
			L"item(Kor).txt no encontrado: sin los tamaños de los objetos el editor no puede comprobar objetos superpuestos.",
			L"Không thấy item(Kor).txt: không có kích thước vật phẩm nên không kiểm tra được vật phẩm chồng nhau.")) + L"\n" +
			Tr(L"Nothing was saved.", L"Nada foi gravado.", L"No se guardó nada.", L"Chưa lưu gì."));
		return false;
	}
	long long zen, senha = 0;
	if (!LeNumero(e.eZen, L"Zen", 0, e.bau ? kZenBauMax : INT_MAX, zen))
		return false;
	if (e.bau && !LeNumero(e.eSenha, Tr(L"Vault password", L"Senha do baú", L"Contraseña del baúl", L"Mật khẩu rương"), 0, 32767, senha))
		return false;
	const int on = Online(e.conta);
	if (on != 0)
	{
		Aviso(Tr(L"Account online", L"Conta online", L"Cuenta en línea", L"Tài khoản đang trực tuyến"),
			on == 1 ? Tr(L"The account is online: the GameServer keeps the items in memory and saves them on logout, overwriting the edit. Save after the player leaves.",
				L"A conta está online: o GameServer guarda os itens na memória e grava ao sair, por cima da edição. Grave depois que o jogador sair.",
				L"La cuenta está en línea: el GameServer guarda los objetos en memoria y los graba al salir, encima de la edición. Guarda cuando el jugador salga.",
				L"Tài khoản đang trực tuyến: GameServer giữ vật phẩm trong bộ nhớ và ghi khi thoát, đè lên chỉnh sửa. Hãy lưu sau khi người chơi thoát.")
			: Tr(L"Could not read MEMB_STAT: nothing was saved.", L"Não deu para ler o MEMB_STAT: nada foi gravado.", L"No se pudo leer MEMB_STAT: no se guardó nada.", L"Không đọc được MEMB_STAT: chưa lưu gì."));
		return false;
	}
	// What is in the database now (the GameServer may have saved after the editor read).
	std::vector<uint8_t> agora;
	bool agoraNulo = true, existe = false;
	long long zenAgora = 0;
	{
		banco::Consulta q(g_db);
		q.Texto(e.dono);
		if (!(e.bau ? q.Executa(L"SELECT Items, Money FROM warehouse WHERE AccountID = ?") : q.Executa(L"SELECT Inventory, Money FROM Character WHERE Name = ?")))
		{
			LogErroBanco(oque);
			return false;
		}
		if (q.Proxima())
		{
			existe = true;
			agora = q.LeBinario(1, &agoraNulo);
			zenAgora = q.LeInt(2);
		}
	}
	if (!e.bau && !existe)
		return false;
	// Money is only written if it was changed on this screen (it is also edited on the Characters
	// screen, and the GameServer changes it); otherwise the one in the database stays.
	const bool mudouZen = zen != e.zenOriginal;
	if (existe != e.linhaExiste || agoraNulo != e.originalNulo || agora != e.original || (mudouZen && existe && zenAgora != e.zenOriginal))
	{
		const int r = Pergunta(oque, Tr(L"The database changed since the editor read it (the GameServer may have saved). Overwrite with the editor's version? The current one goes to backup\\.",
			L"O banco mudou depois que o editor leu (o GameServer pode ter gravado). Gravar a versão do editor por cima? A atual vai para backup\\.",
			L"La base cambió después de que el editor la leyó (el GameServer pudo guardar). ¿Grabar la versión del editor encima? La actual va a backup\\.",
			L"CSDL đã đổi sau khi trình sửa đọc (GameServer có thể đã lưu). Ghi đè bằng bản của trình sửa? Bản hiện tại được sao lưu vào backup\\."),
			{ Tr(L"Overwrite", L"Gravar por cima", L"Sobrescribir", L"Ghi đè"), Tr(L"Cancel", L"Cancelar", L"Cancelar", L"Hủy") }, 1, 1, true);
		if (r != 0)
			return false;
	}
	std::wstring arqBackup;
	if (existe && !agoraNulo)
	{
		arqBackup = Backup(e.bau ? L"bau" : L"inv", e.dono, agora);
		if (arqBackup.empty())
		{
			Aviso(oque, Tr(L"Could not write the backup next to the exe: nothing was saved.", L"Não deu para gravar o backup ao lado do exe: nada foi gravado.",
				L"No se pudo grabar la copia junto al exe: no se guardó nada.", L"Không ghi được bản sao lưu cạnh exe: chưa lưu gì."));
			return false;
		}
	}
	bool ok;
	{
		banco::Consulta q(g_db);
		if (e.bau && existe)
		{
			q.Binario(blob).Int(mudouZen ? 1 : 0).Int(zen).Int(senha).Texto(e.dono);
			ok = q.Executa(L"UPDATE warehouse SET Items = ?, Money = CASE WHEN ? = 1 THEN ? ELSE Money END, pw = ?, DbVersion = 1 WHERE AccountID = ?") && q.Afetadas() == 1;
		}
		else if (e.bau)
		{
			q.Texto(e.dono).Binario(blob).Int(zen).Int(senha);
			ok = q.Executa(L"INSERT INTO warehouse (AccountID, Items, Money, EndUseDate, DbVersion, pw) VALUES (?, ?, ?, getdate(), 1, ?)");
		}
		else
		{
			q.Binario(blob).Int(mudouZen ? 1 : 0).Int(zen).Texto(e.dono).Texto(e.conta);
			ok = q.Executa(L"UPDATE Character SET Inventory = ?, Money = CASE WHEN ? = 1 THEN ? ELSE Money END WHERE Name = ? AND AccountID = ?") && q.Afetadas() == 1;
		}
		if (!ok)
		{
			LogErroBanco(oque);
			return false;
		}
	}
	// Checks what is left in the database.
	std::vector<uint8_t> gravado;
	{
		banco::Consulta q(g_db);
		q.Texto(e.dono);
		if ((e.bau ? q.Executa(L"SELECT Items FROM warehouse WHERE AccountID = ?") : q.Executa(L"SELECT Inventory FROM Character WHERE Name = ?")) && q.Proxima())
			gravado = q.LeBinario(1);
	}
	itens::Grade antes;
	if (existe && !agoraNulo)
		antes.Le(agora, e.bau);
	else
		antes.Limpa(e.bau);
	std::wstring msg = Fmt(L"%s %s/%s:", oque, DeAnsi(e.conta).c_str(), DeAnsi(e.dono).c_str()) + Diferencas(antes, e.dados);
	if (mudouZen)
		msg += Fmt(L" Money %lld→%lld", e.zenOriginal, zen);
	if (e.bau && senha != e.senhaOriginal)
		msg += Tr(L" password changed", L" senha trocada", L" contraseña cambiada", L" đổi mật khẩu");
	if (gravado == blob)
		Log(ZUI_LOG_EVENT, msg + Tr(L" (saved and checked)", L" (gravado e conferido)", L" (guardado y comprobado)", L" (đã lưu và kiểm tra)"), true);
	else
		Log(ZUI_LOG_ERROR, msg + Tr(L" (saved, but the check read something different!)", L" (gravado, mas a conferência leu outra coisa!)",
			L" (guardado, ¡pero la comprobación leyó otra cosa!)", L" (đã lưu, nhưng kiểm tra đọc ra khác!)"), true);
	if (!arqBackup.empty())
		Log(ZUI_LOG_NORMAL, L"Backup: " + arqBackup, true);
	e.original = blob;
	e.originalNulo = false;
	e.linhaExiste = true;
	// What is in Money now: the edited one, or the database's (kept) if the field was not touched.
	const long long zenFinal = (mudouZen || !existe) ? zen : zenAgora;
	if (zenFinal != zen)
	{
		g_carregando = true;
		ui::Texto(e.eZen, Num(zenFinal));
		g_carregando = false;
	}
	e.zenOriginal = zenFinal;
	if (!e.bau)
		SincronizaZen(g_p.carregado && g_p.atual.nome == e.dono, g_p.eZen, g_p.atual.zen, zenFinal);
	e.senhaOriginal = (int)senha;
	e.pendente = false;
	ui::PainelAviso(e.pGrade, L"");
	AtualizaBarra();
	return true;
}

EditorItens* EditorDaTela()
{
	if (g_tela == TELA_INVENTARIO) return &g_inv;
	if (g_tela == TELA_BAU) return &g_bau;
	return nullptr;
}

void Exporta()
{
	EditorItens* e = EditorDaTela();
	if (!e || !e->carregado)
		return;
	wchar_t buf[MAX_PATH * 2];
	wcscpy_s(buf, (NomeArquivo(e->dono) + (e->bau ? L"-bau.bin" : L"-inv.bin")).c_str());
	OPENFILENAMEW ofn{};
	ofn.lStructSize = sizeof(ofn);
	ofn.hwndOwner = g_janela;
	ofn.lpstrFilter = L"*.bin\0*.bin\0*.*\0*.*\0";
	ofn.lpstrFile = buf;
	ofn.nMaxFile = ARRAYSIZE(buf);
	ofn.lpstrDefExt = L"bin";
	ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
	if (!GetSaveFileNameW(&ofn))
		return;
	const std::vector<uint8_t> blob = e->somenteLeitura ? e->original : e->dados.Blob();
	if (GravaArquivo(buf, blob))
		Log(ZUI_LOG_NORMAL, Fmt(Tr(L"Exported %d bytes to %s.", L"%d bytes exportados para %s.", L"%d bytes exportados a %s.", L"Đã xuất %d byte ra %s."), (int)blob.size(), buf), true);
	else
		Log(ZUI_LOG_ERROR, std::wstring(Tr(L"Could not write ", L"Não foi possível gravar ", L"No se pudo escribir ", L"Không ghi được ")) + buf);
}

void Restaura()
{
	EditorItens* e = EditorDaTela();
	if (!e || !e->carregado)
		return;
	if (e->somenteLeitura)
	{
		Aviso(L"ZoneEditor", Tr(L"This record is read only.", L"Este registro é só leitura.", L"Este registro es de solo lectura.", L"Bản ghi này chỉ đọc."));
		return;
	}
	wchar_t buf[MAX_PATH * 2] = {};
	const std::wstring pasta = PastaBackup();
	OPENFILENAMEW ofn{};
	ofn.lStructSize = sizeof(ofn);
	ofn.hwndOwner = g_janela;
	ofn.lpstrFilter = e->bau ? L"*-bau*.bin\0*-bau*.bin\0*.bin\0*.bin\0*.*\0*.*\0" : L"*-inv*.bin\0*-inv*.bin\0*.bin\0*.bin\0*.*\0*.*\0";
	ofn.lpstrFile = buf;
	ofn.nMaxFile = ARRAYSIZE(buf);
	ofn.lpstrInitialDir = pasta.c_str();
	ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
	if (!GetOpenFileNameW(&ofn))
		return;
	std::vector<uint8_t> blob;
	const size_t tam = e->bau ? itens::kBlobBau : itens::kBlobInventario;
	if (!LeArquivo(buf, blob) || blob.size() != tam)
	{
		Aviso(L"ZoneEditor", Fmt(Tr(L"The file must have exactly %d bytes (it has %d).", L"O arquivo tem de ter exatamente %d bytes (tem %d).",
			L"El archivo debe tener exactamente %d bytes (tiene %d).", L"Tệp phải có đúng %d byte (đang có %d)."), (int)tam, (int)blob.size()));
		return;
	}
	e->dados.Le(blob, e->bau);
	ui::GradeSelecao(e->grade, -1);
	g_carregando = false;
	e->pendente = false;
	MarcaEditor(*e);
	MostraItem(*e);
	Log(ZUI_LOG_NORMAL, Fmt(Tr(L"Loaded %s into the editor. Click Save to write it.", L"%s carregado no editor. Clique em Salvar para gravar.",
		L"%s cargado en el editor. Pulsa Guardar para grabarlo.", L"Đã nạp %s vào trình sửa. Bấm Lưu để ghi."), buf), true);
}

//---------------------------------------------------------------------------------------------
// Screens

void Layout()
{
	const bool vazio = IsRectEmpty(&g_area) != FALSE;
	auto mostra = [](HWND h, bool sim) { ShowWindow(h, sim ? SW_SHOWNA : SW_HIDE); };
	mostra(g_c.pLista, !vazio && g_tela == TELA_CONTAS);
	mostra(g_c.pForm, !vazio && g_tela == TELA_CONTAS);
	mostra(g_p.pLista, !vazio && g_tela == TELA_PERSONAGENS);
	mostra(g_p.pForm, !vazio && g_tela == TELA_PERSONAGENS);
	mostra(g_inv.pGrade, !vazio && g_tela == TELA_INVENTARIO);
	mostra(g_inv.pEdit, !vazio && g_tela == TELA_INVENTARIO);
	mostra(g_bau.pGrade, !vazio && g_tela == TELA_BAU);
	mostra(g_bau.pEdit, !vazio && g_tela == TELA_BAU);
	if (vazio)
		return;
	switch (g_tela)
	{
	case TELA_CONTAS: LayoutContas(g_area); break;
	case TELA_PERSONAGENS: LayoutPersonagens(g_area); break;
	case TELA_INVENTARIO: LayoutEditor(g_inv, g_area); break;
	case TELA_BAU: LayoutEditor(g_bau, g_area); break;
	}
}

void AoMudarArea(ZuiWindow*, const RECT* rc, void*)
{
	g_area = *rc;
	Layout();
}

// Loads what the screen shows.
void EntraTela(Tela t)
{
	if (!g_db.Conectado())
		return;
	switch (t)
	{
	case TELA_CONTAS:
		LeTotais();
		AtualizaCartoes();
		ListaContas();
		if (!g_c.nova && !g_c.pendente)
		{
			if (g_conta.empty())
				LimpaFormConta();
			else
				CarregaConta(g_conta);
		}
		break;
	case TELA_PERSONAGENS:
		ListaPersonagens();
		if (!g_p.pendente && (!g_p.carregado || g_p.atual.nome != g_personagem))
			CarregaPersonagem(g_personagem);
		break;
	case TELA_INVENTARIO:
		if (!g_inv.pendente && (!g_inv.carregado || g_inv.dono != g_personagem))
			CarregaEditor(g_inv, g_personagem);
		break;
	case TELA_BAU:
		if (!g_bau.pendente && (!g_bau.carregado || g_bau.dono != g_conta))
			CarregaEditor(g_bau, g_conta);
		break;
	}
}

void MostraTela(Tela t)
{
	if (t != g_tela && !Resolve(g_tela))
		return;
	ui::FechaPopupSeAberto();
	g_tela = t;
	AtualizaBotoes();
	AtualizaCartoes();
	EntraTela(t);
	Layout();
	AtualizaBarra();
}

void Recarrega()
{
	if (!Resolve(g_tela))
		return;
	switch (g_tela)
	{
	case TELA_CONTAS: g_c.nova = false; break;
	case TELA_PERSONAGENS: g_p.carregado = false; break;
	case TELA_INVENTARIO: g_inv.carregado = false; break;
	case TELA_BAU: g_bau.carregado = false; break;
	}
	EntraTela(g_tela);
	AtualizaBarra();
}

void TextosTudo()
{
	TextosContas();
	TextosPersonagens();
	TextosEditor(g_inv);
	TextosEditor(g_bau);
	AtualizaBotoes();
	AtualizaCartoes();
	AtualizaBarra();
	if (g_db.Conectado())
	{
		ListaContas();
		ListaPersonagens();
	}
}

void AoTrocarIdioma(int, void*)
{
	TextosTudo();
	// The grid's validation warning is built in the language of the moment: rebuild it in the new one.
	for (EditorItens* e : { &g_inv, &g_bau })
	{
		if (!e->carregado)
			continue;
		const std::wstring problema = e->dados.Valida(g_cat);
		if (!problema.empty())
			ui::PainelAviso(e->pGrade, problema);
	}
}

//---------------------------------------------------------------------------------------------
// Connection

bool Conecta(const banco::Conexao& c)
{
	HCURSOR antes = SetCursor(LoadCursorW(nullptr, IDC_WAIT));
	std::wstring erro;
	const bool ok = g_db.Conecta(c, erro);
	SetCursor(antes);
	if (!ok)
	{
		Log(ZUI_LOG_ERROR, Fmt(Tr(L"Could not connect to %s on %s: %s", L"Não conectou em %s no %s: %s", L"No se pudo conectar a %s en %s: %s", L"Không kết nối được %s tại %s: %s"),
			c.banco.c_str(), c.host.c_str(), erro.c_str()), true);
		// SECURITY FIX (2026-12-03) N36: a remote host is only reached encrypted (Banco::Conecta).
		if (!banco::Banco::HostLocal(c.host))
			Log(ZUI_LOG_WARNING, Tr(L"Remote host: the editor only connects with encryption (Encrypt=yes) and a certificate trusted by this PC. Install ODBC Driver 18 and a valid certificate on the SQL Server, or use an SSH/VPN tunnel and connect to 127.0.0.1.",
				L"Host remoto: o editor só conecta com criptografia (Encrypt=yes) e um certificado em que este PC confie. Instale o ODBC Driver 18 e um certificado válido no SQL Server, ou use um túnel SSH/VPN e conecte em 127.0.0.1.",
				L"Host remoto: el editor solo conecta con cifrado (Encrypt=yes) y un certificado en el que este PC confíe. Instale ODBC Driver 18 y un certificado válido en el SQL Server, o use un túnel SSH/VPN y conecte a 127.0.0.1.",
				L"Máy chủ từ xa: trình chỉnh sửa chỉ kết nối có mã hóa (Encrypt=yes) và chứng chỉ được PC này tin cậy. Cài ODBC Driver 18 và chứng chỉ hợp lệ trên SQL Server, hoặc dùng đường hầm SSH/VPN và kết nối 127.0.0.1."));
		AtualizaBarra();
		return false;
	}
	Log(ZUI_LOG_EVENT, Fmt(Tr(L"Connected to %s on %s (%s).", L"Conectado em %s no %s (%s).", L"Conectado a %s en %s (%s).", L"Đã kết nối %s tại %s (%s)."),
		c.banco.c_str(), c.host.c_str(), g_db.Driver().c_str()), true);
	if (!banco::Banco::HostLocal(c.host))	// SECURITY FIX (2026-12-03) N36
		Log(ZUI_LOG_EVENT, Tr(L"Remote host: encrypted connection (Encrypt=yes, certificate validated).", L"Host remoto: conexão criptografada (Encrypt=yes, certificado validado).",
			L"Host remoto: conexión cifrada (Encrypt=yes, certificado validado).", L"Máy chủ từ xa: kết nối mã hóa (Encrypt=yes, chứng chỉ đã xác thực)."));
	g_temGuild = g_db.TabelaExiste(L"Guild") && g_db.TabelaExiste(L"GuildMember");
	{
		banco::Consulta q(g_db);
		g_temSerial = q.Executa(L"SELECT COUNT(*) FROM INFORMATION_SCHEMA.ROUTINES WHERE ROUTINE_NAME = 'WZ_GetItemSerial'") && q.Proxima() && q.LeInt(1) > 0;
	}
	if (!g_temSerial)
		Log(ZUI_LOG_WARNING, Tr(L"WZ_GetItemSerial not found: new items get serial 0.", L"WZ_GetItemSerial não existe: item novo sai com serial 0.",
			L"WZ_GetItemSerial no existe: objeto nuevo sale con serie 0.", L"Không có WZ_GetItemSerial: vật phẩm mới có số sê-ri 0."));
	AtualizaBarra();
	return true;
}

// Connection dialog until it connects or is canceled.
bool DialogoConexao()
{
	banco::Conexao c = g_db.Dados();
	if (c.host.empty())
		c = banco::Conexao();
	for (;;)
	{
		std::vector<ui::CampoDlg> campos(5);
		campos[0].rotulo = Tr(L"Server (host or host\\instance)", L"Servidor (host ou host\\instância)", L"Servidor (host o host\\instancia)", L"Máy chủ (host hoặc host\\instance)");
		campos[0].valor = c.host;
		campos[1].rotulo = Tr(L"Database", L"Banco", L"Base de datos", L"Cơ sở dữ liệu");
		campos[1].valor = c.banco;
		campos[2].rotulo = Tr(L"User", L"Usuário", L"Usuario", L"Người dùng");
		campos[2].valor = c.usuario;
		campos[3].rotulo = Tr(L"Password", L"Senha", L"Contraseña", L"Mật khẩu");
		campos[3].valor = c.senha;
		campos[3].tipo = 1;
		campos[4].rotulo = Tr(L"Windows authentication (no user and password)", L"Autenticação do Windows (sem usuário e senha)",
			L"Autenticación de Windows (sin usuario ni contraseña)", L"Xác thực Windows (không cần người dùng, mật khẩu)");
		campos[4].tipo = 2;
		campos[4].marcado = c.windows;
		const std::wstring texto = g_config.empty()
			? Tr(L"EMU\\config.xml was not found (the exe looks for it up to 4 folders above). Type the SQL Server data.",
				L"O EMU\\config.xml não foi achado (o exe procura até 4 pastas acima). Digite os dados do SQL Server.",
				L"No se encontró EMU\\config.xml (el exe lo busca hasta 4 carpetas arriba). Escribe los datos del SQL Server.",
				L"Không thấy EMU\\config.xml (exe tìm lên tối đa 4 thư mục). Hãy nhập thông tin SQL Server.")
			: Fmt(Tr(L"From %s. The password stays in memory only.", L"Lido de %s. A senha fica só na memória.", L"Leído de %s. La contraseña queda solo en memoria.", L"Đọc từ %s. Mật khẩu chỉ giữ trong bộ nhớ."), g_config.c_str());
		const int r = ui::Dialogo(g_janela, Tr(L"Connect to SQL Server", L"Conectar ao SQL Server", L"Conectar a SQL Server", L"Kết nối SQL Server"), texto, campos,
			{ Tr(L"Connect", L"Conectar", L"Conectar", L"Kết nối"), Tr(L"Cancel", L"Cancelar", L"Cancelar", L"Hủy") }, 0, 1);
		c.host = campos[0].valor;
		c.banco = campos[1].valor;
		c.usuario = campos[2].valor;
		c.senha = campos[3].valor;
		SecureZeroMemory(&campos[3].valor[0], campos[3].valor.size() * sizeof(wchar_t));
		c.windows = campos[4].marcado;
		if (r != 0)
			return false;
		if (Conecta(c))
			return true;
	}
}

void Reconecta(bool dialogo)
{
	if (!ResolveTudo())
		return;
	const banco::Conexao c = g_db.Dados();
	bool ok = false;
	if (!dialogo && !c.host.empty())
		ok = Conecta(c);
	if (!ok)
		ok = DialogoConexao();
	if (ok)
	{
		g_c.nova = false;
		g_p.carregado = g_inv.carregado = g_bau.carregado = false;
		EntraTela(g_tela);
		TextosTudo();
	}
}

//---------------------------------------------------------------------------------------------
// Window

//---------------------------------------------------------------------------------------------
// 3D items: client folder and the mode

// Turns on the 3D drawing with the client's Data folder (the one in ZoneEditor.ini, or found by walking up
// folders: <root>\Client\Data with the exe in <root>\MuServer). Says in the log why it did not turn on.
void IniciaCliente()
{
	wchar_t buf[MAX_PATH * 2] = {};
	g_modo3d = GetPrivateProfileIntW(L"Editor", L"Modo3D", 1, Ini().c_str()) != 0;
	GetPrivateProfileStringW(L"Editor", L"PastaCliente", L"", buf, ARRAYSIZE(buf), Ini().c_str());
	std::wstring pasta = buf;
	if (pasta.empty())
	{
		std::wstring achado = Procura(L"Client\\Data\\Player\\Player.bmd");
		if (!achado.empty())
			pasta = achado.substr(0, achado.size() - wcslen(L"\\Player\\Player.bmd"));
	}
	g_cliente.clear();
	g_motivo3d.clear();
	if (pasta.empty())
		g_motivo3d = Tr(L"client folder (Client\\Data) not found", L"pasta do cliente (Client\\Data) não achada",
			L"carpeta del cliente (Client\\Data) no encontrada", L"không thấy thư mục client (Client\\Data)");
	else
	{
		std::wstring erro;
		if (render::Inicia(pasta, erro))
			g_cliente = pasta;
		else
			g_motivo3d = erro;
	}
	// The game's tooltip: the client's Text.bmd, Item.bmd and Skill.bmd (Dica.cpp).
	if (!g_cliente.empty())
	{
		std::wstring erroDica;
		// Item name: the server's item(Kor).txt one (the client's Item.bmd may be in another language).
		dica::DefineNomeItem([](int tipo) { return g_cat.Carregado() ? g_cat.Nome(tipo) : std::wstring(); });
		if (!dica::CarregaCliente(g_cliente, erroDica))
			Log(ZUI_LOG_WARNING, Fmt(Tr(L"Game tooltip unavailable: %s", L"Tooltip do jogo indisponível: %s", L"Tooltip del juego no disponible: %s", L"Không có tooltip của game: %s"), erroDica.c_str()), true);
	}
	// Two-handed (TwoHand): weapon of width 2 or more, for the RenderItem3D angle.
	std::set<int> duas;
	for (int t = 0; t < itens::Tipo(6, 0); ++t)
		if (g_cat[t].existe && g_cat[t].largura >= 2)
			duas.insert(t);
	render::DefineDuasMaos(duas);
	if (!g_cliente.empty())
		Log(ZUI_LOG_NORMAL, Fmt(Tr(L"Client for the 3D items: %s", L"Cliente para os itens 3D: %s", L"Cliente para los objetos 3D: %s", L"Client cho vật phẩm 3D: %s"), g_cliente.c_str()));
	else
		Log(ZUI_LOG_WARNING, Fmt(Tr(L"Items in simple mode: %s.", L"Itens no modo simples: %s.", L"Objetos en modo simple: %s.", L"Vật phẩm ở chế độ đơn giản: %s."), g_motivo3d.c_str()), true);
	for (EditorItens* e : { &g_inv, &g_bau })
	{
		ui::GradeModo3D(e->grade, g_modo3d && render::Ativo());
		// In the inventory, the tooltip requirements are checked against the character; in the chest, they are not.
		const bool bau = e->bau;
		ui::DicaJogo dj;
		auto pers = [bau]() {
			dica::Personagem p;
			if (!bau && g_p.carregado && g_p.atual.nome == g_inv.dono)
			{
				p.tem = true;
				p.classe = g_p.atual.classe;
				p.nivel = g_p.atual.nivel;
				p.forca = g_p.atual.forca;
				p.agilidade = g_p.atual.agi;
				p.energia = g_p.atual.ene;
			}
			return p;
		};
		dj.pode = [](const itens::Item&) { return dica::Carregado(); };
		dj.mede = [pers](HDC dc, const itens::Item& it) { return dica::Mede(dc, dica::Monta(it, pers())); };
		dj.desenha = [pers](HDC dc, int x, int y, const itens::Item& it) { dica::Desenha(dc, x, y, dica::Monta(it, pers())); };
		ui::GradeDicaJogo(e->grade, dj);
		if (e->m3d)
		{
			ui::Marca(e->m3d, g_modo3d && render::Ativo());
			Liga(e->m3d, render::Ativo());
		}
	}
	AtualizaBarra();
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
	WritePrivateProfileStringW(L"Editor", L"Modo3D", sim ? L"1" : L"0", Ini().c_str());
	for (EditorItens* e : { &g_inv, &g_bau })
	{
		ui::GradeModo3D(e->grade, sim);
		ui::Marca(e->m3d, sim);
	}
	AtualizaBarra();
}

void EscolhePastaCliente()
{
	std::wstring escolhida;
	IFileOpenDialog* fd = nullptr;
	if (SUCCEEDED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&fd))))
	{
		DWORD op = 0;
		fd->GetOptions(&op);
		fd->SetOptions(op | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM);
		fd->SetTitle(Tr(L"Client Data folder (with Item and Player)", L"Pasta Data do cliente (com Item e Player)",
			L"Carpeta Data del cliente (con Item y Player)", L"Thư mục Data của client (có Item và Player)"));
		if (SUCCEEDED(fd->Show(g_janela)))
		{
			IShellItem* it = nullptr;
			if (SUCCEEDED(fd->GetResult(&it)))
			{
				PWSTR caminho = nullptr;
				if (SUCCEEDED(it->GetDisplayName(SIGDN_FILESYSPATH, &caminho)))
				{
					escolhida = caminho;
					CoTaskMemFree(caminho);
				}
				it->Release();
			}
		}
		fd->Release();
	}
	if (escolhida.empty())
		return;
	// Accepts the client folder (with Data inside) or Data itself.
	if (GetFileAttributesW((escolhida + L"\\Data\\Player\\Player.bmd").c_str()) != INVALID_FILE_ATTRIBUTES)
		escolhida += L"\\Data";
	WritePrivateProfileStringW(L"Editor", L"PastaCliente", escolhida.c_str(), Ini().c_str());
	WritePrivateProfileStringW(L"Editor", L"Modo3D", L"1", Ini().c_str());
	render::Finaliza();
	IniciaCliente();
	for (EditorItens* e : { &g_inv, &g_bau })
		InvalidateRect(e->grade, nullptr, FALSE);
}

void Sobre()
{
	ZuiAboutInfo ai{};
	ai.title = L"ZoneEditor 1.0";
	ai.lines = Tr(L"Account and item editor for the GameServer 0.96.40\nCopyright (C) 2026 ZoneDev",
		L"Editor de contas e itens do GameServer 0.96.40\nCopyright (C) 2026 ZoneDev",
		L"Editor de cuentas y objetos del GameServer 0.96.40\nCopyright (C) 2026 ZoneDev",
		L"Trình sửa tài khoản và vật phẩm cho GameServer 0.96.40\nCopyright (C) 2026 ZoneDev");
	if (!ZuiShowAbout(g_janela, &ai))
		MessageBoxW(g_janela, ai.title, L"ZoneEditor", MB_OK);
}

HMENU MontaMenu()
{
	HMENU barra = CreateMenu();
	HMENU arq = CreatePopupMenu();
	AppendMenuW(arq, MF_STRING, CMD_SALVAR, L"&Save\tCtrl+S");
	AppendMenuW(arq, MF_STRING, CMD_ATUALIZAR, L"&Reload\tF5");
	AppendMenuW(arq, MF_SEPARATOR, 0, nullptr);
	AppendMenuW(arq, MF_STRING, CMD_CONEXAO, L"&Connection...");
	AppendMenuW(arq, MF_STRING, CMD_RECONECTAR, L"Re&connect");
	AppendMenuW(arq, MF_STRING, CMD_PASTA_BACKUP, L"Open &backup folder");
	AppendMenuW(arq, MF_SEPARATOR, 0, nullptr);
	AppendMenuW(arq, MF_STRING, CMD_MODO3D, L"&Items in 3D (as in the game)");
	AppendMenuW(arq, MF_STRING, CMD_PASTA_CLIENTE, L"Client &folder...");
	AppendMenuW(arq, MF_SEPARATOR, 0, nullptr);
	AppendMenuW(arq, MF_STRING, CMD_SAIR, L"E&xit");
	AppendMenuW(barra, MF_POPUP, reinterpret_cast<UINT_PTR>(arq), L"&File");
	HMENU ajuda = CreatePopupMenu();
	AppendMenuW(ajuda, MF_STRING, CMD_SOBRE, L"&About...");
	AppendMenuW(barra, MF_POPUP, reinterpret_cast<UINT_PTR>(ajuda), L"&Help");
	return barra;
}

void RegistraTraducoes()
{
	ZuiMenuTrPopup(CMD_SALVAR, L"&File", L"&Arquivo", L"&Archivo", L"&Tệp");
	ZuiMenuTrPopup(CMD_SOBRE, L"&Help", L"Aj&uda", L"Ay&uda", L"&Trợ giúp");
	ZuiMenuTr(CMD_SALVAR, L"&Save\tCtrl+S", L"&Salvar\tCtrl+S", L"&Guardar\tCtrl+S", L"&Lưu\tCtrl+S");
	ZuiMenuTr(CMD_ATUALIZAR, L"&Reload\tF5", L"&Recarregar\tF5", L"&Recargar\tF5", L"&Tải lại\tF5");
	ZuiMenuTr(CMD_CONEXAO, L"&Connection...", L"&Conexão...", L"&Conexión...", L"&Kết nối...");
	ZuiMenuTr(CMD_RECONECTAR, L"Re&connect", L"Re&conectar", L"Re&conectar", L"Kết nối &lại");
	ZuiMenuTr(CMD_PASTA_BACKUP, L"Open &backup folder", L"Abrir a pasta de &backup", L"Abrir la carpeta de &copias", L"Mở thư mục &sao lưu");
	ZuiMenuTr(CMD_MODO3D, L"&Items in 3D (as in the game)", L"&Itens em 3D (como no jogo)", L"&Objetos en 3D (como en el juego)", L"&Vật phẩm 3D (như trong game)");
	ZuiMenuTr(CMD_PASTA_CLIENTE, L"Client &folder...", L"&Pasta do cliente...", L"Carpeta del &cliente...", L"Thư mục &client...");
	ZuiMenuTr(CMD_SAIR, L"E&xit", L"&Sair", L"&Salir", L"T&hoát");
	ZuiMenuTr(CMD_SOBRE, L"&About...", L"&Sobre...", L"&Acerca de...", L"&Giới thiệu...");
}

void ControleMudou(int id, WORD code, HWND ctl)
{
	(void)ctl;
	// Accounts
	if (id == ID_C_BUSCA && code == EN_CHANGE)
	{
		SetTimer(g_janela, TIMER_BUSCA_CONTA, 250, nullptr);
		return;
	}
	if ((id == ID_C_EMAIL || id == ID_C_SNO || id == ID_C_SENHA || id == ID_C_CONTA) && code == EN_CHANGE)
	{
		MarcaPendente(g_c.pendente);
		return;
	}
	if (code == BN_CLICKED)
	{
		switch (id)
		{
		case ID_C_BANIDA: MarcaPendente(g_c.pendente); return;
		case ID_C_SALVAR: SalvaConta(); return;
		case ID_C_PERSONAGENS: MostraTela(TELA_PERSONAGENS); return;
		case ID_C_BAU: MostraTela(TELA_BAU); return;
		case ID_C_APAGAR: ApagaConta(); return;
		case ID_P_BLOQ: case ID_P_TRAVA: case ID_P_GM: MarcaPendente(g_p.pendente); return;
		case ID_P_SALVAR: SalvaPersonagem(); return;
		case ID_P_LORENCIA: MoveLorencia(); return;
		case ID_P_ZERAPK: ZeraPk(); return;
		case ID_P_INVENTARIO: MostraTela(TELA_INVENTARIO); return;
		case ID_P_APAGAR: ApagaPersonagem(); return;
		}
	}
	// Characters
	if (id == ID_P_BUSCA && code == EN_CHANGE)
	{
		SetTimer(g_janela, TIMER_BUSCA_PERSONAGEM, 250, nullptr);
		return;
	}
	if (id >= ID_P_NIVEL && id <= ID_P_PKCONT && (code == EN_CHANGE || code == ui::ZN_MUDOU))
	{
		MarcaPendente(g_p.pendente);
		return;
	}
	if ((id == ID_P_CLASSE || id == ID_P_MAPA) && code == ui::ZN_MUDOU)
	{
		MarcaPendente(g_p.pendente);
		return;
	}
	// Item editors
	if (EditorItens* e = EditorDoId(id))
	{
		const int k = id - e->base;
		switch (k)
		{
		case I_GRADE:
			if (code == ui::ZN_SELECAO)
				MostraItem(*e);
			else if (code == ui::ZN_MUDOU)
				MarcaEditor(*e);
			else if (code == ui::ZN_APAGAR)
				RemoveItem(*e);
			else if (code == ui::ZN_RENDER)
				for (const std::wstring& m : render::Mensagens())
					Log(ZUI_LOG_WARNING, m, true);
			return;
		case I_GRUPO: case I_ITEM: case I_NIVEL: case I_OPCAO:
			if (code == ui::ZN_MUDOU)
				AplicaCampos(*e, k);
			return;
		case I_DUR:
			if (code == EN_CHANGE)
				AplicaCampos(*e, k);
			return;
		case I_ZEN: case I_SENHA:
			if (code == EN_CHANGE && !g_carregando && e->carregado && !e->pendente)
			{
				e->pendente = true;
				AtualizaBarra();
			}
			return;
		}
		if (code != BN_CLICKED)
			return;
		if (k == I_3D)
		{
			TrocaModo3D(ui::Marcado(e->m3d));
			return;
		}
		if (k == I_SKILL || k == I_SORTE || (k >= I_EXC0 && k < I_EXC0 + 6))
			AplicaCampos(*e, k);
		else if (k == I_NOVO) NovoItem(*e);
		else if (k == I_DUPLICAR) DuplicaItem(*e);
		else if (k == I_REMOVER) RemoveItem(*e);
		else if (k == I_COPIAR) CopiaParaOutro(*e);
		else if (k == I_LIMPAR) LimpaEditor(*e);
		else if (k == I_SALVAR) SalvaItens(*e);
	}
}

LRESULT Notificacao(NMHDR* n)
{
	if (n->idFrom == ID_C_LISTA || n->idFrom == ID_P_LISTA)
	{
		HWND lv = n->hwndFrom;
		if (n->code == LVN_ITEMCHANGED)
		{
			NMLISTVIEW* v = reinterpret_cast<NMLISTVIEW*>(n);
			if (g_carregando || !(v->uChanged & LVIF_STATE) || !(v->uNewState & LVIS_SELECTED) || (v->uOldState & LVIS_SELECTED))
				return 0;
			if (n->idFrom == ID_C_LISTA)
			{
				const std::string id = TextoLista(lv, v->iItem, 0);
				if (id == g_c.atual.id && !g_c.nova)
					return 0;
				if (!Resolve(TELA_CONTAS) || !TrocaConta(id))
				{
					g_carregando = true;
					SelecionaLinha(lv, g_c.atual.id);
					g_carregando = false;
					return 0;
				}
				g_c.nova = false;
				CarregaConta(id);
			}
			else
			{
				const std::string nome = TextoLista(lv, v->iItem, 0), conta = TextoLista(lv, v->iItem, 1);
				if (nome == g_p.atual.nome && g_p.carregado)
					return 0;
				if (!Resolve(TELA_PERSONAGENS) || !TrocaPersonagem(nome, conta))
				{
					g_carregando = true;
					SelecionaLinha(lv, g_p.atual.nome);
					g_carregando = false;
					return 0;
				}
				CarregaPersonagem(nome);
			}
			AtualizaBarra();
		}
		else if (n->code == NM_DBLCLK)
		{
			if (ListView_GetNextItem(lv, -1, LVNI_SELECTED) >= 0)
				MostraTela(n->idFrom == ID_C_LISTA ? TELA_PERSONAGENS : TELA_INVENTARIO);
		}
	}
	return 0;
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
		switch (id)
		{
		case CMD_SALVAR: Salva(g_tela); return 0;
		case CMD_ATUALIZAR: Recarrega(); return 0;
		case CMD_CONEXAO: Reconecta(true); return 0;
		case CMD_RECONECTAR: Reconecta(false); return 0;
		case CMD_PASTA_BACKUP: ShellExecuteW(h, nullptr, PastaBackup().c_str(), nullptr, nullptr, SW_SHOWNORMAL); return 0;
		case CMD_SAIR: PostMessageW(h, WM_CLOSE, 0, 0); return 0;
		case CMD_SOBRE: Sobre(); return 0;
		case CMD_MODO3D: TrocaModo3D(!g_modo3d); return 0;
		case CMD_PASTA_CLIENTE: EscolhePastaCliente(); return 0;
		case CMD_NOVA_CONTA: NovaConta(); return 0;
		case CMD_EXPORTAR: Exporta(); return 0;
		case CMD_RESTAURAR: Restaura(); return 0;
		case CMD_TELA_CONTAS: case CMD_TELA_PERSONAGENS: case CMD_TELA_INVENTARIO: case CMD_TELA_BAU:
			MostraTela((Tela)(id - CMD_TELA_CONTAS));
			return 0;
		}
		break;
	}
	case WM_NOTIFY:
		return Notificacao(reinterpret_cast<NMHDR*>(lp));
	case WM_INITMENUPOPUP:
		CheckMenuItem(reinterpret_cast<HMENU>(wp), CMD_MODO3D, MF_BYCOMMAND | (g_modo3d && render::Ativo() ? MF_CHECKED : MF_UNCHECKED));
		return 0;
	case WM_TIMER:
		if (wp == TIMER_BUSCA_CONTA)
		{
			KillTimer(h, wp);
			ListaContas();
			return 0;
		}
		if (wp == TIMER_BUSCA_PERSONAGEM)
		{
			KillTimer(h, wp);
			ListaPersonagens();
			return 0;
		}
		break;
	case WM_NCACTIVATE:
		// With the selector popup open, the window keeps the title bar active.
		if (!wp && ui::PopupAberto())
			return DefWindowProcW(h, msg, TRUE, lp);
		break;
	case WM_CLOSE:
		if (!ResolveTudo())
			return 0;
		if (render::Ativo())
		{
			int imagens = 0, desenhadas = 0;
			double ms = 0;
			render::Estatisticas(imagens, ms, desenhadas);
			Log(ZUI_LOG_NORMAL, Fmt(L"3D: %d images drawn in %.0f ms (%d cached).", desenhadas, ms, imagens), true);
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
	g_inst = inst;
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
	wc.lpszClassName = L"ZoneEmu ZoneEditor";
	RegisterClassExW(&wc);

	g_janela = CreateWindowExW(0, wc.lpszClassName, L"ZoneEditor", WS_OVERLAPPEDWINDOW,
		CW_USEDEFAULT, CW_USEDEFAULT, 1000, 700, nullptr, MontaMenu(), inst, nullptr);
	if (!g_janela)
		return 1;
	if (!ZuiInit(inst))
		return 1;
	RegistraTraducoes();
	ZuiConfig cfg;
	ZuiConfigDefaults(&cfg);
	cfg.initialWidth = 1400;
	cfg.initialHeight = 940;
	cfg.minWidth = 1180;
	cfg.minHeight = 880;
	cfg.collapseBelow = 1240;
	g_zui = ZuiAttach(g_janela, &cfg);
	if (!g_zui)
		return 1;
	ui::Inicia(inst, g_janela);
	ZuiSetLanguageCallback(AoTrocarIdioma, nullptr);

	// Item catalog and EMU config.
	const std::wstring itemTxt = Procura(L"Data\\lang\\kor\\item(Kor).txt");
	if (!itemTxt.empty() && g_cat.Carrega(itemTxt))
		Log(ZUI_LOG_NORMAL, L"item(Kor).txt: " + itemTxt);
	else
		Log(ZUI_LOG_WARNING, Tr(L"Data\\lang\\kor\\item(Kor).txt not found: items show as group/index, 1x1.",
			L"Data\\lang\\kor\\item(Kor).txt não achado: itens aparecem como grupo/índice, 1x1.",
			L"No se encontró Data\\lang\\kor\\item(Kor).txt: los objetos salen como grupo/índice, 1x1.",
			L"Không thấy Data\\lang\\kor\\item(Kor).txt: vật phẩm hiện dạng nhóm/chỉ số, 1x1."));

	CriaContas();
	CriaPersonagens();
	CriaEditor(g_inv, false);
	CriaEditor(g_bau, true);
	IniciaCliente();
	ZuiSetContent(g_zui, ZUI_CONTENT_HOST, 160);
	ZuiSetContentCallback(g_zui, AoMudarArea, nullptr);
	TextosTudo();
	Log(ZUI_LOG_NORMAL, L"ZoneEditor 1.0");

	ShowWindow(g_janela, mostrar);
	UpdateWindow(g_janela);

	banco::Conexao con;
	g_config = Procura(L"EMU\\config.xml");
	bool conectou = false;
	if (!g_config.empty() && banco::LeConfigEmu(g_config, con, g_md5))
	{
		Log(ZUI_LOG_NORMAL, L"config.xml: " + g_config);
		if (g_md5)
			Log(ZUI_LOG_WARNING, Tr(L"MD5 is on in the JoinServer: password change and account creation are disabled.",
				L"MD5 ligado no JoinServer: troca de senha e criação de conta desligadas.",
				L"MD5 activo en el JoinServer: cambio de contraseña y creación de cuenta desactivados.",
				L"JoinServer bật MD5: tắt đổi mật khẩu và tạo tài khoản."));
		conectou = Conecta(con);
		SecureZeroMemory(&con.senha[0], con.senha.size() * sizeof(wchar_t));
	}
	else
		Log(ZUI_LOG_WARNING, Tr(L"EMU\\config.xml not found.", L"EMU\\config.xml não achado.", L"No se encontró EMU\\config.xml.", L"Không thấy EMU\\config.xml."));
	if (!conectou)
		conectou = DialogoConexao();
	TextosTudo();
	if (conectou)
		EntraTela(g_tela);
	AtualizaBarra();

	MSG m;
	while (GetMessageW(&m, nullptr, 0, 0) > 0)
	{
		// Window shortcuts: Ctrl+S saves, F5 reloads (with focus on any field).
		if (m.message == WM_KEYDOWN && !ui::PopupAberto() && (m.hwnd == g_janela || IsChild(g_janela, m.hwnd)) && IsWindowEnabled(g_janela))
		{
			if (m.wParam == VK_F5)
			{
				PostMessageW(g_janela, WM_COMMAND, CMD_ATUALIZAR, 0);
				continue;
			}
			if (m.wParam == 'S' && (GetKeyState(VK_CONTROL) & 0x8000))
			{
				PostMessageW(g_janela, WM_COMMAND, CMD_SALVAR, 0);
				continue;
			}
		}
		// Tab between the screen fields.
		HWND foco = GetFocus();
		if (foco && foco != g_janela && IsChild(g_janela, foco) && IsDialogMessageW(g_janela, &m))
			continue;
		TranslateMessage(&m);
		DispatchMessageW(&m);
	}
	render::Finaliza();
	ui::Finaliza();
	ZuiShutdown();
	return static_cast<int>(m.wParam);
}
