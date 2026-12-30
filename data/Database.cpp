#include <iostream>
#include <cstdlib>
#include "Database.h"
using namespace std;

static MYSQL* conn = nullptr;

bool DbConnect() {
    const char* pass = getenv("DB_PASS");
    if (!pass) {
        cout << "Variável DB_PASS não definida.\n";
        return false;
    }

    conn = mysql_init(nullptr);
    if (!mysql_real_connect(conn, "localhost", "recrutamento_app", pass,
                            "recrutamento", 0, nullptr, 0)) {
        cout << "Erro de ligação: " << mysql_error(conn) << "\n";
        mysql_close(conn);
        conn = nullptr;
        return false;
    }

    mysql_set_character_set(conn, "utf8mb4");
    return true;
}

void DbDisconnect() {
    if (conn) mysql_close(conn);
    conn = nullptr;
}

MYSQL* DbGet() {
    return conn;
}

static string friendlyError() {
    switch (mysql_errno(conn)) {
        case 1644: return mysql_error(conn);  // regras dos triggers
        case 1062: return "Esse registo já existe.";
        case 1452: return "O registo associado não existe.";
        case 1048: return "Falta um valor obrigatório ou a etapa não é válida.";
        case 4025: case 1292: case 1411: case 1366:
            return "Dados inválidos (datas: AAAA-MM-DD, notas: 0 a 20).";
        default: return "Erro na base de dados.";
    }
}

string Esc(const string& value) {
    string out(value.size() * 2 + 1, '\0');
    unsigned long n = mysql_real_escape_string(conn, &out[0], value.c_str(), value.size());
    out.resize(n);
    return out;
}

bool RunQuery(const string& sql, Table& table, string& error) {
    if (mysql_query(conn, sql.c_str()) != 0) { error = friendlyError(); return false; }
    MYSQL_RES* res = mysql_store_result(conn);
    if (!res) { error = "Erro na base de dados."; return false; }

    unsigned int cols = mysql_num_fields(res);
    MYSQL_FIELD* fields = mysql_fetch_fields(res);
    table.headers.clear();
    table.rows.clear();
    for (unsigned int i = 0; i < cols; i++) table.headers.push_back(fields[i].name);

    MYSQL_ROW row;
    while ((row = mysql_fetch_row(res))) {
        vector<string> r;
        for (unsigned int i = 0; i < cols; i++) r.push_back(row[i] ? row[i] : "-");
        table.rows.push_back(r);
    }
    mysql_free_result(res);
    return true;
}

bool RunCommand(const string& sql, string& error, long long* affected) {
    if (mysql_query(conn, sql.c_str()) != 0) { error = friendlyError(); return false; }
    if (affected) *affected = (long long)mysql_affected_rows(conn);
    return true;
}