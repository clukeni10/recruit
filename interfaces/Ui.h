#pragma once
#include <string>
#include "data/Database.h"

std::string ReadLine(const std::string& label);
int ToInt(const std::string& s);  // -1 se inválido
void PrintTable(const Table& t);
void PrintDetails(const Table& info, const Table& edu, const Table& exp);
void Report(bool ok, const std::string& error, const std::string& success);