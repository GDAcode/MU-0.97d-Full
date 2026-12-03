// Teste.cpp: see Teste.h.

#include "Teste.h"

#include "Dados.h"

#include <shellapi.h>

#include <cstdio>
#include <vector>

namespace teste {

namespace {

std::wstring Pasta()
{
	wchar_t b[MAX_PATH * 2];
	GetModuleFileNameW(nullptr, b, ARRAYSIZE(b));
	std::wstring s = b;
	return s.substr(0, s.find_last_of(L'\\'));
}

std::wstring Agora()
{
	SYSTEMTIME t;
	GetLocalTime(&t);
	wchar_t b[64];
	swprintf_s(b, L"%04d%02d%02d-%02d%02d%02d-%03d", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond, t.wMilliseconds);
	return b;
}

// Backup folder of one run (like ZoneTool.cpp PastaBackupNova): with -2, -3... if it already exists.
std::wstring PastaBackup(const std::wstring& sufixo)
{
	CreateDirectoryW((Pasta() + L"\\backup").c_str(), nullptr);
	const std::wstring base = Pasta() + L"\\backup\\" + Agora() + sufixo;
	std::wstring p = base;
	for (int n = 2; GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES; ++n)
		p = base + L"-" + std::to_wstring(n);
	return p;
}

bool LeTudo(const std::wstring& c, std::string& d)
{
	FILE* x = nullptr;
	if (_wfopen_s(&x, c.c_str(), L"rb") || !x)
		return false;
	d.clear();
	char buf[65536];
	size_t n;
	while ((n = fread(buf, 1, sizeof(buf), x)) > 0)
		d.append(buf, n);
	fclose(x);
	return true;
}

struct Log
{
	FILE* f = nullptr;
	explicit Log(const std::wstring& c)
	{
		_wfopen_s(&f, c.c_str(), L"wb");
	}
	~Log()
	{
		if (f)
			fclose(f);
	}
	void operator()(const std::wstring& s)
	{
		if (!f)
			return;
		const std::string u = [&] {
			std::string r;
			dados::ParaCp(s, CP_UTF8, r);
			return r;
		}();
		fwrite(u.data(), 1, u.size(), f);
		fwrite("\r\n", 1, 2, f);
		fflush(f);
	}
};

std::vector<std::wstring> Divide(const std::wstring& l, wchar_t sep)
{
	std::vector<std::wstring> r;
	size_t p = 0;
	for (;;)
	{
		const size_t q = l.find(sep, p);
		r.push_back(l.substr(p, q == std::wstring::npos ? std::wstring::npos : q - p));
		if (q == std::wstring::npos)
			break;
		p = q + 1;
	}
	return r;
}

dados::Doc* Acha(std::vector<std::unique_ptr<dados::Doc>>& docs, const std::wstring& id)
{
	for (auto& d : docs)
		if (d->id == id)
			return d.get();
	return nullptr;
}

int Coluna(const dados::Doc* d, const std::wstring& c)
{
	for (int i = 0; i < d->Colunas(); ++i)
		if (d->cols[(size_t)i].pt == c)
			return i;
	return _wtoi(c.c_str());
}

bool IdaEVolta(const std::wstring& sv, const std::wstring& cl, Log& log)
{
	auto docs = dados::CriaDocs(sv, cl, 1252);
	bool ok = true;
	log(L"== 1. montar sem editar e comparar com o disco");
	for (auto& d : docs)
	{
		for (dados::Fonte* f : { d->s.get(), d->c.get() })
			if (f && !f->carregado)
				log(L"-     " + f->nome + L": não carregado (" + f->erro + L")");
		for (dados::Fonte* f : d->Todas())
		{
			std::vector<std::wstring> rel;
			ok = dados::IdaEVolta(*f, rel) && ok;
			for (auto& r : rel)
				log(r + L"  [" + d->id + L", " + std::to_wstring(f->Chaves().size()) + L" entradas]");
			if (f->Mudou())
			{
				log(L"FALHA " + f->nome + L": Mudou() sem edição");
				ok = false;
			}
		}
	}
	log(L"== 2. gravar tudo (forçado) e comparar de novo");
	const std::wstring bk = PastaBackup(L"-idaevolta");
	for (auto& d : docs)
		for (dados::Fonte* f : d->Todas())
		{
			// Keeps the bytes before, writes, rereads from disk and compares.
			std::vector<std::wstring> antes;
			const auto m = f->Monta();
			f->forcar = true;
			std::vector<std::wstring> grav;
			std::wstring erro;
			if (!dados::Grava(*f, bk, grav, erro))
			{
				log(L"FALHA gravar " + f->nome + L": " + erro);
				ok = false;
				continue;
			}
			for (size_t i = 0; i < f->caminhos.size() && i < m.size(); ++i)
			{
				std::string dd;
				if (!LeTudo(f->caminhos[i], dd))
					continue;
				const bool igual = dd == m[i];
				ok = ok && igual;
				log((igual ? L"OK    gravado " : L"FALHA gravado ") + f->caminhos[i]);
			}
		}
	log(ok ? L"RESULTADO: OK" : L"RESULTADO: FALHA");
	return ok;
}

// Writes everything that changed, like the screen (Salva): with a validation error nothing is written. After
// writing, rereads each file from disk and compares it with what was assembled (bytes), and opens it again with
// the reader of the side (it has to load with the same entries).
bool GravaTudo(std::vector<std::unique_ptr<dados::Doc>>& docs, Log& log)
{
	bool valido = true;
	for (auto& d : docs)
		for (auto& e : d->Valida())
		{
			log(L"VALIDA " + d->id + L": " + e);
			valido = false;
		}
	if (!valido)
	{
		log(L"FALHA validação: nada foi gravado");
		return false;
	}
	bool ok = true;
	const std::wstring bk = PastaBackup(L"-script");
	for (auto& d : docs)
	{
		for (dados::Fonte* fo : d->Todas())
		{
			const auto m = fo->Monta();
			const bool mudou = fo->Mudou();
			std::vector<std::wstring> grav;
			std::wstring erro;
			if (!dados::Grava(*fo, bk, grav, erro))
			{
				log(L"FALHA gravar " + fo->nome + L": " + erro);
				ok = false;
				continue;
			}
			for (auto& g : grav)
				log(L"gravado " + g);
			if (!mudou)
				continue;
			for (size_t i = 0; i < fo->caminhos.size() && i < m.size(); ++i)
			{
				std::string dd;
				if (!LeTudo(fo->caminhos[i], dd))
				{
					if (fo->Existia(i))
					{
						log(L"FALHA reler " + fo->caminhos[i]);
						ok = false;
					}
					continue;
				}
				const bool igual = dd == m[i];
				ok = ok && igual;
				log((igual ? L"OK    relido " : L"FALHA relido (difere do montado) ") + fo->caminhos[i]);
			}
			const bool cliente = fo == d->c.get();
			auto& fab = cliente ? d->fabC : d->fabS;
			if (fab && fo->caminhos.size() == 1)
			{
				std::unique_ptr<dados::Fonte> outra = fab(fo->caminhos[0]);
				const bool igual = outra && outra->carregado && outra->Chaves() == fo->Chaves() && outra->Monta() == fo->Monta();
				ok = ok && igual;
				log((igual ? L"OK    reaberto " : L"FALHA reaberto (entradas diferentes) ") + fo->caminhos[0]
					+ (outra && !outra->carregado ? L" (" + outra->erro + L")" : L""));
			}
		}
		d->Monta();
	}
	return ok;
}

// Commands (tab-separated): set / setc / sets doc key column value, dup doc model new, copia doc key sc|cs,
// apaga doc key, desfaz doc, arquivo doc name, item doc after group index, troca doc a b, confere doc key
// column value (what the cell shows), grava (writes now, as Ctrl+S). "!" before the command: it has to fail.
bool Script(const std::wstring& sv, const std::wstring& cl, const std::wstring& arq, Log& log)
{
	auto docs = dados::CriaDocs(sv, cl, 1252);
	FILE* f = nullptr;
	if (_wfopen_s(&f, arq.c_str(), L"rb") || !f)
	{
		log(L"script não abriu: " + arq);
		return false;
	}
	std::string u;
	char buf[4096];
	size_t n;
	while ((n = fread(buf, 1, sizeof(buf), f)) > 0)
		u.append(buf, n);
	fclose(f);
	if (u.size() >= 3 && (unsigned char)u[0] == 0xEF)
		u = u.substr(3);
	bool ok = true;
	for (std::wstring l : Divide(dados::DeCp(u, CP_UTF8), L'\n'))
	{
		if (!l.empty() && l.back() == L'\r')
			l.pop_back();
		if (l.empty() || l[0] == L'#')
			continue;
		const bool falhar = l[0] == L'!';
		const std::wstring cmd = falhar ? l.substr(1) : l;
		auto c = Divide(cmd, L'\t');
		std::wstring erro;
		bool r = false;
		if (c[0] == L"grava")
		{
			r = GravaTudo(docs, log);
			const bool certo = r != falhar;
			log((certo ? L"OK    " : L"FALHA ") + l);
			ok = ok && certo;
			continue;
		}
		dados::Doc* d = c.size() > 1 ? Acha(docs, c[1]) : nullptr;
		if (!d)
		{
			log(L"FALHA tela desconhecida: " + l);
			ok = false;
			continue;
		}
		if ((c[0] == L"set" || c[0] == L"setc" || c[0] == L"sets") && c.size() >= 5)
		{
			const int k = _wtoi(c[2].c_str()), col = Coluna(d, c[3]);
			r = c[0] == L"set" ? d->Define(k, col, c[4], erro) : d->DefineLado(k, col, c[0] == L"setc", c[4], erro);
		}
		else if (c[0] == L"confere" && c.size() >= 5)
		{
			const std::wstring v = d->Valor(_wtoi(c[2].c_str()), Coluna(d, c[3]));
			r = v == c[4];
			if (!r)
				erro = L"a célula mostra \"" + v + L"\"";
		}
		else if (c[0] == L"dup" && c.size() >= 4)
			r = d->Duplica(_wtoi(c[2].c_str()), _wtoi(c[3].c_str()), erro);
		else if (c[0] == L"copia" && c.size() >= 4)
		{
			r = d->Copia(_wtoi(c[2].c_str()), c[3] == L"sc", false, erro);
			d->Monta();
		}
		else if (c[0] == L"apaga" && c.size() >= 3)
		{
			d->Apaga(_wtoi(c[2].c_str()));
			r = true;
		}
		else if (c[0] == L"desfaz")
			r = d->Desfaz();
		else if (c[0] == L"arquivo" && c.size() >= 3)
		{
			for (int i = 0; i < d->Arquivos(); ++i)
				if (d->ArquivoFonte(i) && _wcsicmp(d->ArquivoFonte(i)->nome.c_str(), c[2].c_str()) == 0)
				{
					d->EscolheArquivo(i);
					r = true;
				}
			if (!r)
				erro = L"arquivo não está na lista";
		}
		else if (c[0] == L"item" && c.size() >= 5)
		{
			int nova = -1;
			r = d->Insere(_wtoi(c[2].c_str()), _wtoi(c[3].c_str()), _wtoi(c[4].c_str()), nova, erro);
		}
		else if (c[0] == L"troca" && c.size() >= 4)
			r = d->Troca(_wtoi(c[2].c_str()), _wtoi(c[3].c_str()), erro);
		const bool certo = r != falhar;
		log((certo ? L"OK    " : L"FALHA ") + l + (erro.empty() ? L"" : L"  -> " + erro));
		ok = ok && certo;
	}
	// With a failed command or a validation error nothing is written (exit code 1).
	if (!ok)
		log(L"FALHA comando: nada foi gravado");
	else
		ok = GravaTudo(docs, log);
	log(ok ? L"RESULTADO: OK" : L"RESULTADO: FALHA");
	return ok;
}

} // namespace

bool Roda(const std::wstring& linha, int& codigo)
{
	int argc = 0;
	LPWSTR* argv = CommandLineToArgvW(linha.c_str(), &argc);
	if (!argv)
		return false;
	std::vector<std::wstring> a(argv, argv + argc);
	LocalFree(argv);
	if (a.size() >= 5 && a[1] == L"/idaevolta")
	{
		Log log(a[4]);
		codigo = IdaEVolta(a[2], a[3], log) ? 0 : 1;
		return true;
	}
	if (a.size() >= 6 && a[1] == L"/script")
	{
		Log log(a[5]);
		codigo = Script(a[2], a[3], a[4], log) ? 0 : 1;
		return true;
	}
	return false;
}

} // namespace teste
