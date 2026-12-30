#include <iostream>
#include "MainMenu.h"
#include "AdminMenu.h"
#include "RecruiterMenu.h"
#include "CandidateMenu.h"
using namespace std;

void ShowMenuByProfile(const string& profile, const string& username) {
    if (profile == "ADMINISTRADOR") ShowAdminMenu(username);
    else if (profile == "RECRUTADOR") ShowRecruiterMenu(username);
    else if (profile == "CANDIDATO") ShowCandidateMenu(username);
    else cout << "Perfil desconhecido.\n";
}