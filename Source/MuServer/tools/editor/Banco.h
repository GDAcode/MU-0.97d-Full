// Banco.h: the SQL Server connection over ODBC and the parameterized queries.
//
// Text: the MU database columns are varchar; names go back and forth as CP1252 (the Western
// Windows "ANSI"), converted here. Every query uses parameters (SQLBindParameter): typed text
// never enters the SQL.

#pragma once

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <sql.h>
#include <sqlext.h>

#include <cstdint>
#include <deque>
#include <string>
#include <vector>

namespace banco {

// How to find the server. The password stays in memory only.
struct Conexao
{
	std::wstring host = L"127.0.0.1";
	std::wstring banco = L"MuOnline";
	std::wstring usuario;
	std::wstring senha;
	bool windows = false;		// Windows authentication (no user and password)
};

// The <DataBase> of the EMU config.xml and the <JoinServer><MD5>. false: the file was not read.
bool LeConfigEmu(const std::wstring& caminho, Conexao& c, bool& md5);

std::string ParaAnsi(const std::wstring& s);	// CP1252
std::wstring DeAnsi(const std::string& s);

class Banco;

// A query: prepares, binds the parameters, executes and reads the rows.
class Consulta
{
public:
	explicit Consulta(Banco& b);
	~Consulta();
	Consulta(const Consulta&) = delete;
	Consulta& operator=(const Consulta&) = delete;

	Consulta& Int(long long v);
	Consulta& Texto(const std::string& v);		// varchar
	Consulta& Binario(const std::vector<uint8_t>& v);
	Consulta& Nulo();							// varchar NULL

	bool Executa(const wchar_t* sql);
	bool Proxima();								// next row (false: finished or error)
	bool ProximoResultado();					// moves to the next result set

	// Columns start at 1. nulo: the column came back NULL.
	long long LeInt(int col, bool* nulo = nullptr);
	double LeReal(int col, bool* nulo = nullptr);
	std::string LeTexto(int col, bool* nulo = nullptr);
	std::vector<uint8_t> LeBinario(int col, bool* nulo = nullptr);
	long long Afetadas();

private:
	Banco& m_b;
	SQLHSTMT m_st = SQL_NULL_HSTMT;
	struct Param { int tipo; long long i; std::string s; std::vector<uint8_t> bin; SQLLEN ind; };
	std::deque<Param> m_params;		// stable addresses until the end of the execution
};

class Banco
{
public:
	~Banco() { Desconecta(); }

	// Tries the drivers from newest to oldest. erro: the ODBC message.
	// SECURITY FIX (2026-12-03) N36: a host that is not this machine (see HostLocal) is only reached with
	// Encrypt=yes and the server certificate validated; the drivers without encryption are not tried.
	bool Conecta(const Conexao& c, std::wstring& erro);
	// 127.0.0.1, localhost, (local), ".", ::1 (with or without "tcp:", "\\instance" or ",port").
	static bool HostLocal(const std::wstring& host);
	void Desconecta();
	bool Conectado() const { return m_dbc != SQL_NULL_HDBC; }
	const std::wstring& Driver() const { return m_driver; }
	const Conexao& Dados() const { return m_con; }

	// Transaction: Inicia turns autocommit off; Fim(true) commits, Fim(false) rolls back.
	bool Inicia();
	bool Fim(bool confirma);

	bool TabelaExiste(const wchar_t* tabela);
	bool ColunaExiste(const wchar_t* tabela, const wchar_t* coluna);

	// The last error (from the connection or from a query), for the log.
	const std::wstring& Erro() const { return m_erro; }
	void GuardaErro(SQLSMALLINT tipo, SQLHANDLE h);
	SQLHDBC Dbc() const { return m_dbc; }

private:
	SQLHENV m_env = SQL_NULL_HENV;
	SQLHDBC m_dbc = SQL_NULL_HDBC;
	Conexao m_con;
	std::wstring m_driver;
	std::wstring m_erro;
	std::wstring m_sqlstate;
};

} // namespace banco
