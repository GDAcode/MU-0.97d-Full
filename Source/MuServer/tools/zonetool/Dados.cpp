// Dados.cpp: reading and writing the data files (see Dados.h).
//
// Where each format comes from (client source: _publico_97d/Source/Client/Main/src; GS source:
// gameserver/GameServer in this repository). Everything was checked against the repack files.
//
//   Cipher of the .bmd files: BmdXorDecrypt3 (ZzzInfomation.cpp:195, 0x004776C0), XOR with {FC CF AB} at index
//     i % 3, restarting at each record (each record is encrypted on its own).
//   Checksum: GenerateCheckSum2 (ZzzInfomation.h:10), a dword right after the records, computed
//     over the bytes ALREADY encrypted, seed key << 9.
//   Item.bmd: LoadItemBmd (ZzzInfomation.cpp:1046, 0x004794D0) 512 x 0x40 + checksum (0xE2F1). The
//     original comparison is INVERTED (JNZ at 0x00479578): the client only loads the file if the stored
//     checksum is DIFFERENT from the computed one. Here: with no change, the dword stays as it came; with a change,
//     it stays as it came if it still differs from the new computation, otherwise it is the computation with bit 0 flipped. The
//     repack file has 2190 bytes after the checksum: they are left as they are.
//     Fields: the ones LoadItemScriptTxt (ZzzInfomation.cpp:795, 0x00478EE0) writes from
//     item(<language>).txt, which has the same columns as the GS item(Kor).txt: Name[30] +0x00,
//     TwoHand +0x1E, level +0x1F, W +0x20, H +0x21, min damage +0x22, max damage +0x23, block +0x24,
//     defense +0x25, magic defense +0x26, speed +0x27, walk +0x28, durability +0x29, magic durability
//     +0x2A, strength +0x2C (WORD), agility +0x2E (WORD), energy +0x30, req. level +0x31, value
//     +0x32, classes +0x38..+0x3B, resistances +0x3C..+0x3F. Groups 12 and 15 of the GS txt have the
//     price (BuyMoney) that the client txt does not have: the pair skips that column (checked in the repack).
//   Skill.bmd: OpenSkillScript (ZzzInfomation.cpp:698, 0x00478A00) 64 x 0x28 + checksum (0x5A18).
//     LoadSkillScriptTxt (:580): Name[32] +0x00, req. level +0x20, damage +0x21, mana +0x22 (WORD),
//     AG +0x24 (WORD), distance +0x26, energy +0x27; the 4 classes of the txt are discarded.
//   Gate.bmd: OpenGateScript (:542, 0x00478280) reads Data\Gate.bmd: 100 x 9, no checksum. The 9 bytes
//     are the gate.txt fields after the number (OpenGateTextFile :470).
//   Quest.bmd: CSQuest::OpenQuestScript (Quest/CSQuest.cpp:85, 0x00401040) 200 x 0x248, no
//     checksum. structs.h: shQuestConditionNum +0x00, shQuestRequestNum +0x02, byNpcType +0x04,
//     strQuestName[32] +0x05, QuestAct[16] (0x12) +0x26, QuestRequest[16] (0x10) +0x148.
//   Dialog.bmd: OpenDialogFile (:747, 0x00478DD0) 200 x 0x400, no checksum. structs.h DIALOG_SCRIPT:
//     text[300] +0x000, m_iNumAnswer +0x12C, m_iLinkForAnswer[10] +0x130, m_iReturnForAnswer[10]
//     +0x158, m_lpszAnswer[10][64] +0x180.
//   Text.bmd: LoadGlobalText (:162, 0x004775E0) 1000 x 300, the whole file goes through the XOR (300 is a multiple
//     of 3: it is the same as record by record). The repack one has 299925 bytes: it keeps that size
//     until text 999 is edited.
//   Filter.bmd / FilterName.bmd: OpenFilterFile (:298) / OpenNameFilterFile (:419) 1000 x 20 +
//     checksum (0x3E7D / 0x2BC1); the client stops at the first empty record.
//   Npcname(<language>).txt: LoadNpcNameTable (:2125, 0x0047AED0), read by ZzzOpenData.cpp:3693;
//     lines <number> <anything> "<name>"; Type is BYTE and Name[32] (structs.h MONSTER_SCRIPT); 256 at
//     most (MAX_MONSTER). It is the monster name on screen (ZzzCharacter.cpp:7854).
//   GetToken of the txt files: Include/ReadScript.h (the GS and the client use the same routine).
//   item(Kor).txt: OpenItemScript (common/zzzitem.cpp:1647, 0x004830E0). Name char[32] (ItemDef.h:96).
//   skill(Kor).txt: CMagicDamage::LogSkillList (Source/MagicDamage.cpp:51, 0x0043A4A0): number name
//     level damage mana AG distance energy + 4 classes; name char[50] (MagicDamage.h:22).
//   gate.txt: CGate::Load (Source/Gate.cpp): number flag map x y x2 y2 target direction level.
//   Quest(Kor).txt: CQuestInfo::LoadQuestInfo (Source/QuestInfo.cpp:84): "0 idx type npc "name"" and the
//     conditions up to end; "1 idx" and the requirements up to end. ZoneTool edits the header.
//   Monster.txt: CMonsterAttr::LoadAttr (Source/MonsterAttr.cpp:38): 28 columns, name char[20].
//   shopN.txt: CShop::LoadShopItem (Source/Shop.cpp:147): type index level durability skill luck option,
//     up to the end of the file (the "end" is skipped); ShopDataLoad (:186) reads shop0..shop10, 120 slots
//     (MAX_SHOPITEM 8x15). CShop::InsertItem (:41) puts each item, in file order, at the first free
//     corner (y 0..14, x 0..7) where it fits; what does not fit gives a warning and is left out.
//     Each NPC's shop: gObjSetMonster (user.cpp:1586); CGTalkRequestRecv only opens shops < 11.
//   eventitembag*.txt: CItemBag::LoadItem (Source/ItemBag.cpp:38): type index level skill luck
//     option, no header; stops at 100 (MAX_ITEMBAG). Which bag each file feeds: ReadEventItemBags
//     (Gamemain.cpp:1094); who opens it: CGItemDropRequest (ProtocolItem.cpp), Event.cpp, gObjMonster.cpp.
//   message_kor.wtf: Msg.dll has no source here; Msg.h (common/Msg.h) gives the TCHeader header
//     (headcode 0xCC, version, caption[21], int count: 28 bytes) and XORCODE 0xCA. The rest was checked
//     on the file: count x { WORD number, WORD size, size bytes XOR 0xCA }, no NUL; the repack one
//     has 12 bytes after the last message, which are left as they are.
//   commonloc.cfg: Gamemain.cpp:1264-1278 (ClientExeVersion in a buffer of 8, ClientExeSerial in one of
//     20), :1353 (LootingTime) and :1449-1450 ([ConnectServerInfo] IP and PORT).

#include "Dados.h"

#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <set>

#include "zoneui.h"

namespace dados {

// ---------------------------------------------------------------------------------------------
// Encoding

std::wstring DeCp(const std::string& s, UINT cp)
{
	if (s.empty())
		return L"";
	const int n = MultiByteToWideChar(cp, 0, s.data(), (int)s.size(), nullptr, 0);
	std::wstring r(n, L'\0');
	MultiByteToWideChar(cp, 0, s.data(), (int)s.size(), &r[0], n);
	return r;
}

bool ParaCp(const std::wstring& w, UINT cp, std::string& saida)
{
	saida.clear();
	if (w.empty())
		return true;
	BOOL trocou = FALSE;
	const DWORD fl = (cp == CP_UTF8) ? 0 : WC_NO_BEST_FIT_CHARS;
	const int n = WideCharToMultiByte(cp, fl, w.data(), (int)w.size(), nullptr, 0, nullptr, cp == CP_UTF8 ? nullptr : &trocou);
	if (n <= 0 || trocou)
		return false;
	saida.resize(n);
	WideCharToMultiByte(cp, fl, w.data(), (int)w.size(), &saida[0], n, nullptr, nullptr);
	// Checks the round trip (WC_NO_BEST_FIT_CHARS does not catch everything).
	return DeCp(saida, cp) == w;
}

namespace {

bool LeArquivo(const std::wstring& caminho, std::string& d)
{
	FILE* f = nullptr;
	if (_wfopen_s(&f, caminho.c_str(), L"rb") || !f)
		return false;
	fseek(f, 0, SEEK_END);
	const long n = ftell(f);
	fseek(f, 0, SEEK_SET);
	d.resize(n > 0 ? (size_t)n : 0);
	const size_t lidos = d.empty() ? 0 : fread(&d[0], 1, d.size(), f);
	fclose(f);
	return lidos == d.size();
}

bool EscreveArquivo(const std::wstring& caminhoPedido, const std::string& d)
{
	// The name with the capitalization as it is on disk (MoveFileEx sets the requested name).
	std::wstring caminho = caminhoPedido;
	WIN32_FIND_DATAW fd;
	HANDLE h = FindFirstFileW(caminhoPedido.c_str(), &fd);
	if (h != INVALID_HANDLE_VALUE)
	{
		FindClose(h);
		const size_t p = caminho.find_last_of(L"\\/");
		caminho = (p == std::wstring::npos ? L"" : caminho.substr(0, p + 1)) + fd.cFileName;
	}
	const std::wstring tmp = caminho + L".zonetool.tmp";
	FILE* f = nullptr;
	if (_wfopen_s(&f, tmp.c_str(), L"wb") || !f)
		return false;
	const size_t n = d.empty() ? 0 : fwrite(d.data(), 1, d.size(), f);
	const bool ok = (n == d.size()) && fflush(f) == 0;
	fclose(f);
	if (!ok)
	{
		DeleteFileW(tmp.c_str());
		return false;
	}
	if (!MoveFileExW(tmp.c_str(), caminho.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
	{
		DeleteFileW(tmp.c_str());		// destination locked: the temporary does not stay in the folder
		return false;
	}
	return true;
}

std::wstring NomeArquivo(const std::wstring& caminho)
{
	const size_t p = caminho.find_last_of(L"\\/");
	return p == std::wstring::npos ? caminho : caminho.substr(p + 1);
}

std::wstring Num(long long v)
{
	return std::to_wstring(v);
}

// Messages in the language of the screen (ZuiTr, like ZoneTool.cpp): en, pt, es, vi. Tf: the same with
// printf arguments (%s: const wchar_t*, %lld: long long).
std::wstring Tr(const wchar_t* en, const wchar_t* pt, const wchar_t* es, const wchar_t* vi)
{
	return ZuiTr(en, pt, es, vi);
}
std::wstring Tf(const wchar_t* en, const wchar_t* pt, const wchar_t* es, const wchar_t* vi, ...)
{
	wchar_t buf[2048];
	va_list ap;
	va_start(ap, vi);
	_vsnwprintf_s(buf, _TRUNCATE, ZuiTr(en, pt, es, vi), ap);
	va_end(ap);
	return buf;
}
std::wstring NaoAchado()
{
	return Tr(L"not found", L"não achado", L"no encontrado", L"không tìm thấy");
}

// Integer from the txt the way GetToken + (int)TokenNumber reads it.
long long Inteiro(const std::string& s)
{
	return (long long)(int)(float)atof(s.c_str());
}

// Typed number: only [-]digits.
bool LeNumero(const std::wstring& v, long long& n)
{
	std::wstring t = v;
	while (!t.empty() && iswspace(t.back()))
		t.pop_back();
	size_t i = 0;
	while (i < t.size() && iswspace(t[i]))
		++i;
	t = t.substr(i);
	if (t.empty() || t.size() > 12)
		return false;
	for (size_t k = 0; k < t.size(); ++k)
		if (!(iswdigit(t[k]) || (k == 0 && t[k] == L'-' && t.size() > 1)))
			return false;
	n = _wtoi64(t.c_str());
	return true;
}

// ---------------------------------------------------------------------------------------------
// Client cipher and checksum

const uint8_t kBux[3] = { 0xFC, 0xCF, 0xAB };

void Bux(uint8_t* b, size_t n)
{
	for (size_t i = 0; i < n; ++i)
		b[i] ^= kBux[i % 3];
}

uint32_t CheckSum2(const uint8_t* buf, uint32_t tam, uint16_t chave)
{
	const uint32_t k = chave;
	uint32_t r = k << 9;
	for (uint32_t i = 0; i + 4 <= tam; i += 4)
	{
		uint32_t w;
		memcpy(&w, buf + i, 4);
		if (((i / 4 + chave) % 2) == 0)
			r ^= w;
		else
			r += w;
		if (i % 16 == 0)
			r ^= (k + r) >> ((i / 4) % 8 + 1);
	}
	return r;
}

// ---------------------------------------------------------------------------------------------
// GetToken (Include/ReadScript.h), with the position of each token

struct Tok
{
	char t;				// 'N' number, 'S' text (with or without quotes), 'P' punctuation, 'E' error
	size_t ini, fim;	// bytes of the token in the file
	std::string v;		// number: the text; text: without the quotes
	bool aspas;
};

bool Espaco(unsigned char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '\v' || c == '\f'; }
bool Alfa(unsigned char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); }
bool Digito(unsigned char c) { return c >= '0' && c <= '9'; }

std::vector<Tok> Tokens(const std::string& d)
{
	std::vector<Tok> out;
	const size_t n = d.size();
	size_t i = 0;
	// fgetc with (char) == EOF: the byte 0xFF also ends the file.
	auto fim = [&](size_t p) { return p >= n || (unsigned char)d[p] == 0xFF; };
	for (;;)
	{
		unsigned char ch;
		for (;;)
		{
			if (fim(i))
				return out;
			ch = (unsigned char)d[i++];
			if (ch == '/')
			{
				if (fim(i))
					return out;
				ch = (unsigned char)d[i++];
				if (ch == '/')
				{
					while (!fim(i) && d[i] != '\n')
						++i;
					if (fim(i))
						return out;
					ch = (unsigned char)d[i++];
				}
			}
			if (!Espaco(ch))
				break;
		}
		const size_t s = i - 1;
		Tok t{};
		t.ini = s;
		if (ch == '#' || ch == ';' || ch == ',' || ch == '{' || ch == '}')
		{
			t.t = 'P';
			t.fim = i;
			out.push_back(t);
			continue;
		}
		if (Digito(ch) || ch == '.' || ch == '-')
		{
			size_t j = s;
			while (!fim(j) && (d[j] == '.' || Digito((unsigned char)d[j]) || d[j] == '-'))
				++j;
			t.t = 'N';
			t.fim = j;
			t.v = d.substr(s, j - s);
			out.push_back(t);
			i = fim(j) ? j : j + 1;		// GetToken does not return the character that ended the number
			continue;
		}
		if (ch == '"')
		{
			size_t j = i;
			while (!fim(j) && d[j] != '"')
				++j;
			t.t = 'S';
			t.aspas = true;
			t.v = d.substr(i, j - i);
			t.fim = (!fim(j) && d[j] == '"') ? j + 1 : j;
			out.push_back(t);
			i = t.fim;
			continue;
		}
		if (Alfa(ch))
		{
			size_t j = i;
			while (!fim(j) && (d[j] == '.' || d[j] == '_' || Alfa((unsigned char)d[j]) || Digito((unsigned char)d[j])))
				++j;
			t.t = 'S';
			t.fim = j;
			t.v = d.substr(s, j - s);
			out.push_back(t);
			i = j;
			continue;
		}
		t.t = 'E';
		t.fim = i;
		out.push_back(t);
	}
}

bool EhEnd(const Tok& t) { return t.t == 'S' && !t.aspas && t.v == "end"; }

// ---------------------------------------------------------------------------------------------
// txt source (GS, and the client Npcname)

struct EntTxt
{
	int arq = 0;
	int chave = 0;
	std::vector<std::string> val, orig;
	std::vector<char> aspas;
	bool nova = false, apagada = false;
	size_t linIni = 0, linFim = 0;		// the whole line (with the line break) of the original entry
	std::vector<size_t> tIni, tFim;		// position of each token in the file (original)
	// New: inserted at 'ancora' (bytes of the original file), in seq order.
	size_t ancora = 0;
	int seq = 0;
	std::string linha;					// the template line (no line break) and the position of the tokens in it
	std::vector<size_t> lIni, lFim;
	// The comment at the end of the line (only when the line belongs to this entry alone): it moves with the entry when
	// two lines swap places (shops).
	bool temCauda = false;
	std::string cauda, caudaOrig;
	size_t caudaFim = 0;
};

using Parser = std::function<void(const std::vector<Tok>&, int arq, std::vector<std::pair<int, std::vector<int>>>&)>;

class FonteTxt : public Fonte
{
public:
	Parser parser;
	std::function<Loc(int chave, int campo)> layout;
	std::function<void(int chave, std::vector<std::string>& val)> poeChave;	// writes the key into the tokens
	std::function<int(int chave)> modeloPara;		// entry to serve as the template line (-1: none)
	std::function<bool(int chave, int campo, const std::string& v, std::wstring& erro)> confere;
	int maxPorArquivo = 0;							// 0: no limit
	std::vector<std::string> bytes, bytesOrig;
	std::vector<EntTxt> ents;
	std::map<int, int> idx;
	int seqNova = 0;

	bool Carrega() override
	{
		bytes.assign(caminhos.size(), std::string());
		carregado = false;
		bool algum = false;
		for (size_t a = 0; a < caminhos.size(); ++a)
			if (LeArquivo(caminhos[a], bytes[a]))
				algum = true;
			else
				bytes[a].clear();
		if (!algum)
		{
			erro = NaoAchado();
			return false;
		}
		existeArq.assign(caminhos.size(), false);
		for (size_t a = 0; a < caminhos.size(); ++a)
			existeArq[a] = GetFileAttributesW(caminhos[a].c_str()) != INVALID_FILE_ATTRIBUTES;
		bytesOrig = bytes;
		Analisa();
		if (ents.empty() && !aceitaVazio)
		{
			// File of another format (or empty): there is no entry that the GS reader recognizes.
			erro = Tf(L"no entry in the format of %s", L"nenhuma entrada no formato de %s", L"ninguna entrada en el formato de %s", L"không có mục nào theo định dạng của %s", nome.c_str());
			return false;
		}
		carregado = true;
		return true;
	}
	bool aceitaVazio = false;				// shops and bags: a file with no items is valid
	std::string linhaVazia;					// line of the new entry in a file with none ("0 0 0 ...")

	std::vector<int> ChavesEmOrdem() const override
	{
		// Original: by the position of the first token; new: at the anchor, before the original that starts there,
		// in the order in which it was created (the way Monta writes it).
		struct O { int arq; size_t pos; int nova; int seq; int chave; };
		std::vector<O> o;
		for (const auto& p : idx)
		{
			const EntTxt& e = ents[(size_t)p.second];
			if (e.nova)
				o.push_back({ e.arq, e.ancora, 0, e.seq, p.first });
			else
				o.push_back({ e.arq, e.tIni.front(), 1, 0, p.first });
		}
		std::sort(o.begin(), o.end(), [](const O& a, const O& b) {
			if (a.arq != b.arq) return a.arq < b.arq;
			if (a.pos != b.pos) return a.pos < b.pos;
			if (a.nova != b.nova) return a.nova < b.nova;
			return a.seq < b.seq;
		});
		std::vector<int> r;
		for (auto& x : o)
			r.push_back(x.chave);
		return r;
	}

	std::vector<bool> existeArq;

	void Analisa()
	{
		ents.clear();
		idx.clear();
		duplicadas = 0;
		for (size_t a = 0; a < bytes.size(); ++a)
		{
			if (!existeArq[a])
				continue;
			const std::string& d = bytes[a];
			const std::vector<Tok> toks = Tokens(d);
			std::vector<std::pair<int, std::vector<int>>> lista;
			parser(toks, (int)a, lista);
			for (auto& par : lista)
			{
				EntTxt e;
				e.arq = (int)a;
				e.chave = par.first;
				for (int ti : par.second)
				{
					const Tok& t = toks[(size_t)ti];
					e.val.push_back(t.v);
					e.aspas.push_back(t.aspas ? 1 : 0);
					e.tIni.push_back(t.ini);
					e.tFim.push_back(t.fim);
				}
				e.orig = e.val;
				if (e.tIni.empty())
					continue;
				size_t li = e.tIni.front();
				while (li > 0 && d[li - 1] != '\n')
					--li;
				size_t lf = e.tFim.back();
				while (lf < d.size() && d[lf] != '\n')
					++lf;
				if (lf < d.size())
					++lf;
				e.linIni = li;
				e.linFim = lf;
				// The rest of the line after the last token (the comment), if there is no other entry on it.
				{
					size_t fim = e.tFim.back();
					while (fim < d.size() && d[fim] != '\n')
						++fim;
					if (fim > e.tFim.back() && d[fim - 1] == '\r')
						--fim;
					const std::string c = d.substr(e.tFim.back(), fim - e.tFim.back());
					const size_t pc = c.find_first_not_of(" \t");
					e.temCauda = pc == std::string::npos || c.compare(pc, 2, "//") == 0;
					e.caudaFim = fim;
					if (e.temCauda)
						e.cauda = e.caudaOrig = c;
				}
				if (idx.count(e.chave))
					++duplicadas;
				idx[e.chave] = (int)ents.size();
				ents.push_back(std::move(e));
			}
		}
	}
	int duplicadas = 0;

	const EntTxt* E(int chave) const
	{
		auto it = idx.find(chave);
		return it == idx.end() ? nullptr : &ents[(size_t)it->second];
	}
	EntTxt* E(int chave)
	{
		auto it = idx.find(chave);
		return it == idx.end() ? nullptr : &ents[(size_t)it->second];
	}

	std::vector<int> Chaves() const override
	{
		std::vector<int> r;
		for (auto& p : idx)
			r.push_back(p.first);
		return r;
	}
	bool Tem(int chave) const override { return E(chave) != nullptr; }
	Loc Local(int chave, int campo) const override
	{
		Loc l = layout(chave, campo);
		const EntTxt* e = E(chave);
		if (e && l.pos >= (int)e->val.size())
			l.pos = -1;
		return l;
	}
	std::string Le(int chave, int campo) const override
	{
		const EntTxt* e = E(chave);
		const Loc l = Local(chave, campo);
		if (!e || !l.existe())
			return "";
		if (l.tipo == 'n')
			return std::to_string(Inteiro(e->val[(size_t)l.pos]));
		return e->val[(size_t)l.pos];
	}
	bool MudouCampo(int chave, int campo) const override
	{
		const EntTxt* e = E(chave);
		const Loc l = Local(chave, campo);
		if (!e || !l.existe())
			return false;
		return e->nova || e->val[(size_t)l.pos] != e->orig[(size_t)l.pos];
	}
	void Poe(int chave, int campo, const std::string& v) override
	{
		EntTxt* e = E(chave);
		const Loc l = Local(chave, campo);
		if (!e || !l.existe())
			return;
		// Number equal to the one in the file (e.g. "05" and "5"): the original text stays.
		if (l.tipo == 'n' && Inteiro(e->val[(size_t)l.pos]) == Inteiro(v))
			return;
		e->val[(size_t)l.pos] = v;
	}
	bool Cria(int chave, int modelo, std::wstring& err) override
	{
		if (E(chave))
		{
			err = Tr(L"the entry already exists", L"a entrada já existe", L"la entrada ya existe", L"mục đã tồn tại");
			return false;
		}
		int m = modelo;
		if (m < 0 || !E(m))
			m = modeloPara ? modeloPara(chave) : -1;
		const EntTxt* me = (m >= 0) ? E(m) : nullptr;
		if (!me && !linhaVazia.empty() && !bytesOrig.empty())
		{
			// File with no entries (shops and bags): the new line goes before the "end" (or at the end).
			const std::string& d = bytesOrig[0];
			EntTxt e;
			e.arq = 0;
			e.chave = chave;
			e.nova = true;
			e.seq = ++seqNova;
			e.ancora = d.size();
			for (const Tok& t : Tokens(d))
				if (EhEnd(t))
				{
					size_t li = t.ini;
					while (li > 0 && d[li - 1] != '\n')
						--li;
					e.ancora = li;
					break;
				}
			e.linha = linhaVazia;
			for (size_t p = 0; p < linhaVazia.size();)
			{
				while (p < linhaVazia.size() && (linhaVazia[p] == ' ' || linhaVazia[p] == '\t'))
					++p;
				if (p >= linhaVazia.size())
					break;
				const size_t q = linhaVazia.find_first_of(" \t", p);
				const size_t f = q == std::string::npos ? linhaVazia.size() : q;
				e.lIni.push_back(p);
				e.lFim.push_back(f);
				e.val.push_back(linhaVazia.substr(p, f - p));
				e.aspas.push_back(0);
				p = f;
			}
			e.orig.assign(e.val.size(), std::string());
			if (poeChave)
				poeChave(chave, e.val);
			idx[chave] = (int)ents.size();
			ents.push_back(std::move(e));
			return true;
		}
		if (!me)
		{
			err = Tf(L"%s: there is no template line for the new entry (section missing from the file)", L"%s: não há linha modelo para a nova entrada (seção ausente no arquivo)",
				L"%s: no hay línea modelo para la nueva entrada (sección ausente en el archivo)", L"%s: không có dòng mẫu cho mục mới (thiếu phần trong tệp)", nome.c_str());
			return false;
		}
		EntTxt e;
		e.arq = me->arq;
		e.chave = chave;
		e.val = me->val;
		e.aspas = me->aspas;
		e.nova = true;
		e.seq = ++seqNova;
		if (me->nova)
		{
			e.ancora = me->ancora;
			e.linha = me->linha;
			e.lIni = me->lIni;
			e.lFim = me->lFim;
		}
		else
		{
			const std::string& d = bytesOrig[(size_t)me->arq];
			e.ancora = me->linFim;
			// The template line goes up to the end of the last token (without the end-of-line comment).
			e.linha = d.substr(me->linIni, me->tFim.back() - me->linIni);
			for (size_t k = 0; k < me->tIni.size(); ++k)
			{
				e.lIni.push_back(me->tIni[k] - me->linIni);
				e.lFim.push_back(me->tFim[k] - me->linIni);
			}
		}
		e.orig.assign(e.val.size(), std::string());
		if (poeChave)
			poeChave(chave, e.val);
		idx[chave] = (int)ents.size();
		ents.push_back(std::move(e));
		return true;
	}
	void Apaga(int chave) override
	{
		auto it = idx.find(chave);
		if (it == idx.end())
			return;
		ents[(size_t)it->second].apagada = true;
		idx.erase(it);
	}
	void TrocaCauda(int a, int b) override
	{
		EntTxt* x = E(a);
		EntTxt* y = E(b);
		if (x && y && (x->nova || x->temCauda) && (y->nova || y->temCauda))
			std::swap(x->cauda, y->cauda);
	}
	std::string Foto(int chave) const override
	{
		auto it = idx.find(chave);
		if (it == idx.end())
			return "";
		std::string f = std::to_string(it->second);
		for (const auto& v : ents[(size_t)it->second].val)
			f += '\x01' + v;
		return f + '\x02' + ents[(size_t)it->second].cauda;
	}
	void Volta(int chave, const std::string& fotoInteira) override
	{
		if (fotoInteira.empty())
		{
			Apaga(chave);
			return;
		}
		const size_t pc = fotoInteira.find('\x02');
		const std::string foto = fotoInteira.substr(0, pc);
		size_t p = foto.find('\x01');
		const int ei = atoi(foto.substr(0, p).c_str());
		if (ei < 0 || ei >= (int)ents.size())
			return;
		EntTxt& e = ents[(size_t)ei];
		e.apagada = false;
		idx[chave] = ei;
		if (pc != std::string::npos)
			e.cauda = fotoInteira.substr(pc + 1);
		for (size_t k = 0; k < e.val.size() && p != std::string::npos; ++k)
		{
			const size_t q = foto.find('\x01', p + 1);
			e.val[k] = foto.substr(p + 1, q == std::string::npos ? std::string::npos : q - p - 1);
			p = q;
		}
	}
	bool Mudou() const override
	{
		if (forcar)
			return true;
		const auto m = Monta();
		for (size_t a = 0; a < m.size(); ++a)
			if (existeArq[a] && m[a] != bytesOrig[a])
				return true;
		return false;
	}
	std::string Serial(const EntTxt& e, size_t k) const
	{
		return e.aspas[k] ? ("\"" + e.val[k] + "\"") : e.val[k];
	}
	std::vector<std::string> Monta() const override
	{
		std::vector<std::string> r(bytesOrig.size());
		for (size_t a = 0; a < bytesOrig.size(); ++a)
		{
			const std::string& d = bytesOrig[a];
			const std::string eol = d.find("\r\n") != std::string::npos || d.find('\n') == std::string::npos ? "\r\n" : "\n";
			struct Rem { size_t ini, fim; int ordem; std::string txt; };
			std::vector<Rem> rem;
			for (const EntTxt& e : ents)
			{
				if (e.arq != (int)a)
					continue;
				if (e.nova)
				{
					if (e.apagada)
						continue;
					std::string l;
					size_t cur = 0;
					for (size_t k = 0; k < e.lIni.size(); ++k)
					{
						l += e.linha.substr(cur, e.lIni[k] - cur);
						l += Serial(e, k);
						cur = e.lFim[k];
					}
					l += e.linha.substr(cur);
					l += e.cauda;
					std::string pre;
					if (e.ancora == d.size() && !d.empty() && d.back() != '\n')
						pre = eol;
					// Before any token swap that starts at the anchor (the 1st token of the next line,
					// when it has no indentation), in the order in which the new ones were created.
					rem.push_back({ e.ancora, e.ancora, -1000000 + e.seq, pre + l + (pre.empty() ? eol : "") });
					continue;
				}
				if (e.apagada)
				{
					// Deleted for good only if no other (duplicate) entry uses the line.
					rem.push_back({ e.linIni, e.linFim, 0, "" });
					continue;
				}
				for (size_t k = 0; k < e.val.size(); ++k)
					if (e.val[k] != e.orig[k])
						rem.push_back({ e.tIni[k], e.tFim[k], 1, Serial(e, k) });
				if (e.temCauda && e.cauda != e.caudaOrig)
					rem.push_back({ e.tFim.back(), e.caudaFim, 1, e.cauda });
			}
			std::stable_sort(rem.begin(), rem.end(), [](const Rem& x, const Rem& y) { return x.ini != y.ini ? x.ini < y.ini : x.ordem < y.ordem; });
			std::string o;
			size_t cur = 0;
			for (const Rem& x : rem)
			{
				if (x.ini > cur)
					o.append(d, cur, x.ini - cur);
				o += x.txt;
				cur = std::max(cur, x.fim);
			}
			if (cur < d.size())
				o.append(d, cur, std::string::npos);
			r[a] = o;
		}
		return r;
	}
	void Valida(std::vector<std::wstring>& erros) const override
	{
		if (maxPorArquivo <= 0)
			return;
		std::vector<int> n(caminhos.size(), 0);
		for (const auto& p : idx)
			++n[(size_t)ents[(size_t)p.second].arq];
		for (size_t a = 0; a < n.size(); ++a)
			if (n[a] > maxPorArquivo)
				erros.push_back(Tf(L"%s: %lld entries, the reader takes at most %lld", L"%s: %lld entradas, o leitor lê no máximo %lld",
					L"%s: %lld entradas, el lector lee como máximo %lld", L"%s: %lld mục, trình đọc chỉ đọc tối đa %lld",
					NomeArquivo(caminhos[a]).c_str(), (long long)n[a], (long long)maxPorArquivo));
	}
	bool Existia(size_t i) const override { return i < existeArq.size() && existeArq[i]; }
	void Gravado() override
	{
		bytes = Monta();
		for (size_t a = 0; a < bytes.size(); ++a)
			if (!existeArq[a])
				bytes[a].clear();
		bytesOrig = bytes;
		seqNova = 0;
		forcar = false;
		Analisa();
	}
};

// ---------------------------------------------------------------------------------------------
// Source of .bmd (encrypted records)

class FonteBmd : public Fonte
{
public:
	int tam = 0, n = 0;
	int chaveCs = -1;			// -1: no checksum
	bool invertido = false;		// Item.bmd: the checksum has to differ
	bool sempre = false;		// every key 0..n-1 exists (text tables)
	std::function<Loc(int chave, int campo)> layout;
	std::function<bool(int chave, int campo, const std::string& v, std::wstring& erro)> confere;
	// Fields the client derives from others when it builds the record (Item.bmd: TwoHand from the width...):
	// called with the record (decrypted) after a field is written, so it can recalculate them.
	std::function<void(int chave, int campo, std::string& reg)> deriva;
	// Filter.bmd / FilterName.bmd: the client stops at the first record whose 1st byte is NUL.
	bool paraNoVazio = false;
	std::string bruto, orig;
	size_t tamOrig = 0;

	bool Carrega() override
	{
		carregado = false;
		if (caminhos.empty() || !LeArquivo(caminhos[0], bruto))
		{
			erro = NaoAchado();
			return false;
		}
		// The format: table size (n records of tam bytes) and the checksum, as the client checks it.
		const size_t dados = (size_t)tam * (size_t)n;
		if (chaveCs >= 0)
		{
			if (bruto.size() < dados + 4)
			{
				erro = Tf(L"size %lld, expected %lld (%lld x %lld + checksum)", L"tamanho %lld, esperado %lld (%lld x %lld + checksum)",
					L"tamaño %lld, esperado %lld (%lld x %lld + checksum)", L"kích thước %lld, cần %lld (%lld x %lld + checksum)",
					(long long)bruto.size(), (long long)dados + 4, (long long)n, (long long)tam);
				return false;
			}
			uint32_t gravado;
			memcpy(&gravado, bruto.data() + dados, 4);
			const uint32_t cs = CheckSum2(reinterpret_cast<const uint8_t*>(bruto.data()), (uint32_t)dados, (uint16_t)chaveCs);
			if (invertido ? gravado == cs : gravado != cs)
			{
				erro = Tr(L"checksum does not match (file of another type or with another cipher)", L"checksum não confere (arquivo de outro tipo ou com outra cifra)",
					L"el checksum no coincide (archivo de otro tipo o con otro cifrado)", L"checksum không khớp (tệp loại khác hoặc mã hóa khác)");
				return false;
			}
		}
		else if (bruto.size() > dados || bruto.size() + (size_t)tam <= dados)
		{
			// No checksum: the table size (the repack Text.bmd is 75 bytes shorter: it stays).
			erro = Tf(L"size %lld, expected %lld (%lld x %lld)", L"tamanho %lld, esperado %lld (%lld x %lld)",
				L"tamaño %lld, esperado %lld (%lld x %lld)", L"kích thước %lld, cần %lld (%lld x %lld)",
				(long long)bruto.size(), (long long)dados, (long long)n, (long long)tam);
			return false;
		}
		orig = bruto;
		tamOrig = bruto.size();
		carregado = true;
		return true;
	}
	std::string Reg(int i) const { return RegDe(bruto, i); }
	std::string RegDe(const std::string& b, int i) const
	{
		std::string r((size_t)tam, '\0');
		const size_t ini = (size_t)i * (size_t)tam;
		for (int k = 0; k < tam; ++k)
			if (ini + (size_t)k < b.size())
				r[(size_t)k] = b[ini + (size_t)k];
			else
				r[(size_t)k] = (char)kBux[k % 3];	// what is missing there as zero
		Bux(reinterpret_cast<uint8_t*>(&r[0]), r.size());
		return r;
	}
	void PoeReg(int i, std::string r)
	{
		Bux(reinterpret_cast<uint8_t*>(&r[0]), r.size());
		const size_t ini = (size_t)i * (size_t)tam;
		if (bruto.size() < ini + (size_t)tam)
		{
			const size_t antes = bruto.size();
			bruto.resize(ini + (size_t)tam);
			for (size_t p = antes; p < bruto.size(); ++p)
				bruto[p] = (char)kBux[(p % (size_t)tam) % 3];
		}
		memcpy(&bruto[ini], r.data(), r.size());
	}
	bool Vazio(int i) const
	{
		const std::string r = Reg(i);
		for (char ch : r)
			if (ch)
				return false;
		return true;
	}
	std::vector<int> Chaves() const override
	{
		std::vector<int> r;
		for (int i = 0; i < n; ++i)
			if (sempre || !Vazio(i))
				r.push_back(i);
		return r;
	}
	bool Tem(int chave) const override { return chave >= 0 && chave < n && (sempre || !Vazio(chave)); }
	Loc Local(int chave, int campo) const override { return layout(chave, campo); }
	static std::string Campo(const std::string& r, const Loc& l)
	{
		const uint8_t* p = reinterpret_cast<const uint8_t*>(r.data()) + l.pos;
		switch (l.larg)
		{
		case 'b': return std::to_string(p[0]);
		case 'w': { uint16_t v; memcpy(&v, p, 2); return std::to_string(v); }
		case 'h': { int16_t v; memcpy(&v, p, 2); return std::to_string(v); }
		case 'i': { int32_t v; memcpy(&v, p, 4); return std::to_string(v); }
		default:
		{
			const size_t max = (size_t)l.bytes + 1;
			size_t k = 0;
			while (k < max && (size_t)l.pos + k < r.size() && p[k])
				++k;
			return std::string(reinterpret_cast<const char*>(p), k);
		}
		}
	}
	std::string Le(int chave, int campo) const override
	{
		const Loc l = Local(chave, campo);
		if (!l.existe() || chave < 0 || chave >= n)
			return "";
		return Campo(Reg(chave), l);
	}
	bool MudouCampo(int chave, int campo) const override
	{
		const Loc l = Local(chave, campo);
		if (!l.existe() || chave < 0 || chave >= n)
			return false;
		const size_t ini = (size_t)chave * (size_t)tam;
		const size_t larg = l.larg == 's' ? (size_t)l.bytes + 1 : (l.larg == 'b' ? 1 : (l.larg == 'i' ? 4 : 2));
		for (size_t k = 0; k < larg; ++k)
		{
			const size_t p = ini + (size_t)l.pos + k;
			const char a = p < bruto.size() ? bruto[p] : 0;
			const char b = p < orig.size() ? orig[p] : 0;
			if (a != b)
				return true;
		}
		return false;
	}
	void Poe(int chave, int campo, const std::string& v) override
	{
		const Loc l = Local(chave, campo);
		if (!l.existe() || chave < 0 || chave >= n)
			return;
		std::string r = Reg(chave);
		uint8_t* p = reinterpret_cast<uint8_t*>(&r[0]) + l.pos;
		const long long x = l.larg == 's' ? 0 : _atoi64(v.c_str());
		switch (l.larg)
		{
		case 'b': p[0] = (uint8_t)x; break;
		case 'w': { uint16_t w = (uint16_t)x; memcpy(p, &w, 2); break; }
		case 'h': { int16_t w = (int16_t)x; memcpy(p, &w, 2); break; }
		case 'i': { int32_t w = (int32_t)x; memcpy(p, &w, 4); break; }
		default:
		{
			if (Campo(r, l) == v)
				return;		// same text: the bytes after the NUL stay as they came
			const size_t max = (size_t)l.bytes + 1;
			memset(p, 0, max);
			memcpy(p, v.data(), std::min(v.size(), (size_t)l.bytes));
		}
		}
		if (deriva)
			deriva(chave, campo, r);
		if (Reg(chave) != r)
			PoeReg(chave, r);
	}
	void Valida(std::vector<std::wstring>& erros) const override
	{
		if (!paraNoVazio || !Mudou())
			return;
		// OpenFilterFile / OpenNameFilterFile: the count is the index of the first empty record; an empty one in
		// the middle hides all the words after it, and with no empty one the count is not written (no filter).
		// What was already after the first empty record of the file as it came (the repack FilterName.bmd has
		// leftovers after word 24) was already ignored by the client: it only counts if it was edited.
		auto primeiroVazio = [this](const std::string& b) {
			for (int i = 0; i < n; ++i)
				if (RegDe(b, i)[0] == 0)
					return i;
			return -1;
		};
		const int vazio = primeiroVazio(bruto), vazioOrig = primeiroVazio(orig);
		if (vazio < 0)
		{
			erros.push_back(Tf(L"%s: all %lld records are filled; the client only loads the list if at least the last one is empty",
				L"%s: os %lld registros estão preenchidos; o cliente só carrega a lista se pelo menos o último estiver vazio",
				L"%s: los %lld registros están llenos; el cliente solo carga la lista si al menos el último está vacío",
				L"%s: cả %lld bản ghi đều có dữ liệu; client chỉ nạp danh sách nếu ít nhất bản ghi cuối trống", nome.c_str(), (long long)n));
			return;
		}
		for (int i = vazio + 1; i < n; ++i)
			if (Reg(i)[0] != 0 && (vazioOrig < 0 || i < vazioOrig || Reg(i) != RegDe(orig, i)))
			{
				erros.push_back(Tf(L"%s: word %lld is empty and word %lld is not: the client stops at the first empty word and the ones after it are no longer filtered (fill it or move the words up)",
					L"%s: a palavra %lld está vazia e a %lld não: o cliente para na primeira palavra vazia e as seguintes deixam de ser filtradas (preencha ou suba as palavras)",
					L"%s: la palabra %lld está vacía y la %lld no: el cliente se detiene en la primera palabra vacía y las siguientes dejan de filtrarse (rellénela o suba las palabras)",
					L"%s: từ %lld trống còn từ %lld thì không: client dừng ở từ trống đầu tiên và các từ sau không còn được lọc (điền vào hoặc dồn các từ lên)",
					nome.c_str(), (long long)vazio, (long long)i));
				return;
			}
	}
	bool Cria(int chave, int modelo, std::wstring& err) override
	{
		if (chave < 0 || chave >= n)
		{
			err = Tf(L"%s: index outside the table (0..%lld)", L"%s: índice fora da tabela (0..%lld)", L"%s: índice fuera de la tabla (0..%lld)", L"%s: chỉ số ngoài bảng (0..%lld)",
				nome.c_str(), (long long)n - 1);
			return false;
		}
		PoeReg(chave, (modelo >= 0 && modelo < n) ? Reg(modelo) : std::string((size_t)tam, '\0'));
		return true;
	}
	void Apaga(int chave) override
	{
		if (chave >= 0 && chave < n && !Vazio(chave))
			PoeReg(chave, std::string((size_t)tam, '\0'));
	}
	std::string Foto(int chave) const override { return "1" + Reg(chave); }
	void Volta(int chave, const std::string& foto) override
	{
		if (foto.size() == (size_t)tam + 1 && Reg(chave) != foto.substr(1))
			PoeReg(chave, foto.substr(1));
	}
	bool Mudou() const override { return forcar || bruto != orig; }
	std::vector<std::string> Monta() const override
	{
		std::string r = bruto;
		if (chaveCs >= 0 && (bruto != orig || forcar))
		{
			const size_t dados = (size_t)tam * (size_t)n;
			if (r.size() < dados + 4)
				r.resize(dados + 4, '\0');
			uint32_t cs = CheckSum2(reinterpret_cast<const uint8_t*>(r.data()), (uint32_t)dados, (uint16_t)chaveCs);
			if (invertido)
			{
				uint32_t antes = 0;
				if (orig.size() >= dados + 4)
					memcpy(&antes, orig.data() + dados, 4);
				cs = (antes != cs) ? antes : (cs ^ 1u);
			}
			memcpy(&r[dados], &cs, 4);
		}
		return { r };
	}
	void Gravado() override
	{
		bruto = Monta()[0];
		orig = bruto;
		forcar = false;
	}
};

// ---------------------------------------------------------------------------------------------
// message_kor.wtf

class FonteWtf : public Fonte
{
public:
	struct Msg { int num; std::string txt, orig; bool nova = false; };
	std::string cab, cauda, bruto;
	std::vector<Msg> msgs;		// in file order
	std::map<int, int> idx;
	std::vector<bool> apagada;

	bool Carrega() override
	{
		carregado = false;
		if (caminhos.empty() || !LeArquivo(caminhos[0], bruto))
		{
			erro = NaoAchado();
			return false;
		}
		if (bruto.size() < 28 || (uint8_t)bruto[0] != 0xCC)
		{
			erro = Tr(L"unknown header", L"cabeçalho desconhecido", L"cabecera desconocida", L"phần đầu không rõ");
			return false;
		}
		int32_t cnt;
		memcpy(&cnt, bruto.data() + 24, 4);
		size_t p = 28;
		msgs.clear();
		idx.clear();
		for (int i = 0; i < cnt; ++i)
		{
			if (p + 4 > bruto.size())
			{
				erro = Tr(L"file too short", L"arquivo curto", L"archivo corto", L"tệp quá ngắn");
				return false;
			}
			uint16_t num, len;
			memcpy(&num, bruto.data() + p, 2);
			memcpy(&len, bruto.data() + p + 2, 2);
			p += 4;
			if (p + len > bruto.size())
			{
				erro = Tr(L"file too short", L"arquivo curto", L"archivo corto", L"tệp quá ngắn");
				return false;
			}
			Msg m;
			m.num = num;
			m.txt.assign(bruto, p, len);
			for (char& ch : m.txt)
				ch = (char)((uint8_t)ch ^ 0xCA);
			m.orig = m.txt;
			p += len;
			idx[m.num] = (int)msgs.size();
			msgs.push_back(m);
		}
		cab = bruto.substr(0, 28);
		cauda = bruto.substr(p);
		apagada.assign(msgs.size(), false);
		carregado = true;
		return true;
	}
	std::vector<int> Chaves() const override
	{
		std::vector<int> r;
		for (auto& p : idx)
			r.push_back(p.first);
		return r;
	}
	bool Tem(int chave) const override { return idx.count(chave) != 0; }
	Loc Local(int, int campo) const override
	{
		Loc l;
		if (campo == 0)
		{
			l.pos = 0;
			l.tipo = 's';
			l.larg = 's';
			l.bytes = 255;
		}
		return l;
	}
	std::string Le(int chave, int campo) const override
	{
		auto it = idx.find(chave);
		return (it == idx.end() || campo != 0) ? "" : msgs[(size_t)it->second].txt;
	}
	bool MudouCampo(int chave, int campo) const override
	{
		auto it = idx.find(chave);
		return it != idx.end() && campo == 0 && (msgs[(size_t)it->second].nova || msgs[(size_t)it->second].txt != msgs[(size_t)it->second].orig);
	}
	void Poe(int chave, int campo, const std::string& v) override
	{
		auto it = idx.find(chave);
		if (it != idx.end() && campo == 0)
			msgs[(size_t)it->second].txt = v;
	}
	bool Cria(int chave, int modelo, std::wstring& err) override
	{
		if (idx.count(chave) || chave < 0 || chave > 0xFFFF)
		{
			err = Tr(L"invalid or already used message number (0..65535)", L"número de mensagem inválido ou já usado (0..65535)", L"número de mensaje inválido o ya usado (0..65535)", L"số tin nhắn không hợp lệ hoặc đã dùng (0..65535)");
			return false;
		}
		Msg m;
		m.num = chave;
		m.nova = true;
		auto it = idx.find(modelo);
		if (it != idx.end())
			m.txt = msgs[(size_t)it->second].txt;
		idx[chave] = (int)msgs.size();
		msgs.push_back(m);
		apagada.push_back(false);
		return true;
	}
	void Apaga(int chave) override
	{
		auto it = idx.find(chave);
		if (it == idx.end())
			return;
		apagada[(size_t)it->second] = true;
		idx.erase(it);
	}
	std::string Foto(int chave) const override
	{
		auto it = idx.find(chave);
		return it == idx.end() ? "" : std::to_string(it->second) + '\x01' + msgs[(size_t)it->second].txt;
	}
	void Volta(int chave, const std::string& foto) override
	{
		if (foto.empty())
		{
			Apaga(chave);
			return;
		}
		const size_t p = foto.find('\x01');
		const int i = atoi(foto.substr(0, p).c_str());
		if (i < 0 || i >= (int)msgs.size())
			return;
		apagada[(size_t)i] = false;
		idx[chave] = i;
		msgs[(size_t)i].txt = foto.substr(p + 1);
	}
	bool Mudou() const override { return forcar || Monta()[0] != bruto; }
	std::vector<std::string> Monta() const override
	{
		std::string r = cab;
		int32_t cnt = 0;
		std::string corpo;
		for (size_t i = 0; i < msgs.size(); ++i)
		{
			if (apagada[i])
				continue;
			const Msg& m = msgs[i];
			const uint16_t num = (uint16_t)m.num, len = (uint16_t)m.txt.size();
			corpo.append(reinterpret_cast<const char*>(&num), 2);
			corpo.append(reinterpret_cast<const char*>(&len), 2);
			for (char ch : m.txt)
				corpo += (char)((uint8_t)ch ^ 0xCA);
			++cnt;
		}
		memcpy(&r[24], &cnt, 4);
		return { r + corpo + cauda };
	}
	void Gravado() override
	{
		const std::string novo = Monta()[0];
		forcar = false;
		LeDaMemoria(novo);
	}
	void LeDaMemoria(const std::string& d)
	{
		// Reloads from disk (it was just written).
		(void)d;
		Carrega();
	}
};

// ---------------------------------------------------------------------------------------------
// commonloc.cfg: only the keys the GS reads

struct ChaveIni { const char* secao; const char* chave; char tipo; int bytes; long long min, max; };

const ChaveIni kCommonloc[] = {
	{ "GameServerInfo", "ClientExeVersion", 's', 7, 0, 0 },		// Gamemain.cpp:1264, buffer of 8
	{ "GameServerInfo", "ClientExeSerial", 's', 19, 0, 0 },		// Gamemain.cpp:1278, buffer of 20
	{ "GameServerInfo", "LootingTime", 'n', 4, 0, 9999 },		// Gamemain.cpp:1353, buffer of 5
	{ "ConnectServerInfo", "IP", 's', 19, 0, 0 },				// Gamemain.cpp:1449, buffer of 20
	{ "ConnectServerInfo", "PORT", 'n', 9, 1, 65535 },			// Gamemain.cpp:1450, buffer of 10
};

class FonteIni : public Fonte
{
public:
	std::string bruto;
	struct Val { size_t ini = 0, fim = 0; bool tem = false; std::string v, orig; };
	std::vector<Val> vals;
	std::function<bool(int chave, int campo, const std::string& v, std::wstring& erro)> confere;

	bool Carrega() override
	{
		carregado = false;
		if (caminhos.empty() || !LeArquivo(caminhos[0], bruto))
		{
			erro = NaoAchado();
			return false;
		}
		vals.assign(ARRAYSIZE(kCommonloc), Val());
		std::string secao;
		size_t p = 0;
		while (p < bruto.size())
		{
			size_t f = bruto.find('\n', p);
			if (f == std::string::npos)
				f = bruto.size();
			size_t fl = f;
			if (fl > p && bruto[fl - 1] == '\r')
				--fl;
			std::string l = bruto.substr(p, fl - p);
			size_t a = l.find_first_not_of(" \t");
			if (a != std::string::npos && l[a] == '[')
			{
				const size_t b = l.find(']', a);
				secao = l.substr(a + 1, b == std::string::npos ? std::string::npos : b - a - 1);
			}
			else if (a != std::string::npos && l[a] != ';')
			{
				const size_t eq = l.find('=');
				if (eq != std::string::npos)
				{
					std::string k = l.substr(a, eq - a);
					while (!k.empty() && (k.back() == ' ' || k.back() == '\t'))
						k.pop_back();
					size_t vi = eq + 1;
					while (vi < l.size() && (l[vi] == ' ' || l[vi] == '\t'))
						++vi;
					size_t vf = l.size();
					while (vf > vi && (l[vf - 1] == ' ' || l[vf - 1] == '\t'))
						--vf;
					for (size_t i = 0; i < ARRAYSIZE(kCommonloc); ++i)
						if (!vals[i].tem && _stricmp(kCommonloc[i].secao, secao.c_str()) == 0 && _stricmp(kCommonloc[i].chave, k.c_str()) == 0)
						{
							vals[i].tem = true;
							vals[i].ini = p + vi;
							vals[i].fim = p + vf;
							vals[i].v = vals[i].orig = l.substr(vi, vf - vi);
						}
				}
			}
			p = f + 1;
		}
		carregado = true;
		return true;
	}
	std::vector<int> Chaves() const override
	{
		std::vector<int> r;
		for (size_t i = 0; i < vals.size(); ++i)
			if (vals[i].tem)
				r.push_back((int)i);
		return r;
	}
	bool Tem(int chave) const override { return chave >= 0 && chave < (int)vals.size() && vals[(size_t)chave].tem; }
	Loc Local(int chave, int campo) const override
	{
		Loc l;
		if (campo != 0 || chave < 0 || chave >= (int)ARRAYSIZE(kCommonloc))
			return l;
		const ChaveIni& c = kCommonloc[chave];
		l.pos = 0;
		l.tipo = c.tipo;
		l.bytes = c.bytes;
		l.min = c.min;
		l.max = c.max;
		return l;
	}
	std::string Le(int chave, int campo) const override { return Tem(chave) && campo == 0 ? vals[(size_t)chave].v : ""; }
	bool MudouCampo(int chave, int campo) const override { return Tem(chave) && campo == 0 && vals[(size_t)chave].v != vals[(size_t)chave].orig; }
	void Poe(int chave, int campo, const std::string& v) override
	{
		if (Tem(chave) && campo == 0)
			vals[(size_t)chave].v = v;
	}
	bool Cria(int, int, std::wstring& err) override
	{
		err = Tr(L"the key does not exist in the file: add it with Notepad", L"a chave não existe no arquivo: acrescente pelo bloco de notas", L"la clave no existe en el archivo: añádala con el Bloc de notas", L"khóa không có trong tệp: hãy thêm bằng Notepad");
		return false;
	}
	void Apaga(int) override {}
	std::string Foto(int chave) const override { return Tem(chave) ? "1" + vals[(size_t)chave].v : ""; }
	void Volta(int chave, const std::string& foto) override
	{
		if (Tem(chave) && !foto.empty())
			vals[(size_t)chave].v = foto.substr(1);
	}
	bool Mudou() const override { return forcar || Monta()[0] != bruto; }
	std::vector<std::string> Monta() const override
	{
		std::string r;
		size_t cur = 0;
		std::vector<const Val*> ord;
		for (const Val& v : vals)
			if (v.tem)
				ord.push_back(&v);
		std::sort(ord.begin(), ord.end(), [](const Val* a, const Val* b) { return a->ini < b->ini; });
		for (const Val* v : ord)
		{
			r.append(bruto, cur, v->ini - cur);
			r += (v->v == v->orig) ? bruto.substr(v->ini, v->fim - v->ini) : v->v;
			cur = v->fim;
		}
		r.append(bruto, cur, std::string::npos);
		return { r };
	}
	void Gravado() override
	{
		forcar = false;
		Carrega();
	}
};

// ---------------------------------------------------------------------------------------------
// txt parsers

// Entries of K tokens that start with a number; stops at "end" if paraNoEnd. Key = 1st number
// (or the sequence inside the file, with seq: file << 16 | order).
Parser Plano(int K, bool paraNoEnd, bool seq)
{
	return [K, paraNoEnd, seq](const std::vector<Tok>& t, int arq, std::vector<std::pair<int, std::vector<int>>>& out) {
		size_t i = 0;
		int ordem = 0;
		while (i < t.size())
		{
			if (EhEnd(t[i]))
			{
				if (paraNoEnd)
					break;
				++i;
				continue;
			}
			if (t[i].t != 'N')
			{
				++i;
				continue;
			}
			if (i + (size_t)K > t.size())
				break;
			std::vector<int> v;
			for (int k = 0; k < K; ++k)
				v.push_back((int)(i + (size_t)k));
			const int chave = seq ? ((arq << 16) | ordem) : (int)Inteiro(t[i].v);
			++ordem;
			out.push_back({ chave, v });
			i += (size_t)K;
		}
	};
}

// Columns after the name, per group, in the GS item(Kor).txt (OpenItemScript).
int ColunasGrupo(int g)
{
	static const int k[16] = { 8, 8, 8, 8, 8, 8, 5, 6, 6, 6, 6, 6, 8, 6, 2, 4 };
	const int n = (g >= 0 && g < 16) ? k[g] : 0;
	return 7 + n + ((g <= 13 || g == 15) ? 4 : 0);
}

void ParserItem(const std::vector<Tok>& t, int, std::vector<std::pair<int, std::vector<int>>>& out)
{
	size_t i = 0;
	while (i < t.size())
	{
		if (t[i].t != 'N')
		{
			++i;
			continue;
		}
		const int g = (int)Inteiro(t[i].v);
		++i;
		while (i < t.size())
		{
			if (EhEnd(t[i]))
			{
				++i;
				break;
			}
			const int ix = (int)Inteiro(t[i].v);
			const int K = ColunasGrupo(g);
			if (i + (size_t)K > t.size() || g < 0 || g > 15)
			{
				i = t.size();
				break;
			}
			std::vector<int> v;
			for (int k = 0; k < K; ++k)
				v.push_back((int)(i + (size_t)k));
			out.push_back({ g * 32 + ix, v });
			i += (size_t)K;
		}
	}
}

// Quest(Kor).txt: only the header "0 idx type npc "name"" of each quest.
void ParserQuest(const std::vector<Tok>& t, int, std::vector<std::pair<int, std::vector<int>>>& out)
{
	size_t i = 0;
	while (i < t.size())
	{
		if (t[i].t != 'N')
		{
			++i;
			continue;
		}
		const int tipo = (int)Inteiro(t[i].v);
		if (tipo == 0 && i + 5 <= t.size())
			out.push_back({ (int)Inteiro(t[i + 1].v), { (int)i, (int)i + 1, (int)i + 2, (int)i + 3, (int)i + 4 } });
		while (i < t.size() && !EhEnd(t[i]))
			++i;
		++i;
	}
}

Loc N(int pos, long long mn, long long mx)
{
	Loc l;
	l.pos = pos;
	l.tipo = 'n';
	l.min = mn;
	l.max = mx;
	return l;
}
Loc S(int pos, int bytes)
{
	Loc l;
	l.pos = pos;
	l.tipo = 's';
	l.larg = 's';
	l.bytes = bytes;
	return l;
}
Loc B(int off, char larg)
{
	Loc l;
	l.pos = off;
	l.tipo = 'n';
	l.larg = larg;
	switch (larg)
	{
	case 'b': l.min = 0; l.max = 255; break;
	case 'w': l.min = 0; l.max = 65535; break;
	case 'h': l.min = -32768; l.max = 32767; break;
	default: l.min = INT_MIN; l.max = INT_MAX; break;
	}
	return l;
}
Loc B(int off, char larg, long long mn, long long mx)
{
	Loc l = B(off, larg);
	l.min = mn;
	l.max = mx;
	return l;
}

std::function<std::wstring(int)> g_catalogo;

} // namespace

void DefineCatalogo(std::function<std::wstring(int)> nome) { g_catalogo = std::move(nome); }

// ---------------------------------------------------------------------------------------------
// Doc

void Doc::Monta()
{
	if (varios)
	{
		linhas = (s && s->carregado) ? s->ChavesEmOrdem() : std::vector<int>();
		return;
	}
	std::set<int> k;
	if (s && s->carregado)
		for (int x : s->Chaves())
			k.insert(x);
	if (c && c->carregado)
		for (int x : c->Chaves())
			k.insert(x);
	linhas.assign(k.begin(), k.end());
}

Loc Doc::LocS(int k, int col) const
{
	if (!s || !s->carregado || cols[(size_t)col].lado == 2)
		return Loc();
	return s->Local(k, cols[(size_t)col].campo);
}

Loc Doc::LocC(int k, int col) const
{
	if (!c || !c->carregado || cols[(size_t)col].lado == 1)
		return Loc();
	return c->Local(k, cols[(size_t)col].campo);
}

std::wstring Doc::ValorLado(int k, int col, bool cliente) const
{
	Fonte* f = cliente ? c.get() : s.get();
	if (!f || !f->carregado || !f->Tem(k))
		return L"";
	const Loc l = cliente ? LocC(k, col) : LocS(k, col);
	if (!l.existe())
		return L"";
	const std::string v = f->Le(k, cols[(size_t)col].campo);
	return l.tipo == 's' ? DeCp(v, f->cp) : DeCp(v, CP_ACP);
}

namespace {
bool IguaisNum(const std::wstring& a, const Loc& lc, const std::wstring& b)
{
	long long x = _wtoi64(a.c_str()), y = _wtoi64(b.c_str());
	switch (lc.larg)
	{
	case 'b': x &= 0xFF; break;
	case 'w': x &= 0xFFFF; break;
	case 'h': x = (int16_t)x; break;
	case 'i': x = (int32_t)x; break;
	}
	return x == y;
}
}

std::wstring Doc::Valor(int k, int col) const
{
	const bool ts = TemS(k) && LocS(k, col).existe();
	const bool tc = TemC(k) && LocC(k, col).existe();
	if (ts && tc)
	{
		const std::wstring a = ValorLado(k, col, false), b = ValorLado(k, col, true);
		const Loc lc = LocC(k, col);
		const bool igual = lc.tipo == 'n' ? IguaisNum(a, lc, b) : a == b;
		return igual ? a : a + L"  \x2260  " + b;
	}
	if (ts)
		return ValorLado(k, col, false);
	if (tc)
		return ValorLado(k, col, true);
	return L"";
}

EstadoCel Doc::Estado(int k, int col) const
{
	const bool ts = TemS(k) && LocS(k, col).existe();
	const bool tc = TemC(k) && LocC(k, col).existe();
	if (!ts && !tc)
		return E_NA;
	const int campo = cols[(size_t)col].campo;
	if ((ts && s->MudouCampo(k, campo)) || (tc && c->MudouCampo(k, campo)))
		return E_MUDOU;
	if (ts && tc)
	{
		const std::wstring a = ValorLado(k, col, false), b = ValorLado(k, col, true);
		const Loc lc = LocC(k, col);
		if (!(lc.tipo == 'n' ? IguaisNum(a, lc, b) : a == b))
			return E_DIF;
	}
	if (s && c && s->carregado && c->carregado)
	{
		if (!TemC(k))
			return E_SO_S;
		if (!TemS(k))
			return E_SO_C;
	}
	return E_NORMAL;
}

bool Doc::Editavel(int k, int col) const
{
	return (TemS(k) && LocS(k, col).existe()) || (TemC(k) && LocC(k, col).existe());
}

bool Doc::Diferente(int k) const
{
	if (!(s && c && s->carregado && c->carregado))
		return false;
	if (TemS(k) != TemC(k))
		return true;
	for (int col = 0; col < Colunas(); ++col)
		if (Estado(k, col) == E_DIF)
			return true;
	return false;
}

namespace {
std::wstring NomeColuna(const ColDef& c) { return Tr(c.en.c_str(), c.pt.c_str(), c.es.c_str(), c.vi.c_str()); }

// Converts the typed text to the bytes of the side and checks the limits.
bool Converte(const Fonte* f, const Loc& l, const std::wstring& v, std::string& out, std::wstring& erro)
{
	if (l.tipo == 's')
	{
		if (!ParaCp(v, f->cp, out))
		{
			erro = Tf(L"%s: the text has a character that does not exist in the encoding of the file (code page %lld)",
				L"%s: o texto tem caractere que não existe na codificação do arquivo (página %lld)",
				L"%s: el texto tiene un carácter que no existe en la codificación del archivo (página %lld)",
				L"%s: văn bản có ký tự không tồn tại trong bảng mã của tệp (trang mã %lld)", f->nome.c_str(), (long long)f->cp);
			return false;
		}
		if ((int)out.size() > l.bytes)
		{
			erro = Tf(L"%s: text with %lld bytes, the maximum is %lld", L"%s: texto com %lld bytes, o máximo é %lld",
				L"%s: texto con %lld bytes, el máximo es %lld", L"%s: văn bản %lld byte, tối đa là %lld", f->nome.c_str(), (long long)out.size(), (long long)l.bytes);
			return false;
		}
		// Every txt (the GS ones and the client Npcname) goes through GetToken: a quote inside the text closes the
		// "..." and breaks all the entries after it; a line break splits the entry; the byte 0xFF is the
		// EOF of fgetc (the rest of the file is not read). commonloc.cfg: one value per line.
		const bool txt = dynamic_cast<const FonteTxt*>(f) != nullptr, ini = dynamic_cast<const FonteIni*>(f) != nullptr;
		if (((txt || f->servidor) && out.find('"') != std::string::npos) || ((txt || ini) && out.find_first_of(std::string("\r\n\xFF", 3)) != std::string::npos))
		{
			erro = Tf(L"%s: this file does not accept quotes, line breaks or the character \x00FF inside the text",
				L"%s: este arquivo não aceita aspas, quebra de linha nem o caractere \x00FF dentro do texto",
				L"%s: este archivo no acepta comillas, saltos de línea ni el carácter \x00FF dentro del texto",
				L"%s: tệp này không chấp nhận dấu ngoặc kép, xuống dòng hay ký tự \x00FF trong văn bản", f->nome.c_str());
			return false;
		}
		return true;
	}
	long long n;
	if (!LeNumero(v, n))
	{
		erro = Tf(L"%s: \"%s\" is not an integer", L"%s: \"%s\" não é número inteiro", L"%s: \"%s\" no es un número entero", L"%s: \"%s\" không phải số nguyên",
			f->nome.c_str(), v.c_str());
		return false;
	}
	if (n < l.min || n > l.max)
	{
		erro = Tf(L"%s: %lld outside the limit (%lld..%lld)", L"%s: %lld fora do limite (%lld..%lld)", L"%s: %lld fuera del límite (%lld..%lld)",
			L"%s: %lld ngoài giới hạn (%lld..%lld)", f->nome.c_str(), n, l.min, l.max);
		return false;
	}
	out = std::to_string(n);
	return true;
}

bool ConfereFonte(const Fonte* f, int k, int campo, const std::string& v, std::wstring& erro)
{
	if (auto t = dynamic_cast<const FonteTxt*>(f))
		return !t->confere || t->confere(k, campo, v, erro);
	if (auto b = dynamic_cast<const FonteBmd*>(f))
		return !b->confere || b->confere(k, campo, v, erro);
	if (auto i = dynamic_cast<const FonteIni*>(f))
		return !i->confere || i->confere(k, campo, v, erro);
	return true;
}
}

bool Doc::Aplica(Fonte* f, int k, int campo, const Loc& l, const std::wstring& v, std::wstring& erro)
{
	std::string b;
	if (!Converte(f, l, v, b, erro) || !ConfereFonte(f, k, campo, b, erro))
		return false;
	f->Poe(k, campo, b);
	return true;
}

bool Doc::Define(int k, int col, const std::wstring& v, std::wstring& erro)
{
	const bool ts = TemS(k) && LocS(k, col).existe();
	const bool tc = TemC(k) && LocC(k, col).existe();
	if (!ts && !tc)
	{
		erro = Tr(L"field does not exist in this entry", L"campo inexistente nesta entrada", L"campo inexistente en esta entrada", L"trường không có trong mục này");
		return false;
	}
	std::string tmp;
	if (ts && (!Converte(s.get(), LocS(k, col), v, tmp, erro) || !ConfereFonte(s.get(), k, cols[(size_t)col].campo, tmp, erro)))
		return false;
	if (tc && (!Converte(c.get(), LocC(k, col), v, tmp, erro) || !ConfereFonte(c.get(), k, cols[(size_t)col].campo, tmp, erro)))
		return false;
	Guarda(k);
	if (ts)
		Aplica(s.get(), k, cols[(size_t)col].campo, LocS(k, col), v, erro);
	if (tc)
		Aplica(c.get(), k, cols[(size_t)col].campo, LocC(k, col), v, erro);
	return true;
}

bool Doc::DefineLado(int k, int col, bool cliente, const std::wstring& v, std::wstring& erro)
{
	Fonte* f = cliente ? c.get() : s.get();
	const Loc l = cliente ? LocC(k, col) : LocS(k, col);
	if (!f || !f->Tem(k) || !l.existe())
	{
		erro = Tr(L"field does not exist on this side", L"campo inexistente neste lado", L"campo inexistente en este lado", L"trường không có ở phía này");
		return false;
	}
	std::string tmp;
	if (!Converte(f, l, v, tmp, erro) || !ConfereFonte(f, k, cols[(size_t)col].campo, tmp, erro))
		return false;
	Guarda(k);
	return Aplica(f, k, cols[(size_t)col].campo, l, v, erro);
}

bool Doc::Copia(int k, bool paraCliente, bool nomes, std::wstring& erro)
{
	Fonte* de = paraCliente ? s.get() : c.get();
	Fonte* para = paraCliente ? c.get() : s.get();
	if (!de || !para || !de->carregado || !para->carregado)
	{
		erro = Tr(L"one of the sides is missing", L"falta um dos lados", L"falta uno de los lados", L"thiếu một trong hai phía");
		return false;
	}
	if (!de->Tem(k))
	{
		erro = Tr(L"the entry does not exist on the source side", L"a entrada não existe no lado de origem", L"la entrada no existe en el lado de origen", L"mục không có ở phía nguồn");
		return false;
	}
	Guarda(k);
	bool criou = false;
	if (!para->Tem(k))
	{
		if (!para->Cria(k, -1, erro))
			return false;
		criou = true;
	}
	std::wstring erros;
	int nomeS = -1, nomeC = -1;
	for (int col = 0; col < Colunas(); ++col)
	{
		const ColDef& cd = cols[(size_t)col];
		if (cd.nome)
		{
			(cd.lado == 1 ? nomeS : nomeC) = col;
			continue;
		}
		if (cd.lado != 0)
			continue;
		const Loc ld = paraCliente ? LocS(k, col) : LocC(k, col);
		const Loc lp = paraCliente ? LocC(k, col) : LocS(k, col);
		if (!ld.existe() || !lp.existe())
			continue;
		std::wstring e;
		if (!Aplica(para, k, cd.campo, lp, ValorLado(k, col, !paraCliente), e))
			erros += (erros.empty() ? L"" : L"; ") + NomeColuna(cd) + L": " + e;
	}
	if ((nomes || criou) && nomeS >= 0 && nomeC >= 0)
	{
		const int cDe = paraCliente ? nomeS : nomeC, cPara = paraCliente ? nomeC : nomeS;
		const Loc lp = paraCliente ? LocC(k, cPara) : LocS(k, cPara);
		std::wstring e;
		std::wstring v = ValorLado(k, cDe, !paraCliente);
		std::string b;
		ParaCp(v, para->cp, b);
		if (lp.existe() && (int)b.size() > lp.bytes)
		{
			// Name too long for the other side: cut at the byte limit.
			while (!v.empty() && (!ParaCp(v, para->cp, b) || (int)b.size() > lp.bytes))
				v.pop_back();
		}
		if (lp.existe() && !Aplica(para, k, cols[(size_t)cPara].campo, lp, v, e))
			erros += (erros.empty() ? L"" : L"; ") + NomeColuna(cols[(size_t)cPara]) + L": " + e;
	}
	if (!erros.empty())
	{
		erro = erros;
		return false;
	}
	return true;
}

bool Doc::Duplica(int modelo, int nova, std::wstring& erro)
{
	if (nova < chaveMin || nova > chaveMax)
	{
		erro = Tf(L"%lld is outside the range the GameServer accepts for this table (%lld..%lld)", L"%lld está fora do intervalo que o GameServer aceita nesta tabela (%lld..%lld)",
			L"%lld está fuera del intervalo que el GameServer acepta en esta tabla (%lld..%lld)", L"%lld nằm ngoài khoảng GameServer chấp nhận cho bảng này (%lld..%lld)",
			(long long)nova, chaveMin, chaveMax);
		return false;
	}
	if ((TemS(nova) || TemC(nova)) && !texto)
	{
		erro = Tr(L"the destination entry already exists", L"a entrada de destino já existe", L"la entrada de destino ya existe", L"mục đích đã tồn tại");
		return false;
	}
	Guarda(nova);
	bool ok = false;
	if (TemS(modelo))
	{
		if (!s->Cria(nova, modelo, erro))
		{
			Desfaz();
			return false;
		}
		ok = true;
	}
	if (TemC(modelo))
	{
		if (!c->Cria(nova, modelo, erro))
		{
			Desfaz();
			return false;
		}
		ok = true;
	}
	if (!ok)
		erro = Tr(L"template does not exist", L"modelo inexistente", L"modelo inexistente", L"mục mẫu không tồn tại");
	Monta();
	return ok;
}

void Doc::Apaga(int k)
{
	Guarda(k);
	if (TemS(k))
		s->Apaga(k);
	if (TemC(k))
		c->Apaga(k);
	Monta();
}

bool Doc::Mudou() const
{
	for (Fonte* f : Todas())
		if (f->Mudou())
			return true;
	return false;
}

std::vector<Fonte*> Doc::Todas() const
{
	std::vector<Fonte*> r;
	if (varios)
	{
		for (int i = 0; i < (int)lista.size(); ++i)
			if (Fonte* f = ArquivoFonte(i))
				if (f->carregado)
					r.push_back(f);
		return r;
	}
	if (s && s->carregado)
		r.push_back(s.get());
	if (c && c->carregado)
		r.push_back(c.get());
	return r;
}

Fonte* Doc::ArquivoFonte(int i) const
{
	if (i < 0 || i >= (int)lista.size())
		return nullptr;
	return i == atual ? s.get() : lista[(size_t)i].f.get();
}

void Doc::EscolheArquivo(int i)
{
	if (!varios || i < 0 || i >= (int)lista.size() || i == atual)
		return;
	if (atual >= 0)
	{
		lista[(size_t)atual].f = std::move(s);
		lista[(size_t)atual].pilha = std::move(pilha);
	}
	atual = i;
	s = std::move(lista[(size_t)i].f);
	pilha = std::move(lista[(size_t)i].pilha);
	grupoAtual = 0;
	Monta();
}

int Doc::PoeArquivo(std::unique_ptr<Fonte> f)
{
	for (int i = 0; i < (int)lista.size(); ++i)
	{
		Fonte* x = ArquivoFonte(i);
		if (x && !x->caminhos.empty() && !f->caminhos.empty() && _wcsicmp(x->caminhos[0].c_str(), f->caminhos[0].c_str()) == 0)
		{
			if (x->Mudou())
				return i;		// with an edit: the open one stays
			if (i == atual)
			{
				s = std::move(f);
				pilha.clear();
				Monta();
			}
			else
			{
				lista[(size_t)i].f = std::move(f);
				lista[(size_t)i].pilha.clear();
			}
			return i;
		}
	}
	Arquivo a;
	a.f = std::move(f);
	lista.push_back(std::move(a));
	return (int)lista.size() - 1;
}

void Doc::TiraArquivo(int i)
{
	if (i < 0 || i >= (int)lista.size())
		return;
	if (i == atual)
	{
		s.reset();
		pilha.clear();
		atual = -1;
	}
	lista.erase(lista.begin() + i);
	if (atual > i)
		--atual;
	if (atual < 0 && !lista.empty())
		EscolheArquivo(std::min(i, (int)lista.size() - 1));
	Monta();
}

bool Doc::Abre(bool cliente, const std::wstring& caminho, std::wstring& erro)
{
	auto& fab = cliente ? fabC : fabS;
	if (!fab)
	{
		erro = Tr(L"this screen does not have that side", L"esta tela não tem esse lado", L"esta pantalla no tiene ese lado", L"màn hình này không có phía đó");
		return false;
	}
	std::unique_ptr<Fonte> f = fab(caminho);
	if (!f || !f->carregado)
	{
		erro = f ? f->erro : Tr(L"did not open", L"não abriu", L"no se abrió", L"không mở được");
		return false;
	}
	if (varios && !cliente)
	{
		const int i = PoeArquivo(std::move(f));
		EscolheArquivo(i);
		Monta();
		return true;
	}
	(cliente ? c : s) = std::move(f);
	pilha.clear();
	grupoAtual = 0;
	Monta();
	return true;
}

void Doc::Fecha(bool cliente)
{
	if (varios && !cliente)
	{
		TiraArquivo(atual);
		return;
	}
	(cliente ? c : s).reset();
	pilha.clear();
	grupoAtual = 0;
	Monta();
}

void Doc::Agrupa(bool inicio)
{
	grupoAtual = inicio ? proxGrupo++ : 0;
}

bool Doc::Insere(int depois, int g, int indice, int& nova, std::wstring& erro)
{
	if (!s || !s->carregado)
	{
		erro = Tr(L"no file open", L"nenhum arquivo aberto", L"ningún archivo abierto", L"chưa mở tệp nào");
		return false;
	}
	if (depois < 0 && !linhas.empty())
		depois = linhas.back();
	nova = proxNova++;
	Agrupa(true);
	Guarda(nova);
	if (!s->Cria(nova, depois, erro))
	{
		Agrupa(false);
		pilha.pop_back();
		return false;
	}
	Monta();
	bool ok = true;
	for (int col = 0; col < Colunas() && ok; ++col)
	{
		const int campo = cols[(size_t)col].campo;
		const std::wstring v = campo == 0 ? std::to_wstring(g) : campo == 1 ? std::to_wstring(indice) : L"0";
		if (Valor(nova, col) != v)
			ok = Define(nova, col, v, erro);
	}
	Agrupa(false);
	if (!ok)
	{
		Desfaz();
		return false;
	}
	return true;
}

bool Doc::Troca(int a, int b, std::wstring& erro)
{
	if (!TemS(a) || !TemS(b) || a == b)
	{
		erro = Tr(L"row does not exist", L"linha inexistente", L"fila inexistente", L"dòng không tồn tại");
		return false;
	}
	std::vector<std::wstring> va, vb;
	for (int col = 0; col < Colunas(); ++col)
	{
		va.push_back(ValorLado(a, col, false));
		vb.push_back(ValorLado(b, col, false));
	}
	Agrupa(true);
	Guarda(a);
	Guarda(b);
	bool ok = true;
	for (int col = 0; col < Colunas() && ok; ++col)
	{
		if (!LocS(a, col).existe() || !LocS(b, col).existe())
			continue;
		if (va[(size_t)col] != vb[(size_t)col])
			ok = DefineLado(a, col, false, vb[(size_t)col], erro) && DefineLado(b, col, false, va[(size_t)col], erro);
	}
	if (ok)
		s->TrocaCauda(a, b);
	Agrupa(false);
	if (!ok)
		Desfaz();
	return ok;
}

bool Doc::MudouLinha(int k) const
{
	for (int col = 0; col < Colunas(); ++col)
		if (Estado(k, col) == E_MUDOU)
			return true;
	return false;
}

void Doc::Guarda(int k)
{
	Passo p;
	p.chave = k;
	p.ps = (s && s->carregado) ? s.get() : nullptr;
	p.pc = (c && c->carregado) ? c.get() : nullptr;
	p.fs = p.ps ? s->Foto(k) : "";
	p.fc = p.pc ? c->Foto(k) : "";
	p.gs = p.ps ? p.ps->geracao : 0;
	p.gc = p.pc ? p.pc->geracao : 0;
	p.grupo = grupoAtual;
	pilha.push_back(std::move(p));
	if (pilha.size() > 2000)
		pilha.erase(pilha.begin());
}

// The snapshot still applies: the same sources and none of them was written after it (the txt snapshot
// keeps the index of the entry, which changes when Gravado() rereads the file; going back to it after the
// write would overwrite another entry and the next write would lose one).
bool Doc::Valido(const Passo& p) const
{
	const Fonte* fs = (s && s->carregado) ? s.get() : nullptr;
	const Fonte* fc = (c && c->carregado) ? c.get() : nullptr;
	return p.ps == fs && p.pc == fc && (!fs || fs->geracao == p.gs) && (!fc || fc->geracao == p.gc);
}

size_t Doc::Desfazeres() const
{
	size_t n = 0;
	for (size_t i = pilha.size(); i > 0 && Valido(pilha[i - 1]); --i)
		++n;
	return n;
}

bool Doc::Desfaz()
{
	if (pilha.empty())
		return false;
	if (!Valido(pilha.back()))
	{
		// Everything below is older: the history from before the write is discarded.
		pilha.clear();
		return false;
	}
	const int g = pilha.back().grupo;
	do
	{
		const Passo p = pilha.back();
		pilha.pop_back();
		if (s && s->carregado)
			s->Volta(p.chave, p.fs);
		if (c && c->carregado)
			c->Volta(p.chave, p.fc);
	} while (g != 0 && !pilha.empty() && pilha.back().grupo == g && Valido(pilha.back()));
	Monta();
	return true;
}

std::vector<std::wstring> Doc::Valida() const
{
	std::vector<std::wstring> erros;
	for (int k : linhas)
	{
		if (!MudouLinha(k))
			continue;
		for (int col = 0; col < Colunas(); ++col)
			for (int lado = 0; lado < 2; ++lado)
			{
				Fonte* f = lado ? c.get() : s.get();
				if (!f || !f->carregado || !f->Tem(k))
					continue;
				const Loc l = lado ? LocC(k, col) : LocS(k, col);
				if (!l.existe() || !f->MudouCampo(k, cols[(size_t)col].campo))
					continue;
				std::string b;
				std::wstring e;
				if (!Converte(f, l, ValorLado(k, col, lado == 1), b, e))
				{
					std::wstring ch;
					for (size_t i = 0; i < chavePt.size(); ++i)
						ch += (i ? L"/" : L"") + chaveTexto(k, (int)i);
					erros.push_back(L"[" + ch + L"] " + NomeColuna(cols[(size_t)col]) + L": " + e);
				}
			}
	}
	// Keys outside what the GS accepts (gate.txt with gate 300: CGate::Load writes past m_This[MAX_GATE]).
	if (!varios)
		for (int k : linhas)
			if (k < chaveMin || k > chaveMax)
			{
				std::wstring ch;
				for (size_t i = 0; i < chavePt.size(); ++i)
					ch += (i ? L"/" : L"") + chaveTexto(k, (int)i);
				erros.push_back(Tf(L"[%s] the number is outside the range the GameServer accepts for this table (%lld..%lld): it writes outside its array",
					L"[%s] o número está fora do intervalo que o GameServer aceita nesta tabela (%lld..%lld): ele escreve fora do vetor",
					L"[%s] el número está fuera del intervalo que el GameServer acepta en esta tabla (%lld..%lld): escribe fuera de su vector",
					L"[%s] số nằm ngoài khoảng GameServer chấp nhận cho bảng này (%lld..%lld): nó ghi ra ngoài mảng",
					ch.c_str(), chaveMin, chaveMax));
			}
	if (s && s->carregado)
		s->Valida(erros);
	if (c && c->carregado)
		c->Valida(erros);
	// The other files of the list: the fields were already checked when editing; here, the limits.
	for (int i = 0; i < (int)lista.size(); ++i)
		if (i != atual && lista[(size_t)i].f && lista[(size_t)i].f->carregado)
			lista[(size_t)i].f->Valida(erros);
	// SECURITY FIX (2026-12-03) N18/N34: checks across the rows (gate target, shop item).
	if (validaExtra)
		validaExtra(*this, erros);
	return erros;
}

std::vector<std::wstring> Doc::CopiaLinha(int k) const
{
	std::vector<std::wstring> v;
	for (int col = 0; col < Colunas(); ++col)
	{
		const bool ts = TemS(k) && LocS(k, col).existe();
		v.push_back(ts ? ValorLado(k, col, false) : ValorLado(k, col, true));
	}
	return v;
}

bool Doc::ColaLinha(int k, const std::vector<std::wstring>& v, std::wstring& erro)
{
	if (v.size() != cols.size())
	{
		erro = Tr(L"the copied row is from another screen", L"a linha copiada é de outra tela", L"la fila copiada es de otra pantalla", L"dòng đã chép thuộc màn hình khác");
		return false;
	}
	Guarda(k);
	std::wstring erros;
	for (int col = 0; col < Colunas(); ++col)
	{
		for (int lado = 0; lado < 2; ++lado)
		{
			Fonte* f = lado ? c.get() : s.get();
			if (!f || !f->carregado || !f->Tem(k))
				continue;
			const Loc l = lado ? LocC(k, col) : LocS(k, col);
			if (!l.existe() || v[(size_t)col].empty() || ValorLado(k, col, lado == 1) == v[(size_t)col])
				continue;
			std::wstring e;
			if (!Aplica(f, k, cols[(size_t)col].campo, l, v[(size_t)col], e))
				erros += (erros.empty() ? L"" : L"; ") + NomeColuna(cols[(size_t)col]) + L": " + e;
		}
	}
	if (!erros.empty())
	{
		erro = erros;
		return false;
	}
	return true;
}

// ---------------------------------------------------------------------------------------------
// Gravar

// SECURITY FIX (2026-12-03) N34: a name that does not exist yet in the backup folder: "shop1.txt", then
// "shop1-2.txt", "shop1-3.txt"... ("" if there is none up to 999).
static std::wstring NomeBackupLivre(const std::wstring& pasta, const std::wstring& nome)
{
	const size_t ponto = nome.find_last_of(L'.');
	const std::wstring base = ponto == std::wstring::npos ? nome : nome.substr(0, ponto);
	const std::wstring ext = ponto == std::wstring::npos ? L"" : nome.substr(ponto);
	for (int n = 1; n < 1000; ++n)
	{
		const std::wstring p = pasta + L"\\" + (n == 1 ? nome : base + L"-" + std::to_wstring(n) + ext);
		if (GetFileAttributesW(p.c_str()) == INVALID_FILE_ATTRIBUTES && GetLastError() == ERROR_FILE_NOT_FOUND)
			return p;
	}
	return L"";
}

bool Grava(Fonte& f, const std::wstring& pastaBackup, std::vector<std::wstring>& gravados, std::wstring& erro)
{
	if (!f.carregado || !f.Mudou())
		return true;
	const std::vector<std::string> novo = f.Monta();
	CreateDirectoryW(pastaBackup.c_str(), nullptr);
	for (size_t i = 0; i < novo.size() && i < f.caminhos.size(); ++i)
	{
		std::string atual;
		const bool existe = LeArquivo(f.caminhos[i], atual);
		if (!existe)
		{
			if (!f.Existia(i))
				continue;		// file that did not exist when it was loaded: it is not created
			// It was loaded and now it cannot be read: removed or locked by another program. Nothing is
			// written and the edits stay (Gravado is not called): the caller says it was not saved.
			if (GetFileAttributesW(f.caminhos[i].c_str()) == INVALID_FILE_ATTRIBUTES)
				erro = Tf(L"%s no longer exists: nothing was written and the edits are still open (use Save as)",
					L"%s não existe mais: nada foi gravado e as edições continuam abertas (use Salvar como)",
					L"%s ya no existe: no se guardó nada y las ediciones siguen abiertas (use Guardar como)",
					L"%s không còn tồn tại: chưa ghi gì và các chỉnh sửa vẫn còn (dùng Lưu thành)", f.caminhos[i].c_str());
			else
				erro = Tf(L"could not read %s (locked by another program?): nothing was written and the edits are still open",
					L"não consegui ler %s (bloqueado por outro programa?): nada foi gravado e as edições continuam abertas",
					L"no se pudo leer %s (¿bloqueado por otro programa?): no se guardó nada y las ediciones siguen abiertas",
					L"không đọc được %s (bị chương trình khác khóa?): chưa ghi gì và các chỉnh sửa vẫn còn", f.caminhos[i].c_str());
			return false;
		}
		if (atual == novo[i] && !f.forcar)
			continue;
		// SECURITY FIX (2026-12-03) N34: before, ERROR_FILE_EXISTS counted as success, so a second file with the
		// same name (another folder) in the same save had no backup. Now each copy gets a free name.
		const std::wstring bk = NomeBackupLivre(pastaBackup, NomeArquivo(f.caminhos[i]));
		if (bk.empty() || !CopyFileW(f.caminhos[i].c_str(), bk.c_str(), TRUE))
		{
			erro = Tf(L"could not copy to the backup: %s", L"não consegui copiar para o backup: %s", L"no se pudo copiar a la copia de seguridad: %s", L"không chép được sang bản sao lưu: %s", bk.c_str());
			return false;
		}
		if (!EscreveArquivo(f.caminhos[i], novo[i]))
		{
			erro = Tf(L"could not write %s (the edits are still open: nothing was lost)", L"não consegui gravar %s (as edições continuam abertas: nada se perdeu)", L"no se pudo guardar %s (las ediciones siguen abiertas: no se perdió nada)", L"không ghi được %s (các chỉnh sửa vẫn còn: không mất gì)", f.caminhos[i].c_str());
			return false;
		}
		gravados.push_back(f.caminhos[i]);
	}
	f.Gravado();
	++f.geracao;		// the undo snapshots taken before no longer apply (Doc::Valido)
	return true;
}

bool GravaComo(Fonte& f, const std::wstring& caminho, const std::wstring& pastaBackup, std::wstring& erro)
{
	if (!f.carregado || f.caminhos.size() != 1)
	{
		erro = Tr(L"nothing open on this side", L"nada aberto neste lado", L"nada abierto en este lado", L"không có gì mở ở phía này");
		return false;
	}
	const std::string novo = f.Monta()[0];
	if (GetFileAttributesW(caminho.c_str()) != INVALID_FILE_ATTRIBUTES)
	{
		CreateDirectoryW(pastaBackup.c_str(), nullptr);
		const std::wstring bk = NomeBackupLivre(pastaBackup, NomeArquivo(caminho));	// SECURITY FIX (2026-12-03) N34
		if (bk.empty() || !CopyFileW(caminho.c_str(), bk.c_str(), TRUE))
		{
			erro = Tf(L"could not copy to the backup: %s", L"não consegui copiar para o backup: %s", L"no se pudo copiar a la copia de seguridad: %s", L"không chép được sang bản sao lưu: %s", bk.c_str());
			return false;
		}
	}
	if (!EscreveArquivo(caminho, novo))
	{
		erro = Tf(L"could not write %s", L"não consegui gravar %s", L"no se pudo guardar %s", L"không ghi được %s", caminho.c_str());
		return false;
	}
	f.caminhos[0] = caminho;
	f.nome = NomeArquivo(caminho);
	f.Gravado();
	++f.geracao;
	return true;
}

std::wstring NomeDoArquivo(const std::wstring& caminho) { return NomeArquivo(caminho); }

std::vector<std::wstring> ArquivosDaPasta(const std::wstring& pasta, const std::wstring& mascara)
{
	std::vector<std::pair<long long, std::wstring>> v;
	WIN32_FIND_DATAW fd;
	HANDLE h = FindFirstFileW((pasta + L"\\" + mascara).c_str(), &fd);
	if (h == INVALID_HANDLE_VALUE)
		return {};
	do
	{
		if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
			continue;
		// Order by the number in the name (shop2 before shop10; eventitembag.txt, with no number, first).
		long long n = -1;
		for (const wchar_t* p = fd.cFileName; *p; ++p)
			if (iswdigit(*p))
			{
				n = _wtoi64(p);
				break;
			}
		v.push_back({ n, fd.cFileName });
	} while (FindNextFileW(h, &fd));
	FindClose(h);
	std::sort(v.begin(), v.end(), [](const auto& a, const auto& b) { return a.first != b.first ? a.first < b.first : _wcsicmp(a.second.c_str(), b.second.c_str()) < 0; });
	std::vector<std::wstring> r;
	for (auto& x : v)
		r.push_back(pasta + L"\\" + x.second);
	return r;
}

std::vector<int> PosicoesLoja(const Doc& d, const std::function<bool(int tipo, int& w, int& h)>& tamanho)
{
	// CShop::InsertItem and InentoryMapCheck (Shop.cpp): scans y 0..14 and x 0..7; at a free cell,
	// checks whether the item fits (without going past 8 x 15 and without an occupied cell) and marks the cells.
	std::vector<int> r;
	bool mapa[120] = {};
	for (int k : d.linhas)
	{
		const int g = _wtoi(d.ValorLado(k, 0, false).c_str()), x = _wtoi(d.ValorLado(k, 1, false).c_str());
		int w = 0, h = 0;
		if (!tamanho(g * 32 + x, w, h))
		{
			r.push_back(-2);
			continue;
		}
		int achou = -1;
		for (int y0 = 0; y0 < 15 && achou < 0; ++y0)
			for (int x0 = 0; x0 < 8 && achou < 0; ++x0)
			{
				if (mapa[y0 * 8 + x0])
					continue;
				if (x0 + w > 8 || y0 + h > 15)
					continue;
				bool livre = true;
				for (int yy = 0; yy < h && livre; ++yy)
					for (int xx = 0; xx < w && livre; ++xx)
						livre = !mapa[(y0 + yy) * 8 + x0 + xx];
				if (!livre)
					continue;
				for (int yy = 0; yy < h; ++yy)
					for (int xx = 0; xx < w; ++xx)
						mapa[(y0 + yy) * 8 + x0 + xx] = true;
				achou = y0 * 8 + x0;
			}
		r.push_back(achou);
	}
	return r;
}

std::wstring InfoArquivo(const std::wstring& docId, const std::wstring& nomeArquivo, const std::function<std::wstring(int)>& nomeMonstro)
{
	std::wstring n = nomeArquivo;
	for (auto& ch : n)
		ch = towlower(ch);
	auto npcs = [&](std::initializer_list<int> l) {
		std::wstring t;
		for (int m : l)
		{
			const std::wstring nm = nomeMonstro ? nomeMonstro(m) : L"";
			t += (t.empty() ? L"" : L", ") + std::wstring(L"NPC ") + std::to_wstring(m) + (nm.empty() ? L"" : L" " + nm);
		}
		return t;
	};
	if (docId == L"lojas")
	{
		// gObjSetMonster (user.cpp:1586-1607) gives the ShopNumber by the NPC class; ShopDataLoad
		// (Shop.cpp:186) reads shop0..shop10; CGTalkRequestRecv (ProtocolNpc.cpp:219) only opens shops < 11.
		static const struct { const wchar_t* arq; std::initializer_list<int> npc; } kLojas[] = {
			{ L"shop0.txt", { 251 } }, { L"shop1.txt", { 255 } }, { L"shop2.txt", { 254 } }, { L"shop3.txt", { 250 } },
			{ L"shop4.txt", { 248 } }, { L"shop5.txt", { 239, 253 } }, { L"shop6.txt", { 244 } }, { L"shop7.txt", { 245 } },
			{ L"shop8.txt", { 246 } }, { L"shop9.txt", { 243 } }, { L"shop10.txt", { 242 } },
		};
		for (auto& l : kLojas)
			if (n == l.arq)
				return npcs(l.npc);
		return ZuiTr(L"The GameServer does not read this file (ShopDataLoad reads shop0..shop10)", L"O GameServer não lê este arquivo (o ShopDataLoad lê shop0..shop10)",
			L"El GameServer no lee este archivo (ShopDataLoad lee shop0..shop10)", L"GameServer không đọc tệp này (ShopDataLoad đọc shop0..shop10)");
	}
	if (docId == L"bolsas")
	{
		// ReadEventItemBags (Gamemain.cpp:1094) says which bag each file feeds; who opens each bag:
		// CGItemDropRequest (ProtocolItem.cpp) by the level of the 14/11 box, Event.cpp and gObjMonster.cpp.
		const wchar_t* t = nullptr;
		if (n == L"eventitembag.txt")
			t = ZuiTr(L"Box of Luck (14/11 level 0, from monster 43); also the Box of Gold (level 7)", L"Caixa da sorte (14/11 nível 0, do monstro 43); também a caixa de ouro (nível 7)",
				L"Caja de la suerte (14/11 nivel 0, del monstruo 43); también la caja de oro (nivel 7)", L"Hộp may mắn (14/11 cấp 0, từ quái 43); cả hộp vàng (cấp 7)");
		else if (n == L"eventitembag2.txt")
			t = ZuiTr(L"Monster 55 when it dies (AttackEvent55BagOpen, gObjMonster.cpp)", L"Monstro 55 ao morrer (AttackEvent55BagOpen, gObjMonster.cpp)",
				L"Monstruo 55 al morir (AttackEvent55BagOpen, gObjMonster.cpp)", L"Quái 55 khi chết (AttackEvent55BagOpen, gObjMonster.cpp)");
		else if (n == L"eventitembag3.txt")
			t = ZuiTr(L"Loaded (Mon53), but nothing opens it in the 0.96.40 (AttackEvent53BagOpen is never called)", L"Carregada (Mon53), mas nada a abre no 0.96.40 (AttackEvent53BagOpen não é chamada)",
				L"Cargada (Mon53), pero nada la abre en el 0.96.40 (AttackEvent53BagOpen no se llama)", L"Được nạp (Mon53) nhưng không gì mở nó ở 0.96.40 (AttackEvent53BagOpen không được gọi)");
		else if (n == L"eventitembag4.txt")
			t = ZuiTr(L"Star of Christmas (14/11 level 1)", L"Estrela de Natal (14/11 nível 1)", L"Estrella de Navidad (14/11 nivel 1)", L"Sao Giáng sinh (14/11 cấp 1)");
		else if (n == L"eventitembag5.txt")
			t = ZuiTr(L"Fire Cracker (14/11 level 2) and Heart of Love (level 3): both read this file", L"Fire Cracker (14/11 nível 2) e Heart of Love (nível 3): as duas leem este arquivo",
				L"Fire Cracker (14/11 nivel 2) y Heart of Love (nivel 3): las dos leen este archivo", L"Fire Cracker (14/11 cấp 2) và Heart of Love (cấp 3): cả hai đọc tệp này");
		else if (n == L"eventitembag6.txt")
			t = ZuiTr(L"Gold Medal (14/11 level 6)", L"Medalha de ouro (14/11 nível 6)", L"Medalla de oro (14/11 nivel 6)", L"Huy chương vàng (14/11 cấp 6)");
		else if (n == L"eventitembag7.txt")
			t = ZuiTr(L"Silver Medal (14/11 level 5)", L"Medalha de prata (14/11 nível 5)", L"Medalla de plata (14/11 nivel 5)", L"Huy chương bạc (14/11 cấp 5)");
		else if (n == L"eventitembag8.txt")
			t = ZuiTr(L"Eldorado box level 8 (GoldGoblen)", L"Caixa do Eldorado nível 8 (GoldGoblen)", L"Caja de Eldorado nivel 8 (GoldGoblen)", L"Hộp Eldorado cấp 8 (GoldGoblen)");
		else if (n == L"eventitembag9.txt")
			t = ZuiTr(L"Eldorado box level 9 (Titan; monster 53 drops it)", L"Caixa do Eldorado nível 9 (Titan; o monstro 53 larga)", L"Caja de Eldorado nivel 9 (Titan; la suelta el monstruo 53)", L"Hộp Eldorado cấp 9 (Titan; quái 53 rơi)");
		else if (n == L"eventitembag10.txt")
			t = ZuiTr(L"Eldorado box level 10 (GoldDercon)", L"Caixa do Eldorado nível 10 (GoldDercon)", L"Caja de Eldorado nivel 10 (GoldDercon)", L"Hộp Eldorado cấp 10 (GoldDercon)");
		else if (n == L"eventitembag11.txt")
			t = ZuiTr(L"Eldorado box level 11 (Devil Lizard King)", L"Caixa do Eldorado nível 11 (Devil Lizard King)", L"Caja de Eldorado nivel 11 (Devil Lizard King)", L"Hộp Eldorado cấp 11 (Devil Lizard King)");
		else if (n == L"eventitembag12.txt")
			t = ZuiTr(L"Eldorado box level 12 (Kantur)", L"Caixa do Eldorado nível 12 (Kantur)", L"Caja de Eldorado nivel 12 (Kantur)", L"Hộp Eldorado cấp 12 (Kantur)");
		return t ? t : ZuiTr(L"The GameServer does not read this file (ReadEventItemBags reads eventitembag.txt and 2..12)", L"O GameServer não lê este arquivo (o ReadEventItemBags lê eventitembag.txt e 2..12)",
			L"El GameServer no lee este archivo (ReadEventItemBags lee eventitembag.txt y 2..12)", L"GameServer không đọc tệp này (ReadEventItemBags đọc eventitembag.txt và 2..12)");
	}
	return L"";
}

bool IdaEVolta(const Fonte& f, std::vector<std::wstring>& relatorio)
{
	if (!f.carregado)
		return true;
	const auto m = f.Monta();
	bool ok = true;
	for (size_t i = 0; i < m.size() && i < f.caminhos.size(); ++i)
	{
		std::string d;
		if (!LeArquivo(f.caminhos[i], d))
			continue;
		const bool igual = d == m[i];
		ok = ok && igual;
		relatorio.push_back((igual ? L"OK    " : L"FALHA ") + f.caminhos[i] + L" (" + Num((long long)d.size()) + L" bytes)");
	}
	return ok;
}

// ---------------------------------------------------------------------------------------------
// The screens

namespace {

enum CampoItem
{
	IW, IH, ISERIAL, IOPT, IMON, INOME_S, INOME_C, INIVEL, IDMIN, IDMAX, IVEL, IDUR, IMDUR, IFOR, IAGI,
	IDEF, IMDEF, IANDAR, IR0, IR1, IR2, IR3, IVALOR, INREQ, IEREQ, IPRECO, IC0, IC1, IC2, IC3, IDUAS, IBLOQ,
	ITOTAL
};

const long long kNumMax = 65535;
const long long kZenMax = 2000000000;

// Position of the token of each field in item(Kor).txt (OpenItemScript, zzzitem.cpp:1647).
Loc LayoutItemS(int k, int campo)
{
	const int g = k / 32;
	switch (campo)
	{
	case IW: return N(1, 1, 8);
	case IH: return N(2, 1, 8);
	case ISERIAL: return N(3, 0, 255);
	case IOPT: return N(4, 0, 255);
	case IMON: return N(5, 0, 255);
	case INOME_S: return S(6, 31);
	default: break;
	}
	int pos[ITOTAL];
	for (int& p : pos)
		p = -1;
	int c0 = -1;
	if (g <= 5)
	{
		pos[INIVEL] = 7; pos[IDMIN] = 8; pos[IDMAX] = 9; pos[IVEL] = 10; pos[IDUR] = 11; pos[IMDUR] = 12; pos[IFOR] = 13; pos[IAGI] = 14;
		c0 = 15;
	}
	else if (g <= 11)
	{
		pos[INIVEL] = 7;
		pos[IDEF] = 8;
		int p = 9;
		if (g >= 7 && g <= 9)
			pos[IMDEF] = p++;
		else if (g == 10)
			pos[IVEL] = p++;
		else if (g == 11)
			pos[IANDAR] = p++;
		pos[IDUR] = p++; pos[IFOR] = p++; pos[IAGI] = p++;
		c0 = p;
	}
	else if (g == 12)
	{
		pos[INIVEL] = 7; pos[IDEF] = 8; pos[IDUR] = 9; pos[INREQ] = 10; pos[IEREQ] = 11; pos[IFOR] = 12; pos[IAGI] = 13; pos[IPRECO] = 14;
		c0 = 15;
	}
	else if (g == 13)
	{
		pos[INIVEL] = 7; pos[IDUR] = 8; pos[IR0] = 9; pos[IR1] = 10; pos[IR2] = 11; pos[IR3] = 12;
		c0 = 13;
	}
	else if (g == 14)
	{
		pos[IVALOR] = 7; pos[INIVEL] = 8;
	}
	else if (g == 15)
	{
		pos[INIVEL] = 7; pos[INREQ] = 8; pos[IEREQ] = 9; pos[IPRECO] = 10;
		c0 = 11;
	}
	if (c0 >= 0)
	{
		pos[IC0] = c0; pos[IC1] = c0 + 1; pos[IC2] = c0 + 2; pos[IC3] = c0 + 3;
	}
	if (campo < 0 || campo >= ITOTAL || pos[campo] < 0)
		return Loc();
	if (campo >= IC0 && campo <= IC3)
		return N(pos[campo], 0, 3);
	// ITEM_ATTRIBUTE of the GS (Include/ItemDef.h): BuyMoney is int; RequireStrength, RequireDexterity,
	// RequireEnergy, RequireLevel and Value are WORD; the rest (Level, damage, speeds, durabilities,
	// defenses, resistances) are BYTE: a bigger number would be cut by the (int) -> BYTE of OpenItemScript.
	if (campo == IPRECO)
		return N(pos[campo], 0, kZenMax);
	if (campo == IFOR || campo == IAGI || campo == INREQ || campo == IEREQ || campo == IVALOR)
		return N(pos[campo], 0, kNumMax);
	return N(pos[campo], 0, 255);
}

// Offset of each field in the Item.bmd record (what LoadItemScriptTxt writes, per group).
Loc LayoutItemC(int k, int campo)
{
	const int g = k / 32;
	switch (campo)
	{
	case INOME_C: return S(0x00, 29);
	case IW: return B(0x20, 'b', 1, 8);
	case IH: return B(0x21, 'b', 1, 8);
	default: break;
	}
	const bool cls = g <= 13 || g == 15;
	if (cls && campo >= IC0 && campo <= IC3)
		return B(0x38 + (campo - IC0), 'b');
	if (g <= 5)
		switch (campo)
		{
		case INIVEL: return B(0x1F, 'b');
		case IDMIN: return B(0x22, 'b');
		case IDMAX: return B(0x23, 'b');
		case IVEL: return B(0x27, 'b');
		case IDUR: return B(0x29, 'b');
		case IMDUR: return B(0x2A, 'b');
		case IFOR: return B(0x2C, 'w');
		case IAGI: return B(0x2E, 'w');
		case IDUAS: return B(0x1E, 'b', 0, 1);
		}
	else if (g <= 11)
		switch (campo)
		{
		case INIVEL: return B(0x1F, 'b');
		case IBLOQ: return g == 6 ? B(0x24, 'b') : Loc();
		case IDEF: return B(0x25, 'b');
		case IMDEF: return (g >= 7 && g <= 9) ? B(0x26, 'b') : Loc();
		case IVEL: return g == 10 ? B(0x27, 'b') : Loc();
		case IANDAR: return g == 11 ? B(0x28, 'b') : Loc();
		case IDUR: return B(0x29, 'b');
		case IFOR: return B(0x2C, 'w');
		case IAGI: return B(0x2E, 'w');
		}
	else if (g == 12)
		switch (campo)
		{
		case INIVEL: return B(0x1F, 'b');
		case IDEF: return B(0x25, 'b');
		case IDUR: return B(0x29, 'b');
		case INREQ: return B(0x31, 'b');
		case IEREQ: return B(0x30, 'b');
		case IFOR: return B(0x2C, 'w');
		case IAGI: return B(0x2E, 'w');
		}
	else if (g == 13)
		switch (campo)
		{
		case INIVEL: return B(0x1F, 'b');
		case IDUR: return B(0x29, 'b');
		case IR0: return B(0x3C, 'b');
		case IR1: return B(0x3D, 'b');
		case IR2: return B(0x3E, 'b');
		case IR3: return B(0x3F, 'b');
		case INREQ: return B(0x31, 'b');
		}
	else if (g == 14)
		switch (campo)
		{
		case IVALOR: return B(0x32, 'b');
		case INIVEL: return B(0x1F, 'b');
		}
	else if (g == 15)
		switch (campo)
		{
		case INIVEL: return B(0x1F, 'b');
		case INREQ: return B(0x31, 'b');
		case IEREQ: return B(0x30, 'b');
		case IDMIN: return B(0x22, 'b');
		case IDMAX: return B(0x23, 'b');
		}
	return Loc();
}

ColDef Col(const wchar_t* en, const wchar_t* pt, const wchar_t* es, const wchar_t* vi, int campo, int lado, int larg, bool nome = false)
{
	ColDef c;
	c.en = en; c.pt = pt; c.es = es; c.vi = vi;
	c.campo = campo;
	c.lado = lado;
	c.largura = larg;
	c.nome = nome;
	return c;
}

std::unique_ptr<FonteTxt> Txt(const std::wstring& nome, std::vector<std::wstring> caminhos, bool servidor, UINT cp, Parser p, std::function<Loc(int, int)> layout, bool aceitaVazio = false)
{
	auto f = std::make_unique<FonteTxt>();
	f->aceitaVazio = aceitaVazio;
	f->nome = nome;
	f->caminhos = std::move(caminhos);
	f->servidor = servidor;
	f->cp = cp;
	f->parser = std::move(p);
	f->layout = std::move(layout);
	f->Carrega();
	return f;
}

std::unique_ptr<FonteBmd> Bmd(const std::wstring& nome, const std::wstring& caminho, UINT cp, int tam, int n, int cs, bool sempre, std::function<Loc(int, int)> layout, bool invertido = false)
{
	auto f = std::make_unique<FonteBmd>();
	f->invertido = invertido;
	f->nome = nome;
	f->caminhos = { caminho };
	f->servidor = false;
	f->cp = cp;
	f->tam = tam;
	f->n = n;
	f->chaveCs = cs;
	f->sempre = sempre;
	f->layout = std::move(layout);
	f->Carrega();
	return f;
}

std::wstring Dec(int v) { return std::to_wstring(v); }

// First free key on both sides from 'de' up to 'ate'.
int Livre(const Doc* d, int de, int ate)
{
	for (int k = de; k <= ate; ++k)
		if (!d->TemS(k) && !d->TemC(k))
			return k;
	return -1;
}

void PoeChave0(int k, std::vector<std::string>& v)
{
	if (!v.empty())
		v[0] = std::to_string(k);
}

} // namespace

std::vector<std::unique_ptr<Doc>> CriaDocs(const std::wstring& sv, const std::wstring& cl, UINT cpC, UINT cpS)
{
	std::vector<std::unique_ptr<Doc>> docs;
	// The default files of each side in the folders (without the folder: the side starts closed).
	const std::wstring kor = sv.empty() ? L"" : sv + L"\\lang\\kor\\";
	const std::wstring loc = cl.empty() ? L"" : cl + L"\\Local\\";
	struct Padrao { Doc* d; std::wstring s, c; };
	std::vector<Padrao> padrao;

	// ---- Items ----
	{
		auto d = std::make_unique<Doc>();
		Doc* dp = d.get();
		d->id = L"itens";
		d->en = L"Items"; d->pt = L"Itens"; d->es = L"Objetos"; d->vi = L"Vật phẩm";
		d->arqS = L"item(Kor).txt";
		d->arqC = L"Item.bmd";
		d->fabS = [cpS](const std::wstring& p) -> std::unique_ptr<Fonte> {
			auto f = Txt(NomeArquivo(p), { p }, true, cpS, ParserItem, LayoutItemS);
			FonteTxt* fp = f.get();
			f->poeChave = [](int k, std::vector<std::string>& v) { if (!v.empty()) v[0] = std::to_string(k % 32); };
			f->modeloPara = [fp](int k) {
				int m = -1;
				for (int x : fp->Chaves())
					if (x / 32 == k / 32)
						m = x;
				return m;
			};
			// Weapons: OpenItemScript does Durability += MagicDurability in a BYTE (the sum past 255 wraps).
			f->confere = [fp](int k, int campo, const std::string& v, std::wstring& erro) {
				if (k / 32 > 5 || (campo != IDUR && campo != IMDUR))
					return true;
				const long long soma = _atoi64(v.c_str()) + _atoi64(fp->Le(k, campo == IDUR ? IMDUR : IDUR).c_str());
				if (soma <= 255)
					return true;
				erro = Tf(L"%s: durability + magic durability = %lld; the GS adds them in a BYTE (at most 255)",
					L"%s: durabilidade + durabilidade mágica = %lld; o GS soma as duas num BYTE (no máximo 255)",
					L"%s: durabilidad + durabilidad mágica = %lld; el GS las suma en un BYTE (como máximo 255)",
					L"%s: độ bền + bền phép = %lld; GS cộng hai giá trị trong một BYTE (tối đa 255)", fp->nome.c_str(), soma);
				return false;
			};
			return f;
		};
		d->fabC = [cpC](const std::wstring& p) -> std::unique_ptr<Fonte> {
			auto f = Bmd(NomeArquivo(p), p, cpC, 0x40, 512, 0xE2F1, false, LayoutItemC, true);
			// What LoadItemScriptTxt (ZzzInfomation.cpp:795) derives when it builds the record from the txt, and the
			// GS (OpenItemScript) the same way: TwoHand (+0x1E) = width >= 2 in groups 0..5; group 6: block
			// (+0x24) = level; group 13: req. level (+0x31) = level; group 15: damage +0x22 = level and +0x23 =
			// level + level / 2 (8 bits). Recalculated when the field they come from is written (a new weapon of
			// width 2 gets TwoHand = 1); the derived column stays editable by hand afterwards.
			f->deriva = [](int k, int campo, std::string& r) {
				const int g = k / 32;
				uint8_t* b = reinterpret_cast<uint8_t*>(&r[0]);
				if (campo == IW && g >= 0 && g <= 5)
					b[0x1E] = b[0x20] >= 2 ? 1 : 0;
				if (campo != INIVEL)
					return;
				if (g == 6)
					b[0x24] = b[0x1F];
				else if (g == 13)
					b[0x31] = b[0x1F];
				else if (g == 15)
				{
					b[0x22] = b[0x1F];
					b[0x23] = (uint8_t)((b[0x1F] >> 1) + b[0x1F]);
				}
			};
			return f;
		};
		padrao.push_back({ d.get(), kor + L"item(Kor).txt", loc + L"Item.bmd" });
		d->chaveEn = { L"Group", L"Index" };
		d->chavePt = { L"Grupo", L"Índice" };
		d->chaveEs = { L"Grupo", L"Índice" };
		d->chaveVi = { L"Nhóm", L"Chỉ số" };
		d->chaveMin = 0;
		d->chaveMax = 16 * 32 - 1;		// ItemAttribute[MAX_ITEM]: group 0..15, index 0..31 (MAX_ITEM_INDEX)
		d->chaveTexto = [](int k, int i) { return Dec(i == 0 ? k / 32 : k % 32); };
		d->grupo = [](int k) { return k / 32; };
		d->chaveLivre = [dp](int m) { const int g = m / 32; return Livre(dp, g * 32, g * 32 + 31); };
		d->cols = {
			Col(L"Name (server)", L"Nome (servidor)", L"Nombre (servidor)", L"Tên (server)", INOME_S, 1, 150, true),
			Col(L"Name (client)", L"Nome (cliente)", L"Nombre (cliente)", L"Tên (client)", INOME_C, 2, 150, true),
			Col(L"Width", L"Largura", L"Ancho", L"Rộng", IW, 0, 56),
			Col(L"Height", L"Altura", L"Alto", L"Cao", IH, 0, 56),
			Col(L"Level", L"Nível", L"Nivel", L"Cấp", INIVEL, 0, 52),
			Col(L"Dmg min", L"Dano mín", L"Daño mín", L"ST min", IDMIN, 0, 64),
			Col(L"Dmg max", L"Dano máx", L"Daño máx", L"ST max", IDMAX, 0, 64),
			Col(L"Speed", L"Velocidade", L"Velocidad", L"Tốc độ", IVEL, 0, 72),
			Col(L"Durability", L"Durab.", L"Durab.", L"Độ bền", IDUR, 0, 56),
			Col(L"Magic dur.", L"Durab. mág.", L"Durab. mág.", L"Bền phép", IMDUR, 0, 72),
			Col(L"Strength", L"Força", L"Fuerza", L"Sức mạnh", IFOR, 0, 60),
			Col(L"Agility", L"Agilidade", L"Agilidad", L"Nhanh nhẹn", IAGI, 0, 64),
			Col(L"Defense", L"Defesa", L"Defensa", L"Phòng thủ", IDEF, 0, 60),
			Col(L"Magic def.", L"Def. mágica", L"Def. mágica", L"Thủ phép", IMDEF, 0, 72),
			Col(L"Walk speed", L"Andar", L"Andar", L"Tốc chạy", IANDAR, 0, 56),
			Col(L"Res. ice", L"Res. gelo", L"Res. hielo", L"Kháng băng", IR0, 0, 60),
			Col(L"Res. poison", L"Res. veneno", L"Res. veneno", L"Kháng độc", IR1, 0, 64),
			Col(L"Res. lightning", L"Res. raio", L"Res. rayo", L"Kháng sét", IR2, 0, 60),
			Col(L"Res. fire", L"Res. fogo", L"Res. fuego", L"Kháng lửa", IR3, 0, 60),
			Col(L"Value", L"Valor", L"Valor", L"Giá trị", IVALOR, 0, 60),
			Col(L"Req. level", L"Nível req.", L"Nivel req.", L"Cấp yêu cầu", INREQ, 0, 64),
			Col(L"Req. energy", L"Energia req.", L"Energía req.", L"NL yêu cầu", IEREQ, 0, 72),
			Col(L"Price [S]", L"Preço [S]", L"Precio [S]", L"Giá [S]", IPRECO, 1, 72),
			Col(L"DW/SM", L"DW/SM", L"DW/SM", L"DW/SM", IC0, 0, 50),
			Col(L"DK/BK", L"DK/BK", L"DK/BK", L"DK/BK", IC1, 0, 50),
			Col(L"Elf/ME", L"Elfa/ME", L"Elfa/ME", L"Elf/ME", IC2, 0, 50),
			Col(L"MG", L"MG", L"MG", L"MG", IC3, 0, 44),
			Col(L"Serial [S]", L"Serial [S]", L"Serial [S]", L"Serial [S]", ISERIAL, 1, 56),
			Col(L"Option [S]", L"Opção [S]", L"Opción [S]", L"Tùy chọn [S]", IOPT, 1, 60),
			Col(L"Drop [S]", L"Drop [S]", L"Drop [S]", L"Rơi [S]", IMON, 1, 52),
			Col(L"Two hands [C]", L"Duas mãos [C]", L"Dos manos [C]", L"Hai tay [C]", IDUAS, 2, 80),
			Col(L"Block [C]", L"Bloqueio [C]", L"Bloqueo [C]", L"Chặn [C]", IBLOQ, 2, 64),
		};
		docs.push_back(std::move(d));
	}

	// ---- Skills ----
	{
		enum { NS, NC, NREQ, DANO, MANA, AG, DIST, EREQ, C0, C1, C2, C3 };
		auto d = std::make_unique<Doc>();
		Doc* dp = d.get();
		d->id = L"skills";
		d->en = L"Skills"; d->pt = L"Skills"; d->es = L"Habilidades"; d->vi = L"Kỹ năng";
		d->arqS = L"skill(Kor).txt";
		d->arqC = L"Skill.bmd";
		padrao.push_back({ d.get(), kor + L"skill(Kor).txt", loc + L"Skill.bmd" });
		d->fabS = [cpS](const std::wstring& p) -> std::unique_ptr<Fonte> {
			auto f = Txt(NomeArquivo(p), { p }, true, cpS, Plano(12, false, false), [](int, int c) -> Loc {
				switch (c)
				{
				// CMagicDamage (MagicDamage.h): m_rLevel and m_Distance are BYTE, m_Mana and m_BrainPower WORD.
				case NS: return S(1, 49);
				case NREQ: return N(2, 0, 255);
				case DANO: return N(3, 0, kNumMax);
				case MANA: return N(4, 0, kNumMax);
				case AG: return N(5, 0, kNumMax);
				case DIST: return N(6, 0, 255);
				case EREQ: return N(7, 0, kNumMax);
				case C0: case C1: case C2: case C3: return N(8 + (c - C0), 0, 3);
				}
				return Loc();
			});
			FonteTxt* fp = f.get();
			f->poeChave = PoeChave0;
			f->modeloPara = [fp](int) { auto k = fp->Chaves(); return k.empty() ? -1 : k.back(); };
			return f;
		};
		d->fabC = [cpC](const std::wstring& p) -> std::unique_ptr<Fonte> {
			return Bmd(NomeArquivo(p), p, cpC, 0x28, 64, 0x5A18, false, [](int, int c) -> Loc {
				switch (c)
				{
				case NC: return S(0x00, 31);
				case NREQ: return B(0x20, 'b');
				case DANO: return B(0x21, 'b');
				case MANA: return B(0x22, 'w');
				case AG: return B(0x24, 'w');
				case DIST: return B(0x26, 'b');
				case EREQ: return B(0x27, 'b');
				}
				return Loc();
			});
		};
		d->chaveEn = { L"Number" };
		d->chavePt = { L"Número" };
		d->chaveEs = { L"Número" };
		d->chaveVi = { L"Số" };
		d->chaveMin = 0;
		d->chaveMax = 254;		// LogSkillList: DefMagicInf[number] (MAX_MAGICINF 255, MagicInf.cpp) with no check; MAX_SKILL 256
		d->chaveLivre = [dp](int) { return Livre(dp, 1, 63); };
		d->chaveTexto = [](int k, int) { return Dec(k); };
		d->cols = {
			Col(L"Name (server)", L"Nome (servidor)", L"Nombre (servidor)", L"Tên (server)", NS, 1, 150, true),
			Col(L"Name (client)", L"Nome (cliente)", L"Nombre (cliente)", L"Tên (client)", NC, 2, 150, true),
			Col(L"Req. level", L"Nível req.", L"Nivel req.", L"Cấp yêu cầu", NREQ, 0, 72),
			Col(L"Damage", L"Dano", L"Daño", L"Sát thương", DANO, 0, 64),
			Col(L"Mana", L"Mana", L"Maná", L"Mana", MANA, 0, 64),
			Col(L"AG", L"AG", L"AG", L"AG", AG, 0, 52),
			Col(L"Distance", L"Distância", L"Distancia", L"Khoảng cách", DIST, 0, 64),
			Col(L"Req. energy", L"Energia req.", L"Energía req.", L"NL yêu cầu", EREQ, 0, 80),
			Col(L"DW [S]", L"DW [S]", L"DW [S]", L"DW [S]", C0, 1, 52),
			Col(L"DK [S]", L"DK [S]", L"DK [S]", L"DK [S]", C1, 1, 52),
			Col(L"Elf [S]", L"Elfa [S]", L"Elfa [S]", L"Elf [S]", C2, 1, 52),
			Col(L"MG [S]", L"MG [S]", L"MG [S]", L"MG [S]", C3, 1, 52),
		};
		docs.push_back(std::move(d));
	}

	// ---- Gates ----
	{
		auto d = std::make_unique<Doc>();
		Doc* dp = d.get();
		d->id = L"gates";
		d->en = L"Gates"; d->pt = L"Gates"; d->es = L"Portales"; d->vi = L"Cổng";
		d->arqS = L"gate.txt";
		d->arqC = L"Gate.bmd";
		padrao.push_back({ d.get(), sv.empty() ? L"" : sv + L"\\gate.txt", cl.empty() ? L"" : cl + L"\\Gate.bmd" });
		d->fabS = [cpS](const std::wstring& p) -> std::unique_ptr<Fonte> {
			auto f = Txt(NomeArquivo(p), { p }, true, cpS, Plano(10, false, false), [](int, int c) -> Loc {
				// CGate (Gate.h): every field is BYTE (m_Level too).
				// SECURITY FIX (2026-12-03) N18: Map (column 1) up to MAX_MAP-1 = 16 (define.h: MAX_MAP 17); a gate to
				// map 17+ makes the GS index MapC[] out of its array when someone walks into it.
				static const long long mx[9] = { 3, 16, 255, 255, 255, 255, 255, 8, 255 };
				return (c >= 0 && c < 9) ? N(1 + c, 0, mx[c]) : Loc();
			});
			FonteTxt* fp = f.get();
			f->poeChave = PoeChave0;
			f->modeloPara = [fp](int) { auto k = fp->Chaves(); return k.empty() ? -1 : k.back(); };
			return f;
		};
		d->fabC = [cpC](const std::wstring& p) -> std::unique_ptr<Fonte> {
			return Bmd(NomeArquivo(p), p, cpC, 9, 100, -1, false, [](int, int c) -> Loc {
				return (c >= 0 && c < 9) ? B(c, 'b') : Loc();
			});
		};
		d->chaveEn = { L"Gate" };
		d->chavePt = { L"Gate" };
		d->chaveEs = { L"Portal" };
		d->chaveVi = { L"Cổng" };
		// CGate::Load (Gate.cpp:67) writes m_This[number]... with no check: MAX_GATE 256; 255 is the "no gate"
		// of m_This (BYTE -1), which IsGate refuses.
		d->chaveMin = 0;
		d->chaveMax = 254;
		d->chaveTexto = [](int k, int) { return Dec(k); };
		d->chaveLivre = [dp](int) { return Livre(dp, 1, 99); };
		// SECURITY FIX (2026-12-03) N18: a non-zero Target (column 6) must be a gate of this gate.txt; the GS
		// moves the player to m_TargetGate with no check (a missing gate sends him to map/coordinates 0).
		d->validaExtra = [](const Doc& doc, std::vector<std::wstring>& erros) {
			if (!doc.s || !doc.s->carregado)
				return;
			for (int k : doc.linhas)
			{
				if (!doc.s->Tem(k))
					continue;
				const long long alvo = _atoi64(doc.s->Le(k, 6).c_str());
				if (alvo != 0 && (alvo < INT_MIN || alvo > INT_MAX || !doc.s->Tem((int)alvo)))
					erros.push_back(Tf(L"[%s] Target: gate %lld does not exist in %s (use 0 for no target or create the gate)",
						L"[%s] Destino: o gate %lld não existe em %s (use 0 para sem destino ou crie o gate)",
						L"[%s] Destino: el portal %lld no existe en %s (use 0 para sin destino o cree el portal)",
						L"[%s] Đích: cổng %lld không tồn tại trong %s (dùng 0 nếu không có đích hoặc tạo cổng)",
						Dec(k).c_str(), alvo, doc.s->nome.c_str()));
			}
		};
		d->cols = {
			Col(L"Flag", L"Flag", L"Flag", L"Cờ", 0, 0, 50),
			Col(L"Map", L"Mapa", L"Mapa", L"Bản đồ", 1, 0, 56),
			Col(L"X", L"X", L"X", L"X", 2, 0, 50),
			Col(L"Y", L"Y", L"Y", L"Y", 3, 0, 50),
			Col(L"X2", L"X2", L"X2", L"X2", 4, 0, 50),
			Col(L"Y2", L"Y2", L"Y2", L"Y2", 5, 0, 50),
			Col(L"Target", L"Destino", L"Destino", L"Đích", 6, 0, 64),
			Col(L"Direction", L"Direção", L"Dirección", L"Hướng", 7, 0, 64),
			Col(L"Min. level", L"Nível mín.", L"Nivel mín.", L"Cấp tối thiểu", 8, 0, 72),
		};
		docs.push_back(std::move(d));
	}

	// ---- Quests (header) ----
	{
		enum { QNPC, QNS, QNC, QTIPO, QNCOND, QNREQ };
		auto d = std::make_unique<Doc>();
		d->id = L"quests";
		d->en = L"Quests"; d->pt = L"Quests"; d->es = L"Misiones"; d->vi = L"Nhiệm vụ";
		d->arqS = L"Quest(Kor).txt";
		d->arqC = L"Quest.bmd";
		padrao.push_back({ d.get(), kor + L"Quest(Kor).txt", loc + L"Quest.bmd" });
		d->fabS = [cpS](const std::wstring& p) -> std::unique_ptr<Fonte> {
			return Txt(NomeArquivo(p), { p }, true, cpS, ParserQuest, [](int, int c) -> Loc {
				switch (c)
				{
				case QTIPO: return N(2, 0, 255);
				case QNPC: return N(3, 0, 255);
				case QNS: return S(4, 31);
				}
				return Loc();
			});
		};
		d->fabC = [cpC](const std::wstring& p) -> std::unique_ptr<Fonte> {
			return Bmd(NomeArquivo(p), p, cpC, 0x248, 200, -1, false, [](int, int c) -> Loc {
				switch (c)
				{
				case QNPC: return B(0x04, 'b');
				case QNC: return S(0x05, 31);
				case QNCOND: return B(0x00, 'h', 0, 16);
				case QNREQ: return B(0x02, 'h', 0, 16);
				}
				return Loc();
			});
		};
		d->chaveEn = { L"Quest" };
		d->chavePt = { L"Quest" };
		d->chaveEs = { L"Misión" };
		d->chaveVi = { L"Nhiệm vụ" };
		d->chaveMin = 0;
		d->chaveMax = 199;		// LoadQuestInfo: QuestInfo[QuestIndex] with no check (MAX_QUEST 200, QuestInfo.h)
		d->chaveTexto = [](int k, int) { return Dec(k); };
		d->cols = {
			Col(L"NPC", L"NPC", L"NPC", L"NPC", QNPC, 0, 56),
			Col(L"Name (server)", L"Nome (servidor)", L"Nombre (servidor)", L"Tên (server)", QNS, 1, 200, true),
			Col(L"Name (client)", L"Nome (cliente)", L"Nombre (cliente)", L"Tên (client)", QNC, 2, 200, true),
			Col(L"Start type [S]", L"Tipo de início [S]", L"Tipo de inicio [S]", L"Kiểu bắt đầu [S]", QTIPO, 1, 100),
			Col(L"Conditions [C]", L"Condições [C]", L"Condiciones [C]", L"Điều kiện [C]", QNCOND, 2, 90),
			Col(L"Requirements [C]", L"Requisitos [C]", L"Requisitos [C]", L"Yêu cầu [C]", QNREQ, 2, 90),
		};
		docs.push_back(std::move(d));
	}

	// ---- Monsters (Monster.txt + client name) ----
	{
		auto d = std::make_unique<Doc>();
		Doc* dp = d.get();
		d->id = L"monstros";
		d->en = L"Monsters"; d->pt = L"Monstros"; d->es = L"Monstruos"; d->vi = L"Quái vật";
		enum { NS = 100, NC = 101 };
		d->arqS = L"Monster.txt";
		d->arqC = L"Npcname(chs).txt";
		d->extC = L"*.txt";
		padrao.push_back({ d.get(), sv.empty() ? L"" : sv + L"\\Monster.txt", loc + L"Npcname(chs).txt" });
		d->fabS = [cpS](const std::wstring& p) -> std::unique_ptr<Fonte> {
			auto f = Txt(NomeArquivo(p), { p }, true, cpS, Plano(28, true, false), [](int, int c) -> Loc {
				if (c == NS)
					return S(2, 19);
				// MONSTER_ATTRIBUTE (MonsterAttr.h): int fields, except m_Resistance[4] (BYTE, columns 24..27).
				if (c >= 24 && c <= 27)
					return N(c, 0, 255);
				if (c >= 1 && c <= 27 && c != 2)
					return N(c, 0, kZenMax);
				return Loc();
			});
			FonteTxt* fp = f.get();
			f->poeChave = PoeChave0;
			// SECURITY FIX (2026-12-03) N34: LoadAttr (MonsterAttr.cpp) shows "Monster attribute max over" and stops
			// as soon as it reads entry 255 (n > MAX_MONSTERATTRIBUTE-1): 254 entries at most.
			f->maxPorArquivo = 254;
			f->modeloPara = [fp](int) { auto k = fp->Chaves(); return k.empty() ? -1 : k.back(); };
			return f;
		};
		d->fabC = [cpC](const std::wstring& p) -> std::unique_ptr<Fonte> {
			auto f = Txt(NomeArquivo(p), { p }, false, cpC, Plano(3, true, false), [](int, int c) -> Loc {
				return c == NC ? S(2, 31) : Loc();
			});
			FonteTxt* fp = f.get();
			f->poeChave = PoeChave0;
			f->maxPorArquivo = 256;
			f->modeloPara = [fp](int) { auto k = fp->Chaves(); return k.empty() ? -1 : k.back(); };
			return f;
		};
		d->chaveEn = { L"Index" };
		d->chavePt = { L"Índice" };
		d->chaveEs = { L"Índice" };
		d->chaveVi = { L"Chỉ số" };
		d->chaveTexto = [](int k, int) { return Dec(k); };
		d->chaveMin = 0;
		d->chaveMax = 255;		// Npcname: Type is BYTE and the client has 256 at most (MAX_MONSTER)
		d->chaveLivre = [dp](int) { return Livre(dp, 0, 255); };
		d->cols = {
			Col(L"Name (server)", L"Nome (servidor)", L"Nombre (servidor)", L"Tên (server)", NS, 1, 150, true),
			Col(L"Name (client)", L"Nome (cliente)", L"Nombre (cliente)", L"Tên (client)", NC, 2, 150, true),
		};
		// en, pt, es, vi.
		static const wchar_t* at[28][4] = {
			{}, { L"Rate", L"Taxa", L"Tasa", L"Tỉ lệ" }, {}, { L"Level", L"Nível", L"Nivel", L"Cấp" }, { L"HP", L"HP", L"HP", L"HP" }, { L"MP", L"MP", L"MP", L"MP" },
			{ L"Dmg min", L"Dano mín", L"Daño mín", L"ST min" }, { L"Dmg max", L"Dano máx", L"Daño máx", L"ST max" },
			{ L"Defense", L"Defesa", L"Defensa", L"Phòng thủ" }, { L"Magic def.", L"Def. mágica", L"Def. mágica", L"Thủ phép" },
			{ L"Attack rate", L"Taxa de ataque", L"Tasa de ataque", L"Tỉ lệ tấn công" }, { L"Block", L"Bloqueio", L"Bloqueo", L"Chặn" },
			{ L"Move range", L"Alcance mov.", L"Alcance mov.", L"Phạm vi di chuyển" },
			{ L"Attack type", L"Tipo de ataque", L"Tipo de ataque", L"Kiểu tấn công" }, { L"Attack range", L"Alcance ataque", L"Alcance ataque", L"Tầm tấn công" },
			{ L"View range", L"Visão", L"Visión", L"Tầm nhìn" },
			{ L"Move speed", L"Vel. mov.", L"Vel. mov.", L"Tốc độ di chuyển" }, { L"Attack speed", L"Vel. ataque", L"Vel. ataque", L"Tốc độ tấn công" },
			{ L"Regen time", L"Renascer", L"Reaparición", L"Thời gian hồi sinh" },
			{ L"Attribute", L"Atributo", L"Atributo", L"Thuộc tính" }, { L"Item rate", L"Taxa item", L"Tasa objeto", L"Tỉ lệ vật phẩm" },
			{ L"Zen rate", L"Taxa zen", L"Tasa zen", L"Tỉ lệ zen" },
			{ L"Max item lv", L"Nível máx. item", L"Nivel máx. objeto", L"Cấp vật phẩm tối đa" }, { L"Skill", L"Skill", L"Habilidad", L"Kỹ năng" },
			{ L"Res. ice", L"Res. gelo", L"Res. hielo", L"Kháng băng" },
			{ L"Res. poison", L"Res. veneno", L"Res. veneno", L"Kháng độc" }, { L"Res. lightning", L"Res. raio", L"Res. rayo", L"Kháng sét" },
			{ L"Res. fire", L"Res. fogo", L"Res. fuego", L"Kháng lửa" },
		};
		for (int c = 1; c < 28; ++c)
			if (c != 2)
				d->cols.push_back(Col(at[c][0], at[c][1], at[c][2], at[c][3], c, 1, 64));
		docs.push_back(std::move(d));
	}

	// ---- Client texts (Text.bmd) ----
	{
		auto d = std::make_unique<Doc>();
		d->id = L"textos";
		d->en = L"Client texts"; d->pt = L"Textos do cliente"; d->es = L"Textos del cliente"; d->vi = L"Chữ của client";
		d->arqC = L"Text.bmd";
		padrao.push_back({ d.get(), L"", loc + L"Text.bmd" });
		d->fabC = [cpC](const std::wstring& p) -> std::unique_ptr<Fonte> {
			return Bmd(NomeArquivo(p), p, cpC, 300, 1000, -1, true, [](int, int c) -> Loc { return c == 0 ? S(0, 299) : Loc(); });
		};
		d->chaveEn = { L"Index" };
		d->chavePt = { L"Índice" };
		d->chaveEs = { L"Índice" };
		d->chaveVi = { L"Chỉ số" };
		d->chaveTexto = [](int k, int) { return Dec(k); };
		d->texto = true;
		d->campoTexto = 0;
		d->cols = { Col(L"Text", L"Texto", L"Texto", L"Chữ", 0, 2, 700) };
		docs.push_back(std::move(d));
	}

	// ---- Dialogs (Dialog.bmd) ----
	{
		auto d = std::make_unique<Doc>();
		d->id = L"dialogos";
		d->en = L"NPC dialogs"; d->pt = L"Diálogos de NPC"; d->es = L"Diálogos de NPC"; d->vi = L"Hội thoại NPC";
		d->arqC = L"Dialog.bmd";
		padrao.push_back({ d.get(), L"", loc + L"Dialog.bmd" });
		d->fabC = [cpC](const std::wstring& p) -> std::unique_ptr<Fonte> {
			return Bmd(NomeArquivo(p), p, cpC, 0x400, 200, -1, true, [](int, int c) -> Loc {
			if (c == 0)
				return S(0, 299);
			if (c == 1)
				return B(0x12C, 'i', 0, 10);
			if (c >= 2 && c <= 11)
				return S(0x180 + (c - 2) * 64, 63);
			if (c >= 12 && c <= 21)
				return B(0x130 + (c - 12) * 4, 'i');
			if (c >= 22 && c <= 31)
				return B(0x158 + (c - 22) * 4, 'i');
			return Loc();
		});
		};
		d->chaveEn = { L"Dialog" };
		d->chavePt = { L"Diálogo" };
		d->chaveEs = { L"Diálogo" };
		d->chaveVi = { L"Hội thoại" };
		d->chaveTexto = [](int k, int) { return Dec(k); };
		d->texto = true;
		d->campoTexto = 0;
		d->cols = { Col(L"Text", L"Texto", L"Texto", L"Chữ", 0, 2, 420), Col(L"Answers", L"Respostas", L"Respuestas", L"Trả lời", 1, 2, 70) };
		for (int i = 0; i < 10; ++i)
		{
			const std::wstring n = std::to_wstring(i + 1);
			d->cols.push_back(Col((L"Answer " + n).c_str(), (L"Resposta " + n).c_str(), (L"Respuesta " + n).c_str(), (L"Trả lời " + n).c_str(), 2 + i, 2, 160));
		}
		for (int i = 0; i < 10; ++i)
		{
			const std::wstring n = std::to_wstring(i + 1);
			d->cols.push_back(Col((L"Link " + n).c_str(), (L"Ligação " + n).c_str(), (L"Enlace " + n).c_str(), (L"Liên kết " + n).c_str(), 12 + i, 2, 64));
		}
		for (int i = 0; i < 10; ++i)
		{
			const std::wstring n = std::to_wstring(i + 1);
			d->cols.push_back(Col((L"Return " + n).c_str(), (L"Retorno " + n).c_str(), (L"Retorno " + n).c_str(), (L"Trả về " + n).c_str(), 22 + i, 2, 64));
		}
		docs.push_back(std::move(d));
	}

	// ---- Filters (Filter.bmd and FilterName.bmd) ----
	{
		for (int q = 0; q < 2; ++q)
		{
			auto d = std::make_unique<Doc>();
			d->id = q ? L"filtronome" : L"filtro";
			if (q)
			{
				d->en = L"Name filter"; d->pt = L"Filtro de nomes"; d->es = L"Filtro de nombres"; d->vi = L"Lọc tên";
			}
			else
			{
				d->en = L"Chat filter"; d->pt = L"Filtro do chat"; d->es = L"Filtro del chat"; d->vi = L"Lọc chat";
			}
			d->arqC = q ? L"FilterName.bmd" : L"Filter.bmd";
			padrao.push_back({ d.get(), L"", loc + d->arqC });
			d->fabC = [cpC, q](const std::wstring& p) -> std::unique_ptr<Fonte> {
				auto f = Bmd(NomeArquivo(p), p, cpC, 20, 1000, q ? 0x2BC1 : 0x3E7D, true,
					[](int, int c) -> Loc { return c == 0 ? S(0, 19) : Loc(); });
				// An empty word in the middle cuts the list in the client: Valida refuses it (it is not removed
				// silently, so the indices the user sees do not shift).
				f->paraNoVazio = true;
				return f;
			};
			d->chaveEn = { L"Index" };
			d->chavePt = { L"Índice" };
			d->chaveEs = { L"Índice" };
			d->chaveVi = { L"Chỉ số" };
			d->chaveTexto = [](int k, int) { return Dec(k); };
			d->texto = true;
			d->campoTexto = 0;
			d->cols = { Col(L"Word", L"Palavra", L"Palabra", L"Từ", 0, 2, 300) };
			docs.push_back(std::move(d));
		}
	}

	// ---- Server messages (message_kor.wtf) ----
	{
		auto d = std::make_unique<Doc>();
		Doc* dp = d.get();
		d->id = L"mensagens";
		d->en = L"Server messages"; d->pt = L"Mensagens do servidor"; d->es = L"Mensajes del servidor"; d->vi = L"Tin nhắn server";
		d->arqS = L"message_kor.wtf";
		d->extS = L"*.wtf";
		padrao.push_back({ d.get(), sv.empty() ? L"" : sv + L"\\message_kor.wtf", L"" });
		d->fabS = [cpS](const std::wstring& p) -> std::unique_ptr<Fonte> {
			auto f = std::make_unique<FonteWtf>();
			f->nome = NomeArquivo(p);
			f->caminhos = { p };
			f->cp = cpS;
			f->Carrega();
			return f;
		};
		d->chaveEn = { L"Number" };
		d->chavePt = { L"Número" };
		d->chaveEs = { L"Número" };
		d->chaveVi = { L"Số" };
		d->chaveTexto = [](int k, int) { return Dec(k); };
		d->chaveLivre = [dp](int) { int m = 0; for (int k : dp->linhas) m = std::max(m, k + 1); return m <= 32767 ? m : -1; };
		d->texto = true;
		d->campoTexto = 0;
		d->cols = { Col(L"Text", L"Texto", L"Texto", L"Chữ", 0, 1, 700) };
		docs.push_back(std::move(d));
	}

	// ---- commonloc.cfg ----
	{
		auto d = std::make_unique<Doc>();
		d->id = L"commonloc";
		d->en = L"commonloc.cfg"; d->pt = L"commonloc.cfg"; d->es = L"commonloc.cfg"; d->vi = L"commonloc.cfg";
		d->arqS = L"commonloc.cfg";
		d->extS = L"*.cfg";
		padrao.push_back({ d.get(), kor + L"commonloc.cfg", L"" });
		d->fabS = [cpS](const std::wstring& p) -> std::unique_ptr<Fonte> {
		auto f = std::make_unique<FonteIni>();
		f->nome = NomeArquivo(p);
		f->caminhos = { p };
		f->cp = cpS;
		f->confere = [](int k, int, const std::string& v, std::wstring& erro) {
			if (k == 0)
			{
				const bool ok = v.size() == 7 && isdigit((unsigned char)v[0]) && v[1] == '.' && isdigit((unsigned char)v[2]) && isdigit((unsigned char)v[3])
					&& v[4] == '.' && isdigit((unsigned char)v[5]) && isdigit((unsigned char)v[6]);
				if (!ok)
					erro = Tr(L"ClientExeVersion must be N.NN.NN (the GS takes 1 digit, 2 and 2: Gamemain.cpp:1266-1275)",
						L"ClientExeVersion tem de ser N.NN.NN (o GS pega 1 dígito, 2 e 2: Gamemain.cpp:1266-1275)",
						L"ClientExeVersion debe ser N.NN.NN (el GS toma 1 dígito, 2 y 2: Gamemain.cpp:1266-1275)",
						L"ClientExeVersion phải là N.NN.NN (GS lấy 1 chữ số, 2 và 2: Gamemain.cpp:1266-1275)");
				return ok;
			}
			if (k == 1 && v.size() != 16)
			{
				erro = Tr(L"ClientExeSerial must have 16 characters (the main.exe serial)", L"ClientExeSerial tem de ter 16 caracteres (o serial do main.exe)",
					L"ClientExeSerial debe tener 16 caracteres (el serial del main.exe)", L"ClientExeSerial phải có 16 ký tự (serial của main.exe)");
				return false;
			}
			return true;
		};
		f->Carrega();
		return f;
		};
		d->chaveEn = { L"Section", L"Key" };
		d->chavePt = { L"Seção", L"Chave" };
		d->chaveEs = { L"Sección", L"Clave" };
		d->chaveVi = { L"Mục", L"Khóa" };
		d->chaveTexto = [](int k, int i) {
			if (k < 0 || k >= (int)ARRAYSIZE(kCommonloc))
				return std::wstring();
			return DeCp(i == 0 ? kCommonloc[k].secao : kCommonloc[k].chave, CP_ACP);
		};
		d->extraEn = L"What it is";
		d->extraPt = L"O que é";
		d->extraEs = L"Qué es";
		d->extraVi = L"Là gì";
		d->extra = [](int k) -> std::wstring {
			switch (k)
			{
			case 0: return ZuiTr(L"Must match the main.exe version (else the client is refused at login)", L"Tem de bater com a versão do main.exe (senão o cliente é recusado no login)", L"Debe coincidir con la versión del main.exe (si no, el cliente es rechazado al entrar)", L"Phải khớp phiên bản main.exe (nếu không client bị từ chối khi đăng nhập)");
			case 1: return ZuiTr(L"Must match the main.exe serial (16 characters)", L"Tem de bater com o serial do main.exe (16 caracteres)", L"Debe coincidir con el serial del main.exe (16 caracteres)", L"Phải khớp serial của main.exe (16 ký tự)");
			case 2: return ZuiTr(L"Seconds a dropped item stays reserved to the killer", L"Segundos que o item no chão fica reservado para quem matou", L"Segundos que el objeto en el suelo queda reservado para quien mató", L"Số giây vật phẩm rơi được giữ cho người hạ quái");
			case 3: return ZuiTr(L"ConnectServer address", L"Endereço do ConnectServer", L"Dirección del ConnectServer", L"Địa chỉ ConnectServer");
			case 4: return ZuiTr(L"ConnectServer UDP port", L"Porta UDP do ConnectServer", L"Puerto UDP del ConnectServer", L"Cổng UDP của ConnectServer");
			}
			return L"";
		};
		d->cols = { Col(L"Value", L"Valor", L"Valor", L"Giá trị", 0, 1, 220) };
		docs.push_back(std::move(d));
	}

	// ---- Shops and event bags ----
	{
		for (int q = 0; q < 2; ++q)
		{
			auto d = std::make_unique<Doc>();
			Doc* dp = d.get();
			const int K = q ? 6 : 7;
			d->varios = true;
			d->padraoVarios = q ? L"eventitembag*.txt" : L"shop*.txt";
			d->arqS = d->padraoVarios;
			d->id = q ? L"bolsas" : L"lojas";
			if (q)
			{
				d->en = L"Event bags"; d->pt = L"Bolsas de evento"; d->es = L"Bolsas de evento"; d->vi = L"Túi sự kiện";
			}
			else
			{
				d->en = L"Shops"; d->pt = L"Lojas"; d->es = L"Tiendas"; d->vi = L"Cửa hàng";
			}
			// The GS reads up to the end of the file (GetToken only returns END at EOF; the "end" is a NAME that it
			// skips), so the lines after the "end" count too: Plano without stopping at end.
			d->fabS = [cpS, q, K](const std::wstring& p) -> std::unique_ptr<Fonte> {
				auto f = Txt(NomeArquivo(p), { p }, true, cpS, Plano(K, false, true), [q](int, int c) -> Loc {
					static const long long mxL[7] = { 15, 31, 15, 255, 1, 1, 7 };
					static const long long mxB[6] = { 15, 31, 15, 1, 1, 7 };
					if (c < 0 || c >= (q ? 6 : 7))
						return Loc();
					return N(c, 0, q ? mxB[c] : mxL[c]);
				}, true);
				f->maxPorArquivo = q ? 100 : 120;
				f->linhaVazia = q ? "0\t0\t0\t0\t0\t0" : "0\t0\t0\t0\t0\t0\t0";
				return f;
			};
			if (!sv.empty())
				for (const std::wstring& a : ArquivosDaPasta(sv, d->padraoVarios))
				{
					auto f = d->fabS(a);
					if (f->carregado)
						d->PoeArquivo(std::move(f));
				}
			if (d->Arquivos() > 0)
				d->EscolheArquivo(0);
			d->chaveEn = { L"#" };
			d->chavePt = { L"#" };
			d->chaveEs = { L"#" };
			d->chaveVi = { L"#" };
			d->chaveTexto = [dp](int k, int) {
				for (size_t i = 0; i < dp->linhas.size(); ++i)
					if (dp->linhas[i] == k)
						return Dec((int)i + 1);
				return std::wstring();
			};
			d->chaveLivre = [dp](int) { return dp->proxNova++; };
			d->extraEn = L"Item";
			d->extraPt = L"Item";
			d->extraEs = L"Objeto";
			d->extraVi = L"Vật phẩm";
			d->extra = [dp](int k) -> std::wstring {
				if (!g_catalogo || !dp->s || !dp->s->Tem(k))
					return L"";
				const long long g = _atoi64(dp->s->Le(k, 0).c_str()), x = _atoi64(dp->s->Le(k, 1).c_str());
				return g_catalogo((int)(g * 32 + x));
			};
			d->cols = {
				Col(L"Group", L"Grupo", L"Grupo", L"Nhóm", 0, 1, 56),
				Col(L"Index", L"Índice", L"Índice", L"Chỉ số", 1, 1, 56),
				Col(L"Level", L"Nível", L"Nivel", L"Cấp", 2, 1, 52),
			};
			if (!q)
				d->cols.push_back(Col(L"Durability", L"Durab.", L"Durab.", L"Độ bền", 3, 1, 60));
			const int b = q ? 3 : 4;
			d->cols.push_back(Col(L"Skill", L"Skill", L"Skill", L"Kỹ năng", b, 1, 50));
			d->cols.push_back(Col(L"Luck", L"Sorte", L"Suerte", L"May mắn", b + 1, 1, 50));
			d->cols.push_back(Col(L"Option", L"Opção", L"Opción", L"Tùy chọn", b + 2, 1, 56));
			docs.push_back(std::move(d));
		}
	}

	// Opens the default files of the folders (what does not exist leaves the side open and the error, so the
	// screen can say "not found"; the screen swaps any of them using Open).
	for (const Padrao& p : padrao)
	{
		if (!sv.empty() && !p.s.empty() && p.d->fabS)
			p.d->s = p.d->fabS(p.s);
		if (!cl.empty() && !p.c.empty() && p.d->fabC)
			p.d->c = p.d->fabC(p.c);
	}
	for (auto& d : docs)
	{
		if (d->extS.empty() && d->fabS)
			d->extS = L"*.txt";
		if (d->extC.empty() && d->fabC)
			d->extC = L"*.bmd";
	}

	// Catalog of item names (shops and bags).
	Doc* itens = docs.empty() ? nullptr : docs[0].get();
	DefineCatalogo([itens](int t) -> std::wstring {
		if (!itens)
			return L"";
		for (int col = 0; col < itens->Colunas(); ++col)
			if (itens->cols[(size_t)col].nome && itens->TemS(t) && itens->cols[(size_t)col].lado == 1)
				return itens->ValorLado(t, col, false);
		for (int col = 0; col < itens->Colunas(); ++col)
			if (itens->cols[(size_t)col].nome && itens->TemC(t) && itens->cols[(size_t)col].lado == 2)
				return itens->ValorLado(t, col, true);
		return L"";
	});

	// SECURITY FIX (2026-12-03) N34: a shop item that does not exist in item(Kor).txt was only marked on the grid
	// (PosicoesLoja -2) and could be saved; the GS cannot place it. Now it blocks the save (only when the
	// server item(Kor).txt is loaded; only the shop files with edits are checked).
	for (auto& d : docs)
		if (d->id == L"lojas")
			d->validaExtra = [itens](const Doc& doc, std::vector<std::wstring>& erros) {
				if (!itens || !itens->s || !itens->s->carregado)
					return;
				for (int i = 0; i < doc.Arquivos(); ++i)
				{
					const Fonte* f = doc.ArquivoFonte(i);
					if (!f || !f->carregado || !f->Mudou())
						continue;
					const std::vector<int> ks = f->ChavesEmOrdem();
					for (size_t n = 0; n < ks.size(); ++n)
					{
						const long long g = _atoi64(f->Le(ks[n], 0).c_str()), x = _atoi64(f->Le(ks[n], 1).c_str());
						if (g < 0 || g > 15 || x < 0 || x > 31 || !itens->TemS((int)(g * 32 + x)))
							erros.push_back(Tf(L"[%s #%d] item %lld/%lld does not exist in item(Kor).txt: the GameServer cannot put it in the shop",
								L"[%s #%d] o item %lld/%lld não existe no item(Kor).txt: o GameServer não consegue colocá-lo na loja",
								L"[%s #%d] el objeto %lld/%lld no existe en item(Kor).txt: el GameServer no puede ponerlo en la tienda",
								L"[%s #%d] vật phẩm %lld/%lld không có trong item(Kor).txt: GameServer không thể đặt vào cửa hàng",
								f->nome.c_str(), (int)n + 1, g, x));
					}
				}
			};

	for (auto& d : docs)
		d->Monta();
	return docs;
}


} // namespace dados
