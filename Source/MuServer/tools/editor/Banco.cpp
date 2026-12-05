// Banco.cpp: ODBC (odbc32.lib), no external dependency.

#include "Banco.h"

#include <cstdio>

#pragma comment(lib, "odbc32.lib")

namespace banco {

namespace {

std::string Trim(const std::string& s)
{
	size_t a = s.find_first_not_of(" \t\r\n");
	size_t b = s.find_last_not_of(" \t\r\n");
	return a == std::string::npos ? std::string() : s.substr(a, b - a + 1);
}

// The five XML entities (the password may contain "&" or "<").
std::string DesfazEntidades(const std::string& s)
{
	static const struct { const char* ent; char ch; } kEnt[] = {
		{ "&amp;", '&' }, { "&lt;", '<' }, { "&gt;", '>' }, { "&quot;", '"' }, { "&apos;", '\'' },
	};
	std::string r;
	for (size_t i = 0; i < s.size();)
	{
		bool troca = false;
		if (s[i] == '&')
			for (const auto& e : kEnt)
			{
				const size_t n = strlen(e.ent);
				if (s.compare(i, n, e.ent) == 0)
				{
					r += e.ch;
					i += n;
					troca = true;
					break;
				}
			}
		if (!troca)
			r += s[i++];
	}
	return r;
}

// The text between <tag> and </tag> inside a block (empty if absent).
std::string Tag(const std::string& bloco, const char* tag)
{
	const std::string abre = std::string("<") + tag + ">";
	const std::string fecha = std::string("</") + tag + ">";
	size_t a = bloco.find(abre);
	if (a == std::string::npos)
		return "";
	a += abre.size();
	size_t b = bloco.find(fecha, a);
	if (b == std::string::npos)
		return "";
	return DesfazEntidades(Trim(bloco.substr(a, b - a)));
}

std::wstring DeUtf8(const std::string& s)
{
	if (s.empty())
		return L"";
	const int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
	std::wstring w(n, L'\0');
	MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), &w[0], n);
	return w;
}

// One value of the connection string: wrapped in braces if it has ; { } or spaces at the ends.
std::wstring Valor(const std::wstring& v)
{
	if (v.find_first_of(L";{}=") == std::wstring::npos && (v.empty() || (v.front() != L' ' && v.back() != L' ')))
		return v;
	std::wstring r = L"{";
	for (wchar_t c : v)
	{
		r += c;
		if (c == L'}')
			r += L'}';
	}
	return r + L"}";
}

} // namespace

std::string ParaAnsi(const std::wstring& s)
{
	if (s.empty())
		return "";
	const int n = WideCharToMultiByte(1252, 0, s.data(), (int)s.size(), nullptr, 0, nullptr, nullptr);
	std::string a(n, '\0');
	WideCharToMultiByte(1252, 0, s.data(), (int)s.size(), &a[0], n, nullptr, nullptr);
	return a;
}

std::wstring DeAnsi(const std::string& s)
{
	if (s.empty())
		return L"";
	const int n = MultiByteToWideChar(1252, 0, s.data(), (int)s.size(), nullptr, 0);
	std::wstring w(n, L'\0');
	MultiByteToWideChar(1252, 0, s.data(), (int)s.size(), &w[0], n);
	return w;
}

bool LeConfigEmu(const std::wstring& caminho, Conexao& c, bool& md5)
{
	FILE* f = nullptr;
	if (_wfopen_s(&f, caminho.c_str(), L"rb") != 0 || !f)
		return false;
	std::string xml;
	char buf[4096];
	size_t n;
	while ((n = fread(buf, 1, sizeof(buf), f)) > 0 && xml.size() < (1u << 20))
		xml.append(buf, n);
	fclose(f);
	if (xml.size() >= 3 && (unsigned char)xml[0] == 0xEF && (unsigned char)xml[1] == 0xBB && (unsigned char)xml[2] == 0xBF)
		xml.erase(0, 3);

	const std::string db = Tag(xml, "DataBase");
	if (db.empty())
		return false;
	c.host = DeUtf8(Tag(db, "Host"));
	c.usuario = DeUtf8(Tag(db, "User"));
	c.senha = DeUtf8(Tag(db, "Pass"));
	c.banco = DeUtf8(Tag(db, "DB"));
	c.windows = c.usuario.empty();
	const std::string js = Tag(xml, "JoinServer");
	const std::string m = Tag(js, "MD5");
	md5 = (_stricmp(m.c_str(), "true") == 0 || m == "1");
	return !c.host.empty() && !c.banco.empty();
}

//---------------------------------------------------------------------------------------------
// Banco

void Banco::GuardaErro(SQLSMALLINT tipo, SQLHANDLE h)
{
	m_erro.clear();
	m_sqlstate.clear();
	SQLWCHAR estado[6] = {}, msg[1024] = {};
	SQLINTEGER nativo = 0;
	SQLSMALLINT len = 0;
	for (SQLSMALLINT i = 1; SQLGetDiagRecW(tipo, h, i, estado, &nativo, msg, ARRAYSIZE(msg), &len) == SQL_SUCCESS; ++i)
	{
		if (i == 1)
			m_sqlstate = reinterpret_cast<wchar_t*>(estado);
		if (!m_erro.empty())
			m_erro += L" | ";
		m_erro += reinterpret_cast<wchar_t*>(msg);
	}
	if (m_erro.empty())
		m_erro = L"ODBC";
}

bool Banco::HostLocal(const std::wstring& host)
{
	std::wstring h = host;
	while (!h.empty() && iswspace(h.front())) h.erase(0, 1);
	if (h.size() >= 4 && _wcsnicmp(h.c_str(), L"tcp:", 4) == 0) h.erase(0, 4);
	else if (h.size() >= 3 && _wcsnicmp(h.c_str(), L"np:", 3) == 0) h.erase(0, 3);
	else if (h.size() >= 4 && _wcsnicmp(h.c_str(), L"lpc:", 4) == 0) return true;	// shared memory: always local
	const size_t fim = h.find_first_of(L"\\,");
	if (fim != std::wstring::npos) h.erase(fim);
	while (!h.empty() && iswspace(h.back())) h.pop_back();
	static const wchar_t* kLocais[] = { L"127.0.0.1", L"localhost", L"(local)", L".", L"::1", L"[::1]" };
	for (const wchar_t* l : kLocais)
		if (_wcsicmp(h.c_str(), l) == 0)
			return true;
	return false;
}

bool Banco::Conecta(const Conexao& c, std::wstring& erro)
{
	Desconecta();
	m_con = c;
	if (!SQL_SUCCEEDED(SQLAllocHandle(SQL_HANDLE_ENV, SQL_NULL_HANDLE, &m_env)))
	{
		erro = L"SQLAllocHandle(ENV)";
		return false;
	}
	SQLSetEnvAttr(m_env, SQL_ATTR_ODBC_VERSION, reinterpret_cast<SQLPOINTER>(SQL_OV_ODBC3), 0);

	// SECURITY FIX (2026-12-03) N36: local host: as before (Driver 18 with Encrypt=optional, then the older
	// drivers without encryption). Another host: the password and the accounts would cross the network in clear
	// text, so only the drivers that encrypt are tried, with Encrypt=yes and the certificate validated
	// (TrustServerCertificate=no). The old "SQL Server" driver is not used for a remote host.
	struct Drv { const wchar_t* nome; const wchar_t* extra; };
	static const Drv kDrivers[] = {
		{ L"ODBC Driver 18 for SQL Server", L"TrustServerCertificate=yes;Encrypt=optional;" },
		{ L"ODBC Driver 17 for SQL Server", L"" },
		{ L"SQL Server Native Client 11.0", L"" },
		{ L"SQL Server", L"" },
	};
	static const Drv kDriversRemotos[] = {
		{ L"ODBC Driver 18 for SQL Server", L"Encrypt=yes;TrustServerCertificate=no;" },
		{ L"ODBC Driver 17 for SQL Server", L"Encrypt=yes;TrustServerCertificate=no;" },
		{ L"SQL Server Native Client 11.0", L"Encrypt=yes;TrustServerCertificate=no;" },
	};
	const bool local = HostLocal(c.host);
	const Drv* lista = local ? kDrivers : kDriversRemotos;
	const size_t nDrivers = local ? ARRAYSIZE(kDrivers) : ARRAYSIZE(kDriversRemotos);
	erro.clear();
	for (size_t iDrv = 0; iDrv < nDrivers; ++iDrv)
	{
		const Drv& d = lista[iDrv];
		SQLHDBC dbc = SQL_NULL_HDBC;
		if (!SQL_SUCCEEDED(SQLAllocHandle(SQL_HANDLE_DBC, m_env, &dbc)))
			break;
		SQLSetConnectAttrW(dbc, SQL_ATTR_LOGIN_TIMEOUT, reinterpret_cast<SQLPOINTER>(5), 0);
		std::wstring s = L"Driver={" + std::wstring(d.nome) + L"};Server=" + Valor(c.host) + L";Database=" + Valor(c.banco) + L";";
		if (c.windows)
			s += L"Trusted_Connection=yes;";
		else
			s += L"UID=" + Valor(c.usuario) + L";PWD=" + Valor(c.senha) + L";";
		s += d.extra;
		s += L"APP=ZoneEditor;";
		SQLWCHAR saida[1024];
		SQLSMALLINT tam = 0;
		const SQLRETURN r = SQLDriverConnectW(dbc, nullptr, const_cast<SQLWCHAR*>(reinterpret_cast<const SQLWCHAR*>(s.c_str())), SQL_NTS,
			saida, ARRAYSIZE(saida), &tam, SQL_DRIVER_NOPROMPT);
		SecureZeroMemory(&s[0], s.size() * sizeof(wchar_t));	// the string held the password
		if (SQL_SUCCEEDED(r))
		{
			m_dbc = dbc;
			m_driver = d.nome;
			return true;
		}
		GuardaErro(SQL_HANDLE_DBC, dbc);
		SQLFreeHandle(SQL_HANDLE_DBC, dbc);
		erro = m_erro;
		// IM002: the driver is not installed; try the next one. Any other error comes from the server or
		// the login, and the other drivers would give the same.
		if (m_sqlstate != L"IM002")
			break;
	}
	if (!local && m_sqlstate == L"IM002")	// SECURITY FIX (2026-12-03) N36
		erro = L"remote host: an encrypted connection needs ODBC Driver 18/17 for SQL Server or Native Client 11 (" + erro + L")";
	SQLFreeHandle(SQL_HANDLE_ENV, m_env);
	m_env = SQL_NULL_HENV;
	return false;
}

void Banco::Desconecta()
{
	if (m_dbc != SQL_NULL_HDBC)
	{
		SQLDisconnect(m_dbc);
		SQLFreeHandle(SQL_HANDLE_DBC, m_dbc);
		m_dbc = SQL_NULL_HDBC;
	}
	if (m_env != SQL_NULL_HENV)
	{
		SQLFreeHandle(SQL_HANDLE_ENV, m_env);
		m_env = SQL_NULL_HENV;
	}
	m_driver.clear();
}

bool Banco::Inicia()
{
	if (SQL_SUCCEEDED(SQLSetConnectAttrW(m_dbc, SQL_ATTR_AUTOCOMMIT, reinterpret_cast<SQLPOINTER>(SQL_AUTOCOMMIT_OFF), 0)))
		return true;
	GuardaErro(SQL_HANDLE_DBC, m_dbc);
	return false;
}

bool Banco::Fim(bool confirma)
{
	const bool ok = SQL_SUCCEEDED(SQLEndTran(SQL_HANDLE_DBC, m_dbc, confirma ? SQL_COMMIT : SQL_ROLLBACK));
	// COMMIT failed: rolls back before turning autocommit on again (turning it on commits whatever
	// is still open). The error of the COMMIT is what stays in Erro().
	if (!ok)
		GuardaErro(SQL_HANDLE_DBC, m_dbc);
	if (!ok && confirma)
		SQLEndTran(SQL_HANDLE_DBC, m_dbc, SQL_ROLLBACK);
	SQLSetConnectAttrW(m_dbc, SQL_ATTR_AUTOCOMMIT, reinterpret_cast<SQLPOINTER>(SQL_AUTOCOMMIT_ON), 0);
	return ok;
}

bool Banco::TabelaExiste(const wchar_t* tabela)
{
	Consulta q(*this);
	q.Texto(ParaAnsi(tabela));
	if (!q.Executa(L"SELECT COUNT(*) FROM INFORMATION_SCHEMA.TABLES WHERE TABLE_NAME = ?") || !q.Proxima())
		return false;
	return q.LeInt(1) > 0;
}

bool Banco::ColunaExiste(const wchar_t* tabela, const wchar_t* coluna)
{
	Consulta q(*this);
	q.Texto(ParaAnsi(tabela)).Texto(ParaAnsi(coluna));
	if (!q.Executa(L"SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS WHERE TABLE_NAME = ? AND COLUMN_NAME = ?") || !q.Proxima())
		return false;
	return q.LeInt(1) > 0;
}

//---------------------------------------------------------------------------------------------
// Consulta

Consulta::Consulta(Banco& b) : m_b(b)
{
	if (b.Conectado())
		SQLAllocHandle(SQL_HANDLE_STMT, b.Dbc(), &m_st);
}

Consulta::~Consulta()
{
	if (m_st != SQL_NULL_HSTMT)
	{
		SQLFreeHandle(SQL_HANDLE_STMT, m_st);
		// The parameter text may have been a password.
		for (Param& p : m_params)
			if (!p.s.empty())
				SecureZeroMemory(&p.s[0], p.s.size());
	}
}

Consulta& Consulta::Int(long long v)
{
	m_params.push_back(Param{ 0, v, {}, {}, 0 });
	Param& p = m_params.back();
	SQLBindParameter(m_st, (SQLUSMALLINT)m_params.size(), SQL_PARAM_INPUT, SQL_C_SBIGINT, SQL_BIGINT, 0, 0, &p.i, 0, &p.ind);
	return *this;
}

Consulta& Consulta::Texto(const std::string& v)
{
	m_params.push_back(Param{ 1, 0, v, {}, (SQLLEN)v.size() });
	Param& p = m_params.back();
	const SQLULEN tam = p.s.empty() ? 1 : p.s.size();
	SQLBindParameter(m_st, (SQLUSMALLINT)m_params.size(), SQL_PARAM_INPUT, SQL_C_CHAR, SQL_VARCHAR, tam, 0,
		p.s.empty() ? (SQLPOINTER)"" : (SQLPOINTER)&p.s[0], (SQLLEN)p.s.size(), &p.ind);
	return *this;
}

Consulta& Consulta::Binario(const std::vector<uint8_t>& v)
{
	m_params.push_back(Param{ 2, 0, {}, v, (SQLLEN)v.size() });
	Param& p = m_params.back();
	static uint8_t vazio = 0;
	const SQLULEN tam = p.bin.empty() ? 1 : p.bin.size();
	SQLBindParameter(m_st, (SQLUSMALLINT)m_params.size(), SQL_PARAM_INPUT, SQL_C_BINARY, SQL_VARBINARY, tam, 0,
		p.bin.empty() ? (SQLPOINTER)&vazio : (SQLPOINTER)p.bin.data(), (SQLLEN)p.bin.size(), &p.ind);
	return *this;
}

Consulta& Consulta::Nulo()
{
	m_params.push_back(Param{ 3, 0, {}, {}, SQL_NULL_DATA });
	Param& p = m_params.back();
	static char vazio = 0;
	SQLBindParameter(m_st, (SQLUSMALLINT)m_params.size(), SQL_PARAM_INPUT, SQL_C_CHAR, SQL_VARCHAR, 1, 0, &vazio, 0, &p.ind);
	return *this;
}

bool Consulta::Executa(const wchar_t* sql)
{
	if (m_st == SQL_NULL_HSTMT)
		return false;
	const SQLRETURN r = SQLExecDirectW(m_st, const_cast<SQLWCHAR*>(reinterpret_cast<const SQLWCHAR*>(sql)), SQL_NTS);
	if (r == SQL_SUCCESS || r == SQL_SUCCESS_WITH_INFO || r == SQL_NO_DATA)
		return true;
	m_b.GuardaErro(SQL_HANDLE_STMT, m_st);
	return false;
}

bool Consulta::Proxima()
{
	if (m_st == SQL_NULL_HSTMT)
		return false;
	const SQLRETURN r = SQLFetch(m_st);
	if (r == SQL_SUCCESS || r == SQL_SUCCESS_WITH_INFO)
		return true;
	if (r != SQL_NO_DATA)
		m_b.GuardaErro(SQL_HANDLE_STMT, m_st);
	return false;
}

bool Consulta::ProximoResultado()
{
	const SQLRETURN r = SQLMoreResults(m_st);
	return r == SQL_SUCCESS || r == SQL_SUCCESS_WITH_INFO;
}

long long Consulta::LeInt(int col, bool* nulo)
{
	long long v = 0;
	SQLLEN ind = 0;
	const SQLRETURN r = SQLGetData(m_st, (SQLUSMALLINT)col, SQL_C_SBIGINT, &v, sizeof(v), &ind);
	const bool n = !SQL_SUCCEEDED(r) || ind == SQL_NULL_DATA;
	if (nulo)
		*nulo = n;
	return n ? 0 : v;
}

double Consulta::LeReal(int col, bool* nulo)
{
	double v = 0;
	SQLLEN ind = 0;
	const SQLRETURN r = SQLGetData(m_st, (SQLUSMALLINT)col, SQL_C_DOUBLE, &v, sizeof(v), &ind);
	const bool n = !SQL_SUCCEEDED(r) || ind == SQL_NULL_DATA;
	if (nulo)
		*nulo = n;
	return n ? 0 : v;
}

std::string Consulta::LeTexto(int col, bool* nulo)
{
	std::string s;
	char buf[512];
	SQLLEN ind = 0;
	bool n = true;
	for (;;)
	{
		const SQLRETURN r = SQLGetData(m_st, (SQLUSMALLINT)col, SQL_C_CHAR, buf, sizeof(buf), &ind);
		if (!SQL_SUCCEEDED(r) || ind == SQL_NULL_DATA)
			break;
		n = false;
		s += buf;
		if (r == SQL_SUCCESS)
			break;
	}
	if (nulo)
		*nulo = n;
	return s;
}

std::vector<uint8_t> Consulta::LeBinario(int col, bool* nulo)
{
	std::vector<uint8_t> v;
	uint8_t buf[2048];
	SQLLEN ind = 0;
	bool n = true;
	for (;;)
	{
		const SQLRETURN r = SQLGetData(m_st, (SQLUSMALLINT)col, SQL_C_BINARY, buf, sizeof(buf), &ind);
		if (!SQL_SUCCEEDED(r) || ind == SQL_NULL_DATA)
			break;
		n = false;
		const size_t veio = (ind == SQL_NO_TOTAL || ind > (SQLLEN)sizeof(buf)) ? sizeof(buf) : (size_t)ind;
		v.insert(v.end(), buf, buf + veio);
		if (r == SQL_SUCCESS)
			break;
	}
	if (nulo)
		*nulo = n;
	return v;
}

long long Consulta::Afetadas()
{
	SQLLEN n = 0;
	SQLRowCount(m_st, &n);
	return n;
}

} // namespace banco
