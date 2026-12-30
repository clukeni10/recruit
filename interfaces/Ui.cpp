#include <iostream>
#include <cctype>
#include "Ui.h"
using namespace std;

string ReadLine(const string& label) {
    string value;
    cout << label;
    if (!getline(cin, value)) return "0";
    return value;
}

int ToInt(const string& s) {
    if (s.empty() || s.size() > 9) return -1;
    for (char c : s)
        if (!isdigit((unsigned char)c)) return -1;
    return stoi(s);
}

void PrintTable(const Table& t) {
    if (t.rows.empty()) { cout << "Sem registos.\n"; return; }
    for (size_t i = 0; i < t.headers.size(); i++) cout << (i ? " | " : "") << t.headers[i];
    cout << "\n";
    for (const auto& row : t.rows) {
        for (size_t i = 0; i < row.size(); i++) cout << (i ? " | " : "") << row[i];
        cout << "\n";
    }
}

void PrintDetails(const Table& info, const Table& edu, const Table& exp) {
    cout << "\n--- DADOS PESSOAIS ---\n";  PrintTable(info);
    cout << "\n--- FORMAÇÃO ---\n";        PrintTable(edu);
    cout << "\n--- EXPERIÊNCIA ---\n";     PrintTable(exp);
}

void Report(bool ok, const string& error, const string& success) {
    cout << (ok ? success : error) << "\n";
}