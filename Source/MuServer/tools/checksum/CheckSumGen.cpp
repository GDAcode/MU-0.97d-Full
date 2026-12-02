// CheckSumGen: builds CheckSum.dat (1024 DWORDs) for a main.exe, with the same sum the client
// itself computes. A windowed tool (ZoneEmu kit, ui/zoneui) for whoever
// rebuilds the client.
//
// On entering the game the GS picks a key from 0 to 1023, the client answers with the sum of its
// executable for that key and the GS compares it with that slot of the table (CMultiCheckSum::CompareCheckSum,
// 0x0049C7F0); if it differs, it disconnects. The sum was read from main.exe (0x00412510).
//
// Usage:
//   CheckSumGen.exe                      window; finds Client\main.exe and Data\lang\<Language>\CheckSum.dat
//                                        walking up from the program's folder
//   CheckSumGen.exe main.exe             window with main.exe already chosen (drop onto the icon)
//   CheckSumGen.exe main.exe OUTPUT      no window; exit code 0 if written
//
// On opening, the window checks whether CheckSum.dat matches main.exe, and checks again when either
// changes (when the window is activated). The previous CheckSum.dat is kept as CheckSum.dat.bak.

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <commdlg.h>
#include <shellapi.h>
#include <shlobj.h>
#include <shlwapi.h>

#include <cstdint>
#include <cstring>
#include <cwchar>
#include <string>
#include <vector>

#include "zoneui.h"
#include "resource.h"

#pragma comment(lib, "comdlg32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "shlwapi.lib")

namespace {

constexpr int kChaves = 1024;

// The client's sum, for all 1024 keys at once:
//   r = key << 9
//   for each DWORD w of the file, at index i:
//       (key + i) % 3 == 0:  r ^= w
//                     == 1:  r += w
//                     == 2:  r = (r << (w % 11)) ^ w
//       r ^= (r + key) >> ((i & 15) + 3)
// Progress goes from 0 to 100 through the callback.
template <class Progresso>
void CalculaTabela(const std::vector<uint8_t>& arquivo, uint32_t (&r)[kChaves], Progresso progresso)
{
	const size_t n = arquivo.size() / 4;
	const uint32_t* ws = reinterpret_cast<const uint32_t*>(arquivo.data());
	for (uint32_t k = 0; k < kChaves; ++k)
		r[k] = k << 9;
	int ultimo = -1;
	for (size_t i = 0; i < n; ++i)
	{
		const uint32_t w = ws[i];
		const uint32_t desloc = w % 11;
		const uint32_t sh = static_cast<uint32_t>(i & 15) + 3;
		const uint32_t fase = static_cast<uint32_t>(i % 3);
		for (uint32_t k = 0; k < kChaves; ++k)
		{
			uint32_t v = r[k];
			switch ((k + fase) % 3)
			{
			case 0: v ^= w; break;
			case 1: v += w; break;
			default: v = (v << desloc) ^ w; break;
			}
			v ^= (v + k) >> sh;
			r[k] = v;
		}
		const int pct = static_cast<int>(i * 100 / n);
		if (pct != ultimo)
		{
			ultimo = pct;
			progresso(pct);
		}
	}
	progresso(100);
}

bool LeArquivo(const std::wstring& caminho, std::vector<uint8_t>& dados)
{
	HANDLE h = CreateFileW(caminho.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
	if (h == INVALID_HANDLE_VALUE)
		return false;
	LARGE_INTEGER tam{};
	bool ok = GetFileSizeEx(h, &tam) && tam.QuadPart > 0 && tam.QuadPart < (256LL << 20);
	if (ok)
	{
		dados.resize(static_cast<size_t>(tam.QuadPart));
		DWORD lidos = 0;
		ok = ReadFile(h, dados.data(), static_cast<DWORD>(dados.size()), &lidos, nullptr) && lidos == dados.size();
	}
	CloseHandle(h);
	return ok;
}

// Writes the table; the previous CheckSum.dat is kept as CheckSum.dat.bak.
bool GravaTabela(const std::wstring& caminho, const uint32_t (&r)[kChaves])
{
	wchar_t pasta[MAX_PATH * 2];
	wcscpy_s(pasta, caminho.c_str());
	if (PathRemoveFileSpecW(pasta) && pasta[0])
		SHCreateDirectoryExW(nullptr, pasta, nullptr);
	if (PathFileExistsW(caminho.c_str()))
		CopyFileW(caminho.c_str(), (caminho + L".bak").c_str(), FALSE);
	HANDLE h = CreateFileW(caminho.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
	if (h == INVALID_HANDLE_VALUE)
		return false;
	DWORD gravados = 0;
	const bool ok = WriteFile(h, r, sizeof(r), &gravados, nullptr) && gravados == sizeof(r);
	CloseHandle(h);
	return ok;
}

std::wstring PastaDoPrograma()
{
	wchar_t buf[MAX_PATH * 2];
	GetModuleFileNameW(nullptr, buf, ARRAYSIZE(buf));
	PathRemoveFileSpecW(buf);
	return buf;
}

std::wstring Procura(std::initializer_list<const wchar_t*> relativos);

// The CheckSum.dat the GameServer reads: Data\lang\<Language of commonserver.cfg>\CheckSum.dat; if that
// file is missing the GS falls back to lang\kor (Gamemain.cpp). Empty: Data not found.
std::wstring LocalizaDat()
{
	static const wchar_t* const kIdiomas[] = { L"kor", L"eng", L"jpn", L"chs", L"tai", L"tha" };
	const std::wstring cfg = Procura({ L"MuServer\\Data\\commonserver.cfg", L"Data\\commonserver.cfg" });
	if (cfg.empty())
		return Procura({ L"MuServer\\Data\\lang\\kor\\CheckSum.dat", L"Data\\lang\\kor\\CheckSum.dat" });
	wchar_t data[MAX_PATH * 2];
	wcscpy_s(data, cfg.c_str());
	PathRemoveFileSpecW(data);
	wchar_t txt[16] = {};
	GetPrivateProfileStringW(L"GameServerInfo", L"Language", L"0", txt, ARRAYSIZE(txt), cfg.c_str());
	int idioma = _wtoi(txt);
	if (idioma < 0 || idioma > 5)
		idioma = 0;
	const std::wstring lang = std::wstring(data) + L"\\lang\\";
	const std::wstring doIdioma = lang + kIdiomas[idioma];
	const std::wstring kor = lang + L"kor";
	if (PathFileExistsW((doIdioma + L"\\CheckSum.dat").c_str()))
		return doIdioma + L"\\CheckSum.dat";
	if (idioma != 0 && PathFileExistsW((kor + L"\\CheckSum.dat").c_str()))
		return kor + L"\\CheckSum.dat";
	if (PathIsDirectoryW(doIdioma.c_str()))
		return doIdioma + L"\\CheckSum.dat";
	if (PathIsDirectoryW(kor.c_str()))
		return kor + L"\\CheckSum.dat";
	return L"";
}

// Walks up to 4 folders from the program's folder looking for one of the relative paths.
std::wstring Procura(std::initializer_list<const wchar_t*> relativos)
{
	std::wstring pasta = PastaDoPrograma();
	for (int nivel = 0; nivel < 5; ++nivel)
	{
		for (const wchar_t* rel : relativos)
		{
			wchar_t buf[MAX_PATH * 2];
			if (PathCombineW(buf, pasta.c_str(), rel) && PathFileExistsW(buf))
				return buf;
		}
		wchar_t pai[MAX_PATH * 2];
		wcscpy_s(pai, pasta.c_str());
		if (!PathRemoveFileSpecW(pai) || pasta == pai)
			break;
		pasta = pai;
	}
	return L"";
}

// Date and size of a file (to tell whether it changed). Zero: it does not exist.
struct Marca
{
	ULONGLONG escrita = 0;
	ULONGLONG tamanho = 0;
	bool operator!=(const Marca& o) const { return escrita != o.escrita || tamanho != o.tamanho; }
};

Marca MarcaDe(const std::wstring& caminho)
{
	Marca m;
	WIN32_FILE_ATTRIBUTE_DATA a;
	if (!caminho.empty() && GetFileAttributesExW(caminho.c_str(), GetFileExInfoStandard, &a))
	{
		m.escrita = (static_cast<ULONGLONG>(a.ftLastWriteTime.dwHighDateTime) << 32) | a.ftLastWriteTime.dwLowDateTime;
		m.tamanho = (static_cast<ULONGLONG>(a.nFileSizeHigh) << 32) | a.nFileSizeLow;
	}
	return m;
}

// ---------------------------------------------------------------------------------------------
// Window (ZoneEmu kit)

const wchar_t* Tr(const wchar_t* en, const wchar_t* pt, const wchar_t* es, const wchar_t* vi)
{
	return ZuiTr(en, pt, es, vi);
}

enum : UINT
{
	CMD_ESCOLHE_EXE = 100,
	CMD_ESCOLHE_DAT,
	CMD_GERAR,
	CMD_CONFERIR,
	CMD_SAIR,
	CMD_ABRE_PASTA,
	CMD_SOBRE,
};

constexpr UINT WM_APP_PROGRESSO = WM_APP + 1;
constexpr UINT WM_APP_FIM = WM_APP + 2;

// State of CheckSum.dat relative to main.exe.
enum class Estado
{
	SemArquivos,	// main.exe or the CheckSum.dat path is missing
	Conferindo,
	Gerando,
	EmDia,			// the table matches main.exe
	Desatualizado,	// exists and does not match
	NaoExiste,		// main.exe exists and CheckSum.dat does not yet
	Erro,
};

struct Trabalho
{
	HWND janela;
	std::wstring exe;
	std::wstring dat;
	bool gravar;	// false: only check
};

struct Resultado
{
	bool gravar;
	bool leuExe;
	bool gravou;
	bool existiaDat;
	bool bate;
	uint32_t chave246;
	// CheckSum1..9.dat in the same folder: the GameServer loads them too and lets in a main.exe that
	// matches ANY of the tables (CMultiCheckSum::LoadFile/CompareCheckSum).
	std::vector<std::pair<std::wstring, bool>> extras;	// file, matches this main.exe
};

HINSTANCE g_inst;
HWND g_janela;
ZuiWindow* g_zui;
std::wstring g_exe, g_dat;
Marca g_marcaExe, g_marcaDat;
Estado g_estado = Estado::SemArquivos;
int g_progresso = -1;
bool g_ocupado, g_reconferir;
wchar_t g_tamanhoExe[32];

DWORD WINAPI ThreadTrabalho(void* p)
{
	Trabalho* t = static_cast<Trabalho*>(p);
	Resultado* res = new Resultado{ t->gravar, false, false, false, false, 0, {} };
	std::vector<uint8_t> dados;
	if (LeArquivo(t->exe, dados))
	{
		res->leuExe = true;
		uint32_t r[kChaves];
		HWND janela = t->janela;
		CalculaTabela(dados, r, [janela](int pct) { PostMessageW(janela, WM_APP_PROGRESSO, pct, 0); });
		res->chave246 = r[246];
		std::vector<uint8_t> atual;
		res->existiaDat = LeArquivo(t->dat, atual);
		res->bate = res->existiaDat && atual.size() == sizeof(r) && memcmp(atual.data(), r, sizeof(r)) == 0;
		if (t->gravar)
		{
			res->gravou = GravaTabela(t->dat, r);
			if (res->gravou)
				res->bate = true;
		}
		wchar_t pasta[MAX_PATH * 2];
		wcscpy_s(pasta, t->dat.c_str());
		PathRemoveFileSpecW(pasta);
		for (int i = 1; i <= 9; ++i)
		{
			wchar_t nome[MAX_PATH * 2];
			swprintf_s(nome, L"%s\\CheckSum%d.dat", pasta, i);
			std::vector<uint8_t> extra;
			if (LeArquivo(nome, extra))
				res->extras.emplace_back(nome, extra.size() >= sizeof(r) && memcmp(extra.data(), r, sizeof(r)) == 0);
		}
	}
	PostMessageW(t->janela, WM_APP_FIM, 0, reinterpret_cast<LPARAM>(res));
	delete t;
	return 0;
}

void Log(int tipo, const std::wstring& texto)
{
	if (g_zui)
		ZuiLogAdd(g_zui, tipo, nullptr, texto.c_str());
}

void AtualizaTela();

void Inicia(bool gravar)
{
	if (g_ocupado)
	{
		if (!gravar)
			g_reconferir = true;
		return;
	}
	if (g_exe.empty() || !PathFileExistsW(g_exe.c_str()))
	{
		g_estado = Estado::SemArquivos;
		if (gravar)
			Log(ZUI_LOG_WARNING, Tr(L"Choose the client main.exe first.", L"Escolha primeiro o main.exe do cliente.",
				L"Elige primero el main.exe del cliente.", L"Hãy chọn main.exe của client trước."));
		AtualizaTela();
		return;
	}
	if (g_dat.empty())
	{
		g_estado = Estado::SemArquivos;
		if (gravar)
			Log(ZUI_LOG_WARNING, Tr(L"Choose where to save CheckSum.dat (MuServer\\Data\\lang\\...).",
				L"Escolha onde gravar o CheckSum.dat (MuServer\\Data\\lang\\...).",
				L"Elige dónde guardar CheckSum.dat (MuServer\\Data\\lang\\...).",
				L"Hãy chọn nơi lưu CheckSum.dat (MuServer\\Data\\lang\\...)."));
		AtualizaTela();
		return;
	}
	g_ocupado = true;
	g_reconferir = false;
	g_progresso = 0;
	g_estado = gravar ? Estado::Gerando : Estado::Conferindo;
	g_marcaExe = MarcaDe(g_exe);
	g_marcaDat = MarcaDe(g_dat);
	AtualizaTela();
	Trabalho* t = new Trabalho{ g_janela, g_exe, g_dat, gravar };
	HANDLE h = CreateThread(nullptr, 0, ThreadTrabalho, t, 0, nullptr);
	if (h)
	{
		CloseHandle(h);
		return;
	}
	// Without the thread the window stayed on "Checking" forever.
	delete t;
	g_ocupado = false;
	g_reconferir = false;
	g_progresso = -1;
	g_estado = Estado::Erro;
	Log(ZUI_LOG_ERROR, Tr(L"Could not start the work thread. Try again.", L"Não deu para iniciar a thread de trabalho. Tente de novo.",
		L"No se pudo iniciar el hilo de trabajo. Inténtalo de nuevo.", L"Không khởi động được luồng xử lý. Hãy thử lại."));
	AtualizaTela();
}

void Termina(Resultado* res)
{
	g_ocupado = false;
	g_progresso = -1;
	wchar_t num[16];
	swprintf_s(num, L"%u", res->chave246);
	if (!res->leuExe)
	{
		g_estado = Estado::Erro;
		Log(ZUI_LOG_ERROR, std::wstring(Tr(L"Could not read ", L"Não foi possível ler ", L"No se pudo leer ", L"Không đọc được ")) + g_exe);
	}
	else if (res->gravar && !res->gravou)
	{
		g_estado = Estado::Erro;
		Log(ZUI_LOG_ERROR, std::wstring(Tr(L"Could not write ", L"Não foi possível gravar ", L"No se pudo escribir ", L"Không ghi được ")) + g_dat +
			Tr(L" (is the folder read-only?)", L" (a pasta é somente leitura?)", L" (¿la carpeta es de solo lectura?)", L" (thư mục chỉ đọc?)"));
	}
	else if (res->gravar)
	{
		g_estado = Estado::EmDia;
		Log(ZUI_LOG_EVENT, Tr(L"CheckSum.dat written and matching this main.exe.", L"CheckSum.dat gravado, batendo com este main.exe.",
			L"CheckSum.dat guardado, coincide con este main.exe.", L"Đã ghi CheckSum.dat, khớp với main.exe này."));
		if (res->existiaDat)
			Log(ZUI_LOG_NORMAL, Tr(L"Previous table kept as CheckSum.dat.bak.", L"Tabela anterior guardada como CheckSum.dat.bak.",
				L"Tabla anterior guardada como CheckSum.dat.bak.", L"Bảng cũ được giữ là CheckSum.dat.bak."));
		Log(ZUI_LOG_NORMAL, std::wstring(Tr(L"Key 246 = ", L"Chave 246 = ", L"Clave 246 = ", L"Khóa 246 = ")) + num);
		Log(ZUI_LOG_WARNING, Tr(L"Restart the GameServer to load the new table.", L"Reinicie o GameServer para carregar a tabela nova.",
			L"Reinicia el GameServer para cargar la tabla nueva.", L"Khởi động lại GameServer để nạp bảng mới."));
	}
	else if (res->bate)
	{
		g_estado = Estado::EmDia;
		Log(ZUI_LOG_NORMAL, Tr(L"CheckSum.dat matches this main.exe. Nothing to do.", L"O CheckSum.dat bate com este main.exe. Nada a fazer.",
			L"CheckSum.dat coincide con este main.exe. Nada que hacer.", L"CheckSum.dat khớp với main.exe này. Không cần làm gì."));
	}
	else if (!res->existiaDat)
	{
		g_estado = Estado::NaoExiste;
		Log(ZUI_LOG_WARNING, Tr(L"CheckSum.dat does not exist yet. Click Generate.", L"O CheckSum.dat ainda não existe. Clique em Gerar.",
			L"CheckSum.dat aún no existe. Pulsa Generar.", L"CheckSum.dat chưa tồn tại. Bấm Tạo."));
	}
	else
	{
		g_estado = Estado::Desatualizado;
		Log(ZUI_LOG_WARNING, Tr(L"Out of date: the GameServer will disconnect this client. Click Generate.",
			L"Desatualizado: o GameServer vai derrubar este cliente. Clique em Gerar.",
			L"Desactualizado: el GameServer desconectará este cliente. Pulsa Generar.",
			L"Lỗi thời: GameServer sẽ ngắt kết nối client này. Bấm Tạo."));
	}
	for (const auto& x : res->extras)
	{
		if (x.second)
			Log(ZUI_LOG_NORMAL, x.first + Tr(L": the GameServer also loads this table (it matches this main.exe).",
				L": o GameServer também carrega esta tabela (ela bate com este main.exe).",
				L": el GameServer también carga esta tabla (coincide con este main.exe).",
				L": GameServer cũng nạp bảng này (khớp với main.exe này)."));
		else
			Log(ZUI_LOG_WARNING, x.first + Tr(L": the GameServer also loads this table and accepts any main.exe that matches it. If it is from an old main.exe, delete it.",
				L": o GameServer também carrega esta tabela e aceita qualquer main.exe que bata com ela. Se for de um main.exe antigo, apague.",
				L": el GameServer también carga esta tabla y acepta cualquier main.exe que coincida con ella. Si es de un main.exe antiguo, bórrala.",
				L": GameServer cũng nạp bảng này và chấp nhận mọi main.exe khớp với nó. Nếu là của main.exe cũ, hãy xóa."));
	}
	delete res;
	if (g_reconferir)
		Inicia(false);
	else
		AtualizaTela();
}

void TrocaExe(const std::wstring& caminho)
{
	g_exe = caminho;
	Log(ZUI_LOG_NORMAL, std::wstring(L"main.exe: ") + caminho);
	Inicia(false);
}

void TrocaDat(const std::wstring& caminho)
{
	g_dat = caminho;
	Log(ZUI_LOG_NORMAL, std::wstring(L"CheckSum.dat: ") + caminho);
	Inicia(false);
}

void EscolheExe()
{
	wchar_t buf[MAX_PATH * 2] = {};
	wcscpy_s(buf, g_exe.c_str());
	OPENFILENAMEW ofn{};
	ofn.lStructSize = sizeof(ofn);
	ofn.hwndOwner = g_janela;
	ofn.lpstrFilter = L"main.exe\0*.exe\0*.*\0*.*\0";
	ofn.lpstrFile = buf;
	ofn.nMaxFile = ARRAYSIZE(buf);
	ofn.lpstrTitle = Tr(L"Choose the client main.exe", L"Escolha o main.exe do cliente", L"Elige el main.exe del cliente", L"Chọn main.exe của client");
	ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
	if (GetOpenFileNameW(&ofn))
		TrocaExe(buf);
}

void EscolheDat()
{
	wchar_t buf[MAX_PATH * 2] = {};
	wcscpy_s(buf, g_dat.empty() ? L"CheckSum.dat" : g_dat.c_str());
	OPENFILENAMEW ofn{};
	ofn.lStructSize = sizeof(ofn);
	ofn.hwndOwner = g_janela;
	ofn.lpstrFilter = L"CheckSum.dat\0CheckSum.dat\0*.*\0*.*\0";
	ofn.lpstrFile = buf;
	ofn.nMaxFile = ARRAYSIZE(buf);
	ofn.lpstrTitle = Tr(L"Save CheckSum.dat (MuServer\\Data\\lang\\...)", L"Gravar o CheckSum.dat (MuServer\\Data\\lang\\...)",
		L"Guardar CheckSum.dat (MuServer\\Data\\lang\\...)", L"Lưu CheckSum.dat (MuServer\\Data\\lang\\...)");
	ofn.Flags = OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
	if (GetSaveFileNameW(&ofn))
		TrocaDat(buf);
}

void AbrePasta()
{
	if (g_dat.empty())
		return;
	std::wstring args = L"/select,\"" + g_dat + L"\"";
	ShellExecuteW(g_janela, nullptr, L"explorer.exe", args.c_str(), nullptr, SW_SHOWNORMAL);
}

void Sobre()
{
	ZuiAboutInfo ai{};
	ai.title = L"CheckSumGen 1.0";
	ai.lines = Tr(L"CheckSum.dat generator for the GameServer 0.96.40\nCopyright (C) 2026 ZoneDev",
		L"Gerador do CheckSum.dat do GameServer 0.96.40\nCopyright (C) 2026 ZoneDev",
		L"Generador de CheckSum.dat para el GameServer 0.96.40\nCopyright (C) 2026 ZoneDev",
		L"Trình tạo CheckSum.dat cho GameServer 0.96.40\nCopyright (C) 2026 ZoneDev");
	if (!ZuiShowAbout(g_janela, &ai))
		MessageBoxW(g_janela, ai.title, L"CheckSumGen", MB_OK);
}

HMENU MontaMenu()
{
	HMENU barra = CreateMenu();
	HMENU arq = CreatePopupMenu();
	AppendMenuW(arq, MF_STRING, CMD_ESCOLHE_EXE, L"&Choose main.exe...\tCtrl+O");
	AppendMenuW(arq, MF_STRING, CMD_ESCOLHE_DAT, L"Choose &CheckSum.dat...");
	AppendMenuW(arq, MF_SEPARATOR, 0, nullptr);
	AppendMenuW(arq, MF_STRING, CMD_GERAR, L"&Generate CheckSum.dat\tF5");
	AppendMenuW(arq, MF_STRING, CMD_CONFERIR, L"C&heck again");
	AppendMenuW(arq, MF_STRING, CMD_ABRE_PASTA, L"&Open folder of CheckSum.dat");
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
	ZuiMenuTrPopup(CMD_ESCOLHE_EXE, L"&File", L"&Arquivo", L"&Archivo", L"&Tệp");
	ZuiMenuTrPopup(CMD_SOBRE, L"&Help", L"Aj&uda", L"Ay&uda", L"&Trợ giúp");
	ZuiMenuTr(CMD_ESCOLHE_EXE, L"&Choose main.exe...\tCtrl+O", L"&Escolher o main.exe...\tCtrl+O", L"&Elegir main.exe...\tCtrl+O", L"&Chọn main.exe...\tCtrl+O");
	ZuiMenuTr(CMD_ESCOLHE_DAT, L"Choose &CheckSum.dat...", L"Escolher o &CheckSum.dat...", L"Elegir &CheckSum.dat...", L"Chọn &CheckSum.dat...");
	ZuiMenuTr(CMD_GERAR, L"&Generate CheckSum.dat\tF5", L"&Gerar o CheckSum.dat\tF5", L"&Generar CheckSum.dat\tF5", L"&Tạo CheckSum.dat\tF5");
	ZuiMenuTr(CMD_CONFERIR, L"C&heck again", L"C&onferir de novo", L"C&omprobar de nuevo", L"&Kiểm tra lại");
	ZuiMenuTr(CMD_ABRE_PASTA, L"&Open folder of CheckSum.dat", L"A&brir a pasta do CheckSum.dat", L"A&brir la carpeta de CheckSum.dat", L"&Mở thư mục chứa CheckSum.dat");
	ZuiMenuTr(CMD_SAIR, L"E&xit", L"&Sair", L"&Salir", L"T&hoát");
	ZuiMenuTr(CMD_SOBRE, L"&About...", L"&Sobre...", L"&Acerca de...", L"&Giới thiệu...");
}

void AtualizaBotoes()
{
	ZuiAction a[3]{};
	a[0].label = Tr(L"Choose main.exe", L"Escolher main.exe", L"Elegir main.exe", L"Chọn main.exe");
	a[0].cmd = CMD_ESCOLHE_EXE;
	a[1].label = Tr(L"Choose CheckSum.dat", L"Escolher CheckSum.dat", L"Elegir CheckSum.dat", L"Chọn CheckSum.dat");
	a[1].cmd = CMD_ESCOLHE_DAT;
	a[2].label = Tr(L"Generate", L"Gerar", L"Generar", L"Tạo");
	a[2].cmd = CMD_GERAR;
	a[2].primary = TRUE;
	ZuiSetActions(g_zui, a, 3);
	ZuiSetTitle(g_zui, L"Checksum");
	ZuiSetNavCaption(g_zui, Tr(L"FILES", L"ARQUIVOS", L"ARCHIVOS", L"TỆP"));
}

void AoTrocarIdioma(int, void*)
{
	AtualizaBotoes();
	AtualizaTela();
}

void AtualizaTela()
{
	if (!g_zui)
		return;
	const bool temExe = !g_exe.empty() && PathFileExistsW(g_exe.c_str());

	const wchar_t* datStatus = L"";
	int datState = ZUI_STATE_NONE;
	const wchar_t* datValor = L"-";
	switch (g_estado)
	{
	case Estado::SemArquivos: datValor = Tr(L"Choose the files", L"Escolha os arquivos", L"Elige los archivos", L"Chọn các tệp"); break;
	case Estado::Conferindo: datStatus = Tr(L"checking", L"conferindo", L"comprobando", L"đang kiểm"); datValor = Tr(L"Checking...", L"Conferindo...", L"Comprobando...", L"Đang kiểm tra..."); break;
	case Estado::Gerando: datStatus = Tr(L"writing", L"gravando", L"escribiendo", L"đang ghi"); datValor = Tr(L"Generating...", L"Gerando...", L"Generando...", L"Đang tạo..."); break;
	case Estado::EmDia: datStatus = Tr(L"up to date", L"em dia", L"al día", L"khớp"); datState = ZUI_STATE_ON; datValor = Tr(L"Up to date", L"Em dia", L"Al día", L"Đã khớp"); break;
	case Estado::Desatualizado: datStatus = Tr(L"out of date", L"desatualizado", L"desactualizado", L"lỗi thời"); datState = ZUI_STATE_OFF; datValor = Tr(L"Out of date", L"Desatualizado", L"Desactualizado", L"Lỗi thời"); break;
	case Estado::NaoExiste: datStatus = Tr(L"missing", L"não existe", L"no existe", L"chưa có"); datState = ZUI_STATE_OFF; datValor = Tr(L"Not created", L"Não existe", L"No existe", L"Chưa có"); break;
	case Estado::Erro: datStatus = Tr(L"error", L"erro", L"error", L"lỗi"); datState = ZUI_STATE_OFF; datValor = Tr(L"Error (see log)", L"Erro (ver log)", L"Error (ver log)", L"Lỗi (xem log)"); break;
	}

	ZuiServerItem s[2]{};
	s[0].name = L"main.exe";
	s[0].status = temExe ? Tr(L"found", L"achado", L"encontrado", L"đã tìm thấy") : Tr(L"missing", L"não achado", L"no encontrado", L"không thấy");
	s[0].state = temExe ? ZUI_STATE_ON : ZUI_STATE_OFF;
	s[1].name = L"CheckSum.dat";
	s[1].status = datStatus;
	s[1].state = datState;
	ZuiSetServers(g_zui, s, 2);

	g_tamanhoExe[0] = 0;
	if (temExe)
	{
		const Marca m = MarcaDe(g_exe);
		swprintf_s(g_tamanhoExe, L"%.2f MB", m.tamanho / (1024.0 * 1024.0));
	}
	static wchar_t progresso[16];
	if (g_progresso >= 0)
		swprintf_s(progresso, L"%d%%", g_progresso);
	else
		wcscpy_s(progresso, g_estado == Estado::EmDia ? L"100%" : L"-");

	ZuiCard c[3]{};
	c[0].label = Tr(L"Client main.exe", L"main.exe do cliente", L"main.exe del cliente", L"main.exe của client");
	c[0].value = temExe ? PathFindFileNameW(g_exe.c_str()) : Tr(L"Not found", L"Não achado", L"No encontrado", L"Không thấy");
	c[0].accent = g_tamanhoExe[0] ? g_tamanhoExe : nullptr;
	c[0].smallValue = TRUE;
	c[1].label = L"CheckSum.dat";
	c[1].value = datValor;
	c[1].smallValue = TRUE;
	c[2].label = Tr(L"Progress", L"Progresso", L"Progreso", L"Tiến độ");
	c[2].value = progresso;
	ZuiSetCards(g_zui, c, 3);

	ZuiSetFooter(g_zui, Tr(L"Table", L"Tabela", L"Tabla", L"Bảng"), Tr(L"1024 keys", L"1024 chaves", L"1024 claves", L"1024 khóa"),
		Tr(L"Drag main.exe onto the window", L"Arraste o main.exe para a janela", L"Arrastra main.exe a la ventana", L"Kéo main.exe vào cửa sổ"));
	ZuiSetSubtitle(g_zui, Tr(L"CheckSumGen · CheckSum.dat for the GameServer 0.96.40",
		L"CheckSumGen · CheckSum.dat do GameServer 0.96.40",
		L"CheckSumGen · CheckSum.dat para el GameServer 0.96.40",
		L"CheckSumGen · CheckSum.dat cho GameServer 0.96.40"));
	ZuiInvalidate(g_zui);
}

// Back to the window: if main.exe or CheckSum.dat changed (rebuilt, replaced), check again.
void ConfereSeMudou()
{
	if (g_ocupado || g_exe.empty())
		return;
	if (MarcaDe(g_exe) != g_marcaExe || MarcaDe(g_dat) != g_marcaDat)
	{
		Log(ZUI_LOG_NORMAL, Tr(L"A file changed. Checking again.", L"Um arquivo mudou. Conferindo de novo.",
			L"Un archivo cambió. Comprobando de nuevo.", L"Có tệp đã thay đổi. Đang kiểm tra lại."));
		Inicia(false);
	}
}

LRESULT CALLBACK ProcJanela(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
	LRESULT r;
	if (ZuiHandleMessage(g_zui, h, msg, wp, lp, &r))
		return r;

	switch (msg)
	{
	case WM_COMMAND:
		switch (LOWORD(wp))
		{
		case CMD_ESCOLHE_EXE: EscolheExe(); return 0;
		case CMD_ESCOLHE_DAT: EscolheDat(); return 0;
		case CMD_GERAR: Inicia(true); return 0;
		case CMD_CONFERIR: Inicia(false); return 0;
		case CMD_ABRE_PASTA: AbrePasta(); return 0;
		case CMD_SAIR: PostMessageW(h, WM_CLOSE, 0, 0); return 0;
		case CMD_SOBRE: Sobre(); return 0;
		}
		break;
	case WM_INITMENUPOPUP:
	{
		HMENU m = reinterpret_cast<HMENU>(wp);
		EnableMenuItem(m, CMD_GERAR, MF_BYCOMMAND | (g_ocupado ? MF_GRAYED : MF_ENABLED));
		EnableMenuItem(m, CMD_CONFERIR, MF_BYCOMMAND | (g_ocupado ? MF_GRAYED : MF_ENABLED));
		EnableMenuItem(m, CMD_ABRE_PASTA, MF_BYCOMMAND | (g_dat.empty() ? MF_GRAYED : MF_ENABLED));
		return 0;
	}
	case WM_KEYDOWN:
		if (wp == VK_F5)
		{
			Inicia(true);
			return 0;
		}
		if (wp == 'O' && (GetKeyState(VK_CONTROL) & 0x8000))
		{
			EscolheExe();
			return 0;
		}
		break;
	case WM_DROPFILES:
	{
		HDROP drop = reinterpret_cast<HDROP>(wp);
		wchar_t buf[MAX_PATH * 2];
		const UINT n = DragQueryFileW(drop, 0xFFFFFFFF, nullptr, 0);
		for (UINT i = 0; i < n; ++i)
		{
			if (!DragQueryFileW(drop, i, buf, ARRAYSIZE(buf)))
				continue;
			if (_wcsicmp(PathFindFileNameW(buf), L"CheckSum.dat") == 0)
				g_dat = buf;
			else
				g_exe = buf;
			Log(ZUI_LOG_NORMAL, std::wstring(_wcsicmp(PathFindFileNameW(buf), L"CheckSum.dat") == 0 ? L"CheckSum.dat: " : L"main.exe: ") + buf);
		}
		DragFinish(drop);
		Inicia(false);
		return 0;
	}
	case WM_ACTIVATEAPP:
		if (wp)
			ConfereSeMudou();
		break;
	case WM_APP_PROGRESSO:
		g_progresso = static_cast<int>(wp);
		AtualizaTela();
		return 0;
	case WM_APP_FIM:
		Termina(reinterpret_cast<Resultado*>(lp));
		return 0;
	case WM_DESTROY:
		PostQuitMessage(0);
		return 0;
	}
	return DefWindowProcW(h, msg, wp, lp);
}

int ModoLinhaDeComando(const wchar_t* exe, const wchar_t* dat)
{
	std::vector<uint8_t> dados;
	if (!LeArquivo(exe, dados))
		return 2;
	uint32_t r[kChaves];
	CalculaTabela(dados, r, [](int) {});
	return GravaTabela(dat, r) ? 0 : 3;
}

} // namespace

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, PWSTR, int mostrar)
{
	int argc = 0;
	wchar_t** argv = CommandLineToArgvW(GetCommandLineW(), &argc);
	if (argv && argc >= 3)
		return ModoLinhaDeComando(argv[1], argv[2]);
	g_inst = inst;
	g_exe = argv && argc >= 2 ? argv[1] : Procura({ L"Client\\main.exe", L"main.exe" });
	g_dat = LocalizaDat();
	if (argv)
		LocalFree(argv);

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
	wc.lpszClassName = L"ZoneEmu CheckSumGen";
	RegisterClassExW(&wc);

	g_janela = CreateWindowExW(WS_EX_ACCEPTFILES, wc.lpszClassName, L"CheckSumGen", WS_OVERLAPPEDWINDOW,
		CW_USEDEFAULT, CW_USEDEFAULT, 900, 600, nullptr, MontaMenu(), inst, nullptr);
	if (!g_janela)
		return 1;

	if (ZuiInit(inst))
	{
		RegistraTraducoes();
		ZuiConfig cfg;
		ZuiConfigDefaults(&cfg);
		cfg.initialWidth = 1180;
		cfg.initialHeight = 640;
		g_zui = ZuiAttach(g_janela, &cfg);
	}
	if (g_zui)
	{
		ZuiSetLanguageCallback(AoTrocarIdioma, nullptr);
		AtualizaBotoes();
		Log(ZUI_LOG_NORMAL, L"CheckSumGen 1.0");
		Log(ZUI_LOG_NORMAL, g_exe.empty() ? std::wstring(Tr(L"main.exe not found: choose it or drag it onto the window.",
			L"main.exe não achado: escolha ou arraste para a janela.", L"main.exe no encontrado: elígelo o arrástralo a la ventana.",
			L"Không thấy main.exe: hãy chọn hoặc kéo vào cửa sổ.")) : L"main.exe: " + g_exe);
		Log(ZUI_LOG_NORMAL, g_dat.empty() ? std::wstring(Tr(L"CheckSum.dat not found: choose where to save it.",
			L"CheckSum.dat não achado: escolha onde gravar.", L"CheckSum.dat no encontrado: elige dónde guardarlo.",
			L"Không thấy CheckSum.dat: hãy chọn nơi lưu.")) : L"CheckSum.dat: " + g_dat);
	}
	// Before ShowWindow: the first check records the file stamps, so the WM_ACTIVATEAPP
	// on opening does not check again.
	Inicia(false);
	ShowWindow(g_janela, mostrar);
	UpdateWindow(g_janela);

	MSG m;
	while (GetMessageW(&m, nullptr, 0, 0) > 0)
	{
		TranslateMessage(&m);
		DispatchMessageW(&m);
	}
	ZuiShutdown();
	return static_cast<int>(m.wParam);
}
