#include <iostream>
#include "RecruiterMenu.h"
#include "Ui.h"
#include "data/RecruitData.h"
using namespace std;

static void showVacancies() {
    Table t;
    string err;
    if (ListVacancies(t, err)) PrintTable(t);
    else cout << err << "\n";
}

static void createVacancy() {
    cout << "\n=== NOVA VAGA ===\n";
    string title = ReadLine("Título: ");
    string dept = ReadLine("Departamento: ");
    string req = ReadLine("Requisitos: ");
    string seats = ReadLine("Número de lugares: ");
    string deadline = ReadLine("Prazo (AAAA-MM-DD): ");
    string err;
    Report(CreateVacancy(title, dept, req, seats, deadline, err), err, "Vaga criada.");
}

static void editVacancy() {
    showVacancies();
    int id = ToInt(ReadLine("\nID da vaga (0 para cancelar): "));
    if (id <= 0) return;

    cout << "Deixe em branco para manter o valor atual.\n";
    string title = ReadLine("Título: ");
    string dept = ReadLine("Departamento: ");
    string req = ReadLine("Requisitos: ");
    string seats = ReadLine("Número de lugares: ");
    string deadline = ReadLine("Prazo (AAAA-MM-DD): ");
    string err;
    Report(UpdateVacancy(id, title, dept, req, seats, deadline, err), err, "Vaga atualizada.");
}

static void closeVacancy() {
    showVacancies();
    int id = ToInt(ReadLine("\nID da vaga a fechar (0 para cancelar): "));
    if (id <= 0) return;
    string err;
    Report(CloseVacancy(id, err), err, "Vaga fechada.");
}

static void vacanciesMenu() {
    string o;
    do {
        cout << "\n=== VAGAS ===\n1. Criar\n2. Listar\n3. Editar\n4. Fechar\n0. Voltar\n";
        o = ReadLine("Opção: ");
        if (o == "1") createVacancy();
        else if (o == "2") showVacancies();
        else if (o == "3") editVacancy();
        else if (o == "4") closeVacancy();
        else if (o != "0") cout << "Opção inválida.\n";
    } while (o != "0");
}

static void applicationActions(int appId, const string& me) {
    string o;
    do {
        cout << "\n=== CANDIDATURA " << appId << " ===\n";
        cout << "1. Ver candidato\n2. Registar nota da etapa atual\n";
        cout << "3. Avançar etapa / aprovar\n4. Rejeitar\n0. Voltar\n";
        o = ReadLine("Opção: ");
        string err;

        if (o == "1") {
            Table info, edu, exp;
            if (ApplicantDetails(appId, info, edu, exp, err)) PrintDetails(info, edu, exp);
            else cout << err << "\n";
        } else if (o == "2") {
            string score = ReadLine("Nota (0 a 20): ");
            string notes = ReadLine("Observações (opcional): ");
            Report(RegisterScore(appId, me, score, notes, err), err, "Nota registada.");
        } else if (o == "3") {
            Report(AdvanceApplication(appId, me, err), err, "Candidatura avançada.");
        } else if (o == "4") {
            Report(RejectApplication(appId, me, err), err, "Candidatura rejeitada.");
        } else if (o != "0") {
            cout << "Opção inválida.\n";
        }
    } while (o != "0");
}

static void applicationsMenu(const string& me) {
    showVacancies();
    int vid = ToInt(ReadLine("\nID da vaga (0 para cancelar): "));
    if (vid <= 0) return;

    Table t;
    string err;
    if (!ListApplications(vid, t, err)) { cout << err << "\n"; return; }
    PrintTable(t);
    if (t.rows.empty()) return;

    int appId = ToInt(ReadLine("\nID da candidatura (0 para cancelar): "));
    if (appId > 0) applicationActions(appId, me);
}

static void reportsMenu() {
    string o;
    do {
        cout << "\n=== RELATÓRIOS ===\n1. Candidatos por vaga\n2. Classificação\n3. Admitidos\n0. Voltar\n";
        o = ReadLine("Opção: ");
        int k = ToInt(o);
        if (k >= 1 && k <= 3) {
            Table t;
            string err;
            if (RecruiterReport(k, t, err)) PrintTable(t);
            else cout << err << "\n";
        } else if (o != "0") {
            cout << "Opção inválida.\n";
        }
    } while (o != "0");
}

void ShowRecruiterMenu(const string& me) {
    string o;
    do {
        cout << "\n=== RECRUTADOR ===\n";
        cout << "1. Vagas\n2. Candidaturas e avaliações\n3. Relatórios\n0. Terminar sessão\n";
        o = ReadLine("Opção: ");
        if (o == "1") vacanciesMenu();
        else if (o == "2") applicationsMenu(me);
        else if (o == "3") reportsMenu();
        else if (o != "0") cout << "Opção inválida.\n";
    } while (o != "0");
}