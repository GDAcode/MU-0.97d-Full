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
	swprintf_s(b, L"%04d%02d%02d-%02d%02d%02d", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
	return b;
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
	const std::wstring bk = Pasta() + L"\\backup\\" + Agora() + L"-idaevolta";
	CreateDirectoryW((Pasta() + L"\\backup").c_str(), nullptr);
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
				FILE* x = nullptr;
				if (_wfopen_s(&x, f->caminhos[i].c_str(), L"rb") || !x)
					continue;
				std::string dd;
				char buf[65536];
				size_t n;
				while ((n = fread(buf, 1, sizeof(buf), x)) > 0)
					dd.append(buf, n);
				fclose(x);
				const bool igual = dd == m[i];
				ok = ok && igual;
				log((igual ? L"OK    gravado " : L"FALHA gravado ") + f->caminhos[i]);
			}
		}
	log(ok ? L"RESULTADO: OK" : L"RESULTADO: FALHA");
	return ok;
}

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
		auto c = Divide(l, L'\t');
		dados::Doc* d = c.size() > 1 ? Acha(docs, c[1]) : nullptr;
		if (!d)
		{
			log(L"FALHA tela desconhecida: " + l);
			ok = false;
			continue;
		}
		std::wstring erro;
		bool r = false;
		if ((c[0] == L"set" || c[0] == L"setc" || c[0] == L"sets") && c.size() >= 5)
		{
			const int k = _wtoi(c[2].c_str()), col = Coluna(d, c[3]);
			r = c[0] == L"set" ? d->Define(k, col, c[4], erro) : d->DefineLado(k, col, c[0] == L"setc", c[4], erro);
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
		log((r ? L"OK    " : L"FALHA ") + l + (erro.empty() ? L"" : L"  -> " + erro));
		ok = ok && r;
	}
	const std::wstring bk = Pasta() + L"\\backup\\" + Agora() + L"-script";
	CreateDirectoryW((Pasta() + L"\\backup").c_str(), nullptr);
	for (auto& d : docs)
	{
		for (auto& e : d->Valida())
		{
			log(L"VALIDA " + d->id + L": " + e);
			ok = false;
		}
		for (dados::Fonte* fo : d->Todas())
		{
			std::vector<std::wstring> grav;
			std::wstring erro;
			if (!dados::Grava(*fo, bk, grav, erro))
			{
				log(L"FALHA gravar " + fo->nome + L": " + erro);
				ok = false;
			}
			for (auto& g : grav)
				log(L"gravado " + g);
		}
	}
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
