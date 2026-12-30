#include <iostream>
#include <string>
#include "AuthMenu.h"
#include "MainMenu.h"
#include "data/UserData.h"
using namespace std;

static string readLine(const string& label) {
    string value;
    cout << label;
    getline(cin, value);
    return value;
}

static void showLogin() {
    cout << "\n=== LOGIN ===\n";
    string username = readLine("Utilizador: ");
    string password = readLine("Palavra-passe: ");

    if (username.empty() || password.empty()) {
        cout << "Preencha todos os campos.\n";
        return;
    }

    string perfil, error;
    if (!LoginUser(username, password, perfil, error)) {
        cout << error << "\n";
        return;
    }

    cout << "Bem-vindo, " << username << "!\n";
    ShowMenuByProfile(perfil, username);
}

static void showRegister() {
    cout << "\n=== CRIAR CONTA ===\n";
    string username = readLine("Utilizador: ");
    string password = readLine("Palavra-passe: ");
    string confirm = readLine("Confirmar palavra-passe: ");

    if (username.empty() || password.empty()) {
        cout << "Preencha todos os campos.\n";
    } else if (password != confirm) {
        cout << "As palavras-passe não coincidem.\n";
    } else if (username.size() > 50) {
        cout << "O nome de utilizador pode ter no máximo 50 caracteres.\n";
    } else if (password.size() < 6) {
        cout << "A palavra-passe deve ter pelo menos 6 caracteres.\n";
    } else {
        string error;
        if (CreateCandidateAccount(username, password, error))
            cout << "Conta criada com sucesso.\n";
        else
            cout << error << "\n";
    }
}


void ShowAuthMenu() {
    string option;
    do {
        cout << "\nSISTEMA DE RECRUTAMENTO E SELEÇÃO DE CANDIDATOS\n";
        cout << "1. Login\n2. Criar conta\n0. Sair\n";
        option = readLine("Opção: ");

        if (option == "1") showLogin();
        else if (option == "2") showRegister();
        else if (option != "0") cout << "Opção inválida.\n";
    } while (option != "0");
}