#include <iostream>
#include "CandidateMenu.h"
#include "Ui.h"
#include "data/RecruitData.h"
using namespace std;

static void viewProfile(const string& me) {
    Table info, edu, exp;
    string err;
    if (MyDetails(me, info, edu, exp, err)) PrintDetails(info, edu, exp);
    else cout << err << "\n";
}

static void saveProfile(const string& me) {
    cout << "\n=== DADOS PESSOAIS ===\n";
    string name = ReadLine("Nome completo: ");
    string birth = ReadLine("Data de nascimento (AAAA-MM-DD): ");
    string phone = ReadLine("Telefone: ");
    string email = ReadLine("E-mail: ");
    string address = ReadLine("Morada (opcional): ");
    string err;
    Report(SaveMyProfile(me, name, birth, phone, email, address, err), err, "Dados guardados.");
}

static void addEducation(const string& me) {
    cout << "\n=== NOVA FORMAÇÃO ===\n";
    string inst = ReadLine("Instituição: ");
    string course = ReadLine("Curso: ");
    string level = ReadLine("Nível (opcional): ");
    string start = ReadLine("Início (AAAA-MM-DD, opcional): ");
    string end = ReadLine("Fim (AAAA-MM-DD, opcional): ");
    string err;
    Report(AddEducation(me, inst, course, level, start, end, err), err, "Formação adicionada.");
}

static void addExperience(const string& me) {
    cout << "\n=== NOVA EXPERIÊNCIA ===\n";
    string company = ReadLine("Empresa: ");
    string role = ReadLine("Função: ");
    string start = ReadLine("Início (AAAA-MM-DD): ");
    string end = ReadLine("Fim (AAAA-MM-DD, vazio = atual): ");
    string desc = ReadLine("Descrição (opcional): ");
    string err;
    Report(AddExperience(me, company, role, start, end, desc, err), err, "Experiência adicionada.");
}

static void profileMenu(const string& me) {
    string o;
    do {
        cout << "\n=== O MEU PERFIL ===\n1. Ver perfil\n2. Dados pessoais\n";
        cout << "3. Adicionar formação\n4. Adicionar experiência\n0. Voltar\n";
        o = ReadLine("Opção: ");

        if (o == "1") viewProfile(me);
        else if (o == "2") saveProfile(me);
        else if ((o == "3" || o == "4") && !HasProfile(me))
            cout << "Preencha primeiro os dados pessoais (opção 2).\n";
        else if (o == "3") addEducation(me);
        else if (o == "4") addExperience(me);
        else if (o != "0") cout << "Opção inválida.\n";
    } while (o != "0");
}

static void showOpenVacancies() {
    Table t;
    string err;
    if (OpenVacancies(t, err)) PrintTable(t);
    else cout << err << "\n";
}

static void applyToVacancy(const string& me) {
    if (!HasProfile(me)) {
        cout << "Preencha primeiro os dados pessoais em \"O meu perfil\".\n";
        return;
    }
    showOpenVacancies();
    int id = ToInt(ReadLine("\nID da vaga (0 para cancelar): "));
    if (id <= 0) return;
    string err;
    Report(Apply(me, id, err), err, "Candidatura submetida.");
}

static void showMyApplications(const string& me) {
    Table t;
    string err;
    if (MyApplications(me, t, err)) PrintTable(t);
    else cout << err << "\n";
}

void ShowCandidateMenu(const string& me) {
    string o;
    do {
        cout << "\n=== CANDIDATO ===\n1. O meu perfil\n2. Vagas abertas\n";
        cout << "3. Candidatar-me\n4. As minhas candidaturas\n0. Terminar sessão\n";
        o = ReadLine("Opção: ");

        if (o == "1") profileMenu(me);
        else if (o == "2") showOpenVacancies();
        else if (o == "3") applyToVacancy(me);
        else if (o == "4") showMyApplications(me);
        else if (o != "0") cout << "Opção inválida.\n";
    } while (o != "0");
}