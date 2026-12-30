#include <iostream>
#include <string>
#include <vector>
#include <cctype>
#include "AdminMenu.h"
#include "data/UserData.h"
using namespace std;

static string readLine(const string& label) {
    string value;
    cout << label;
    if (!getline(cin, value)) return "0";
    return value;
}

static int toInt(const string& s) {
    if (s.empty() || s.size() > 9) return -1;
    for (char c : s)
        if (!isdigit((unsigned char)c)) return -1;
    return stoi(s);
}

static bool loadUsers(vector<UserInfo>& users) {
    string error;
    if (!ListUsers(users, error)) {
        cout << error << "\n";
        return false;
    }
    cout << "\n=== UTILIZADORES ===\n";
    for (const UserInfo& u : users)
        cout << u.id << " | " << u.username << " | " << u.profile
             << " | " << (u.active ? "ativo" : "inativo") << "\n";
    return true;
}

static void createStaffAccount() {
    cout << "\n=== CRIAR CONTA ===\n";
    string username = readLine("Utilizador: ");
    string password = readLine("Palavra-passe: ");
    string confirm = readLine("Confirmar palavra-passe: ");

    if (password != confirm) {
        cout << "As palavras-passe não coincidem.\n";
        return;
    }

    string p = readLine("Perfil (1-Recrutador, 2-Administrador): ");
    string profile;
    if (p == "1") profile = "RECRUTADOR";
    else if (p == "2") profile = "ADMINISTRADOR";
    else {
        cout << "Perfil inválido.\n";
        return;
    }

    string error;
    if (CreateAccount(username, password, profile, error))
        cout << "Conta criada com sucesso.\n";
    else
        cout << error << "\n";
}

static void toggleUser(const string& currentUser) {
    vector<UserInfo> users;
    if (!loadUsers(users)) return;

    int id = toInt(readLine("\nID do utilizador (0 para cancelar): "));
    if (id == 0) return;
    if (id < 0) {
        cout << "ID inválido.\n";
        return;
    }

    const UserInfo* target = nullptr;
    for (const UserInfo& u : users)
        if (u.id == id) target = &u;

    if (!target) {
        cout << "Utilizador não encontrado.\n";
        return;
    }
    if (target->username == currentUser) {
        cout << "Não pode desativar a sua própria conta.\n";
        return;
    }

    bool newState = !target->active;
    string error;
    if (SetUserActive(id, newState, error))
        cout << "Utilizador " << (newState ? "ativado" : "desativado") << ".\n";
    else
        cout << error << "\n";
}

static void showUsersMenu(const string& currentUser) {
    string option;
    do {
        cout << "\n=== GESTÃO DE UTILIZADORES ===\n";
        cout << "1. Criar conta\n2. Listar utilizadores\n";
        cout << "3. Ativar/desativar utilizador\n0. Voltar\n";
        option = readLine("Opção: ");

        if (option == "1") createStaffAccount();
        else if (option == "2") { vector<UserInfo> users; loadUsers(users); }
        else if (option == "3") toggleUser(currentUser);
        else if (option != "0") cout << "Opção inválida.\n";
    } while (option != "0");
}

void ShowAdminMenu(const string& currentUser) {
    string option;
    do {
        cout << "\n=== ADMINISTRADOR ===\n";
        cout << "1. Utilizadores\n2. Relatórios\n0. Terminar sessão\n";
        option = readLine("Opção: ");

        if (option == "1") showUsersMenu(currentUser);
        else if (option == "2") cout << "Em desenvolvimento...\n";
        else if (option != "0") cout << "Opção inválida.\n";
    } while (option != "0");
}