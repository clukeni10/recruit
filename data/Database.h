#pragma once
#include <mysql.h>
#include <string>
#include <vector>

struct Table {
    std::vector<std::string> headers;
    std::vector<std::vector<std::string>> rows;
};

bool DbConnect();
void DbDisconnect();
MYSQL* DbGet();

std::string Esc(const std::string& value);
bool RunQuery(const std::string& sql, Table& table, std::string& error);
bool RunCommand(const std::string& sql, std::string& error, long long* affected = nullptr);