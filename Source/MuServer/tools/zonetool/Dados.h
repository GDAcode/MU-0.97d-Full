// Dados.h: the data files that ZoneTool edits, without a window. Where each format comes from is at the
// top of Dados.cpp (file:function of the 0.97d client source and of the GS in this repository).
//
// Model: each screen is a Doc, which joins up to two sides (Fonte): the server one (GS txt) and the
// client one (.bmd or client txt). A table row is a key (group*32+index, skill number,
// gate number...); a column is a logical field, and each side says whether it has it and where it is (Local).
// Values travel as bytes in the encoding of the file; the screen converts them with the code page of the side.
//
// Round-trip rule: nothing is regenerated. The txt keeps the bytes of the file and only swaps the bytes of the
// tokens that changed (or removes / adds the whole line of a deleted / new entry); the .bmd keeps the whole
// file and only re-encrypts the records that changed, and the checksum is rebuilt only if something changed.

#pragma once

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <climits>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace dados {

// ---- Encoding ----
std::wstring DeCp(const std::string& s, UINT cp);
// false: some character does not exist in the code page (nothing is replaced by '?').
bool ParaCp(const std::wstring& w, UINT cp, std::string& saida);

// ---- Where a field sits on a side ----
struct Loc
{
	int pos = -1;			// txt: index of the token in the entry; bmd: offset in the record; -1: the side does not have it
	char tipo = 'n';		// 'n' number, 's' text
	char larg = 0;			// bmd: 'b' BYTE, 'w' WORD, 'h' short, 'i' int, 's' text
	int bytes = 0;			// text: useful bytes (without the NUL)
	long long min = 0, max = 0;
	bool existe() const { return pos >= 0; }
};

// ---- One side ----
class Fonte
{
public:
	virtual ~Fonte() {}
	std::wstring nome;			// for the screen and the log: "item(Kor).txt"
	std::vector<std::wstring> caminhos;
	bool servidor = true;		// server file (restart the GS) or client file (distribute)
	UINT cp = 949;
	bool carregado = false;
	std::wstring erro;			// why it did not load

	virtual bool Carrega() = 0;
	virtual std::vector<int> Chaves() const = 0;			// the entries that exist
	// The entries in file order (shops: the order in which the GS puts them on the grid).
	virtual std::vector<int> ChavesEmOrdem() const { return Chaves(); }
	virtual bool Tem(int chave) const = 0;
	virtual Loc Local(int chave, int campo) const = 0;
	virtual std::string Le(int chave, int campo) const = 0;	// number in decimal, text in bytes
	virtual bool MudouCampo(int chave, int campo) const = 0;
	virtual void Poe(int chave, int campo, const std::string& v) = 0;
	// New entry copying the template (-1: empty). false with the error in text.
	virtual bool Cria(int chave, int modelo, std::wstring& erro) = 0;
	virtual void Apaga(int chave) = 0;
	// Snapshot of an entry for undo ("" = does not exist) and the return to it.
	virtual std::string Foto(int chave) const = 0;
	virtual void Volta(int chave, const std::string& foto) = 0;
	// Swaps the end-of-line comment of two entries (txt; the others do not have one).
	virtual void TrocaCauda(int a, int b) { (void)a; (void)b; }
	virtual bool Mudou() const = 0;
	// The bytes that file i would have if it were written now.
	virtual std::vector<std::string> Monta() const = 0;
	// File limits (number of entries); error messages.
	virtual void Valida(std::vector<std::wstring>& erros) const { (void)erros; }
	// After writing: the current state becomes the original.
	virtual void Gravado() = 0;
	// Forces "changed" on all files (round-trip test).
	bool forcar = false;
	// File i existed when it was loaded (shops / bags: a list file that does not exist is not created).
	virtual bool Existia(size_t i) const { (void)i; return true; }
	// Goes up at each write (Grava / GravaComo): the undo snapshots taken before it no longer apply
	// (Gravado() rereads the entries and their indices change).
	unsigned geracao = 0;
};

// ---- One screen ----
struct ColDef
{
	std::wstring en, pt, es, vi;
	int campo;
	int lado;				// 0 both (common), 1 server only, 2 client only
	int largura;			// column width in px
	bool nome = false;		// name column: it is not part of copy server <-> client
};

enum EstadoCel { E_NORMAL, E_MUDOU, E_DIF, E_SO_S, E_SO_C, E_NA };

class Doc
{
public:
	std::wstring id;
	std::wstring en, pt, es, vi;			// name in the sidebar
	std::unique_ptr<Fonte> s, c;
	std::vector<ColDef> cols;
	std::vector<std::wstring> chaveEn, chavePt, chaveEs, chaveVi;	// titles of the key columns
	std::function<std::wstring(int chave, int i)> chaveTexto;
	// Keys the GS (and the client) accept: the arrays indexed by the key (gate.txt: MAX_GATE...).
	// Duplicate refuses a key outside, and Valida does not let a file with one be written.
	long long chaveMin = LLONG_MIN, chaveMax = LLONG_MAX;
	std::function<int(int chave)> grupo;		// filter (items: 0..15; shops: the file); null = no filter
	std::function<int(int modelo)> chaveLivre;	// key to duplicate (-1: cannot)
	std::function<std::wstring(int chave)> extra;	// text of the derived column (name of the shop item), optional
	std::wstring extraEn, extraPt, extraEs, extraVi;
	// SECURITY FIX (2026-12-03) N18/N34: checks of the whole table that Valida runs after the field limits
	// (gates: the target gate exists; shops: the item exists in item(Kor).txt). Optional.
	std::function<void(const Doc& d, std::vector<std::wstring>& erros)> validaExtra;
	bool texto = false;						// texts screen (large editor in the panel)
	int campoTexto = -1;

	std::vector<int> linhas;				// the keys, in order
	void Monta();

	// ---- Files: each side is opened one by one ----
	// fabS / fabC: read the file at the path with the format of the side (null: the screen does not have that side). The
	// returned source has carregado = false and the reason in erro if the file is not usable.
	std::function<std::unique_ptr<Fonte>(const std::wstring& caminho)> fabS, fabC;
	std::wstring arqS, arqC;				// default file name ("item(Kor).txt")
	std::wstring extS, extC;				// dialog filter ("*.txt", "*.bmd")
	// Shops and bags: the server side is a list of files, one open at a time (s is the current one);
	// each file keeps its own edits and undo.
	bool varios = false;
	std::wstring padraoVarios;				// mask of the files in the folder ("shop*.txt")
	int Arquivos() const { return (int)lista.size(); }
	int ArquivoAtual() const { return atual; }
	Fonte* ArquivoFonte(int i) const;
	void EscolheArquivo(int i);
	// Puts the file in the list (or replaces the one with the same path, if it has no edits) and returns the index.
	int PoeArquivo(std::unique_ptr<Fonte> f);
	void TiraArquivo(int i);
	// Opens the file on a side. false (with the reason): what was open stays.
	bool Abre(bool cliente, const std::wstring& caminho, std::wstring& erro);
	void Fecha(bool cliente);
	// All the loaded sources (both sides and the files of the list).
	std::vector<Fonte*> Todas() const;
	// New key that does not collide (shops and bags: the key is only the identity of the row).
	int proxNova = 1 << 20;

	// Shops and bags: inserts the item (group, index; the rest zero) after row 'depois' (-1: at the
	// end). nova: the key created.
	bool Insere(int depois, int g, int indice, int& nova, std::wstring& erro);
	// Swaps the contents of two rows (move up / down in file order).
	bool Troca(int a, int b, std::wstring& erro);

	int Colunas() const { return (int)cols.size(); }
	bool TemS(int k) const { return s && s->carregado && s->Tem(k); }
	bool TemC(int k) const { return c && c->carregado && c->Tem(k); }
	Loc LocS(int k, int col) const;
	Loc LocC(int k, int col) const;
	std::wstring Valor(int k, int col) const;		// what the cell shows
	std::wstring ValorLado(int k, int col, bool cliente) const;
	EstadoCel Estado(int k, int col) const;
	bool Editavel(int k, int col) const;
	bool Diferente(int k) const;				// the row has a difference between the sides
	// Edits the cell (both sides if the column is common). false with the error.
	bool Define(int k, int col, const std::wstring& v, std::wstring& erro);
	bool DefineLado(int k, int col, bool cliente, const std::wstring& v, std::wstring& erro);
	// Copies the common fields from one side to the other (creates the entry if missing). nomes: the name too.
	bool Copia(int k, bool paraCliente, bool nomes, std::wstring& erro);
	bool Duplica(int modelo, int nova, std::wstring& erro);
	void Apaga(int k);
	bool Mudou() const;
	bool MudouLinha(int k) const;
	// Undo: snapshot before touching the key.
	void Guarda(int k);
	// Undo does not cross a write: what was saved before it is discarded (the snapshots point to the
	// entries as they were before the write).
	bool Desfaz();
	size_t Desfazeres() const;
	// Checks the limits of all the changed entries and of the file. Empty: it can be written.
	std::vector<std::wstring> Valida() const;
	// Row copy (Ctrl+C / Ctrl+V): the values of all the editable columns.
	std::vector<std::wstring> CopiaLinha(int k) const;
	bool ColaLinha(int k, const std::vector<std::wstring>& v, std::wstring& erro);

	// The steps kept between Agrupa(true) and Agrupa(false) are undone together.
	void Agrupa(bool inicio);

private:
	// fs / fc: the snapshots; ps / pc and gs / gc: the source and its write generation when they were taken.
	struct Passo { int chave; std::string fs, fc; int grupo = 0; const Fonte* ps = nullptr; const Fonte* pc = nullptr; unsigned gs = 0, gc = 0; };
	std::vector<Passo> pilha;
	bool Valido(const Passo& p) const;
	int grupoAtual = 0, proxGrupo = 1;
	struct Arquivo { std::unique_ptr<Fonte> f; std::vector<Passo> pilha; };
	std::vector<Arquivo> lista;				// varios: f is null in the current one (which is in s)
	int atual = -1;
	bool Aplica(Fonte* f, int k, int campo, const Loc& l, const std::wstring& v, std::wstring& erro);
};

// The screens, in sidebar order. servidor: the GS Data folder (the one with lang\kor); cliente:
// the Client\Data folder. cpCliente / cpServidor: code page of the texts of each side (only the display and the
// edited text; the bytes that were not edited stay as they are).
std::vector<std::unique_ptr<Doc>> CriaDocs(const std::wstring& servidor, const std::wstring& cliente, UINT cpCliente, UINT cpServidor = 949);

// Item name (group*32+index) from the loaded item(Kor).txt (for shops and bags).
void DefineCatalogo(std::function<std::wstring(int)> nome);

// Writes the changed files of a side: a copy of the previous one in backup (folder), then the new one.
// gravados: the paths written.
bool Grava(Fonte& f, const std::wstring& pastaBackup, std::vector<std::wstring>& gravados, std::wstring& erro);
// Writes the side (one file) to another path, which becomes its own. If the destination exists, it goes to
// backup first.
bool GravaComo(Fonte& f, const std::wstring& caminho, const std::wstring& pastaBackup, std::wstring& erro);

// The files in the folder that match the mask ("shop*.txt"), ordered by the number in the name.
std::vector<std::wstring> ArquivosDaPasta(const std::wstring& pasta, const std::wstring& mascara);
std::wstring NomeDoArquivo(const std::wstring& caminho);

// Shops: where the GS puts each row on the 8x15 grid (CShop::InsertItem, Shop.cpp): in file order,
// the first free corner from top to bottom and from left to right where the item fits.
// tamanho(tipo, w, h): false if the item does not exist in item(Kor).txt. Returns, for each row of d.linhas,
// the cell (y*8+x), -1 if it did not fit (the GS warns and does not place it) or -2 if the item does not exist.
std::vector<int> PosicoesLoja(const Doc& d, const std::function<bool(int tipo, int& w, int& h)>& tamanho);
// What the GS source says about each shop / bag file (NPC that uses the shop, event of the bag).
// nomeMonstro: name from the loaded Monster.txt ("" if there is none).
std::wstring InfoArquivo(const std::wstring& docId, const std::wstring& nomeArquivo, const std::function<std::wstring(int)>& nomeMonstro);

// What each side has for the round trip: compares Monta() with the file on disk.
bool IdaEVolta(const Fonte& f, std::vector<std::wstring>& relatorio);

} // namespace dados
