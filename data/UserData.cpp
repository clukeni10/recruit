#include <sodium.h>
#include <cstdlib>
#include "UserData.h"
#include "Database.h"
using namespace std;

static string escape(MYSQL* conn, const string& value) {
    string out(value.size() * 2 + 1, '\0');
    unsigned long n = mysql_real_escape_string(conn, &out[0], value.c_str(), value.size());
    out.resize(n);
    return out;
}

bool CreateAccount(const string& username, const string& password,
                   const string& profile, string& error) {
    if (username.empty() || username.size() > 50) {
        error = "O nome de utilizador deve ter entre 1 e 50 caracteres.";
        return false;
    }
    if (password.size() < 6) {
        error = "A palavra-passe deve ter pelo menos 6 caracteres.";
        return false;
    }
    if (profile != "ADMINISTRADOR" && profile != "RECRUTADOR" && profile != "CANDIDATO") {
        error = "Perfil inválido.";
        return false;
    }
    if (sodium_init() < 0) {
        error = "Erro ao iniciar a segurança.";
        return false;
    }

    char hash[crypto_pwhash_STRBYTES];
    if (crypto_pwhash_str(hash, password.c_str(), password.size(),
                          crypto_pwhash_OPSLIMIT_INTERACTIVE,
                          crypto_pwhash_MEMLIMIT_INTERACTIVE) != 0) {
        error = "Não foi possível gerar o hash da palavra-passe.";
        return false;
    }

    MYSQL* conn = DbGet();
    string query = "INSERT INTO utilizador (nome_utilizador, palavra_passe_hash, perfil) VALUES ('"
                   + escape(conn, username) + "', '"
                   + escape(conn, hash) + "', '"
                   + escape(conn, profile) + "')";

    if (mysql_query(conn, query.c_str()) != 0) {
        error = (mysql_errno(conn) == 1062) ? "Esse nome de utilizador já existe."
                                            : "Erro ao criar a conta.";
        return false;
    }
    return true;
}

bool CreateCandidateAccount(const string& username, const string& password,
                            string& error) {
    return CreateAccount(username, password, "CANDIDATO", error);
}

bool LoginUser(const string& username, const string& password,
               string& profile, string& error) {
    if (sodium_init() < 0) {
        error = "Erro ao iniciar a segurança.";
        return false;
    }

    MYSQL* conn = DbGet();
    string query = "SELECT palavra_passe_hash, perfil, ativo FROM utilizador "
                   "WHERE nome_utilizador = '" + escape(conn, username) + "'";

    if (mysql_query(conn, query.c_str()) != 0) {
        error = "Erro ao consultar a base de dados.";
        return false;
    }

    MYSQL_RES* result = mysql_store_result(conn);
    if (!result) {
        error = "Erro ao consultar a base de dados.";
        return false;
    }

    MYSQL_ROW row = mysql_fetch_row(result);
    bool ok = false;

    if (row && string(row[2]) == "1" &&
        crypto_pwhash_str_verify(row[0], password.c_str(), password.size()) == 0) {
        profile = row[1];
        ok = true;
    } else {
        error = "Utilizador ou palavra-passe incorretos.";
    }

    mysql_free_result(result);
    return ok;
}

bool ListUsers(vector<UserInfo>& users, string& error) {
    MYSQL* conn = DbGet();
    if (mysql_query(conn, "SELECT id, nome_utilizador, perfil, ativo "
                          "FROM utilizador ORDER BY id") != 0) {
        error = "Erro ao consultar a base de dados.";
        return false;
    }

    MYSQL_RES* result = mysql_store_result(conn);
    if (!result) {
        error = "Erro ao consultar a base de dados.";
        return false;
    }

    MYSQL_ROW row;
    while ((row = mysql_fetch_row(result))) {
        users.push_back({atoi(row[0]), row[1], row[2], string(row[3]) == "1"});
    }
    mysql_free_result(result);
    return true;
}

bool SetUserActive(int id, bool active, string& error) {
    MYSQL* conn = DbGet();
    string query = string("UPDATE utilizador SET ativo = ") + (active ? "1" : "0")
                   + " WHERE id = " + to_string(id);

    if (mysql_query(conn, query.c_str()) != 0) {
        error = "Erro ao atualizar o utilizador.";
        return false;
    }
    if (mysql_affected_rows(conn) == 0) {
        error = "Utilizador não encontrado ou já estava nesse estado.";
        return false;
    }
    return true;
}