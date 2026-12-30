#include "RecruitData.h"
using namespace std;

static string q(const string& v)  { return "'" + Esc(v) + "'"; }
static string qn(const string& v) { return "NULLIF(" + q(v) + ", '')"; }
static string userId(const string& user) {
    return "(SELECT id FROM utilizador WHERE nome_utilizador = " + q(user) + ")";
}
static string myCid(const string& user) {
    return "(SELECT id FROM candidato WHERE utilizador_id = " + userId(user) + ")";
}
static string appCid(int appId) {
    return "(SELECT candidato_id FROM candidatura WHERE id = " + to_string(appId) + ")";
}
static string keep(const string& col, const string& v) {
    return col + " = COALESCE(NULLIF(" + q(v) + ", ''), " + col + ")";
}
static bool Changed(const string& sql, const string& notFound, string& err) {
    long long n = 0;
    if (!RunCommand(sql, err, &n)) return false;
    if (n == 0) { err = notFound; return false; }
    return true;
}
static bool loadDetails(const string& cid, Table& info, Table& edu, Table& exp, string& err) {
    return RunQuery("SELECT nome, data_nascimento AS nascimento, telefone, email, morada "
                    "FROM candidato WHERE id = " + cid, info, err)
        && RunQuery("SELECT instituicao, curso, nivel, data_inicio AS inicio, data_fim AS fim "
                    "FROM formacao WHERE candidato_id = " + cid + " ORDER BY id", edu, err)
        && RunQuery("SELECT empresa, funcao, data_inicio AS inicio, data_fim AS fim, descricao "
                    "FROM experiencia WHERE candidato_id = " + cid + " ORDER BY id", exp, err);
}

// ---------- Recrutador ----------

bool ListVacancies(Table& t, string& err) {
    return RunQuery("SELECT id, titulo, departamento, num_lugares AS lugares, prazo, estado "
                    "FROM vaga ORDER BY id DESC", t, err);
}

bool CreateVacancy(const string& title, const string& dept, const string& req,
                   const string& seats, const string& deadline, string& err) {
    return RunCommand("INSERT INTO vaga (titulo, departamento, requisitos, num_lugares, prazo) VALUES ("
                      + q(title) + ", " + q(dept) + ", " + q(req) + ", " + q(seats) + ", "
                      + q(deadline) + ")", err);
}

bool UpdateVacancy(int id, const string& title, const string& dept, const string& req,
                   const string& seats, const string& deadline, string& err) {
    return Changed("UPDATE vaga SET " + keep("titulo", title) + ", " + keep("departamento", dept)
                   + ", " + keep("requisitos", req) + ", " + keep("num_lugares", seats)
                   + ", " + keep("prazo", deadline) + " WHERE id = " + to_string(id),
                   "Vaga não encontrada ou sem alterações.", err);
}

bool CloseVacancy(int id, string& err) {
    return Changed("UPDATE vaga SET estado = 'FECHADA' WHERE id = " + to_string(id)
                   + " AND estado = 'ABERTA'", "Vaga não encontrada ou já fechada.", err);
}

bool ListApplications(int vacancyId, Table& t, string& err) {
    return RunQuery("SELECT c.id, ca.nome, c.estado, c.data_candidatura AS data "
                    "FROM candidatura c JOIN candidato ca ON ca.id = c.candidato_id "
                    "WHERE c.vaga_id = " + to_string(vacancyId) + " ORDER BY c.id", t, err);
}

bool ApplicantDetails(int applicationId, Table& info, Table& edu, Table& exp, string& err) {
    return loadDetails(appCid(applicationId), info, edu, exp, err);
}

bool RegisterScore(int applicationId, const string& recruiter, const string& score,
                   const string& notes, string& err) {
    return Changed("INSERT INTO avaliacao (candidatura_id, etapa, nota, observacoes, recrutador_id) "
                   "SELECT id, CASE estado WHEN 'EM_TRIAGEM' THEN 'TRIAGEM' WHEN 'TESTE' THEN 'TESTE' "
                   "WHEN 'ENTREVISTA' THEN 'ENTREVISTA' END, " + q(score) + ", " + qn(notes) + ", "
                   + userId(recruiter) + " FROM candidatura WHERE id = " + to_string(applicationId),
                   "Candidatura não encontrada.", err);
}

bool AdvanceApplication(int applicationId, const string& recruiter, string& err) {
    return Changed("UPDATE candidatura SET "
                   "decidido_por = IF(estado = 'ENTREVISTA', " + userId(recruiter) + ", decidido_por), "
                   "estado = CASE estado WHEN 'SUBMETIDA' THEN 'EM_TRIAGEM' "
                   "WHEN 'EM_TRIAGEM' THEN 'TESTE' WHEN 'TESTE' THEN 'ENTREVISTA' "
                   "WHEN 'ENTREVISTA' THEN 'APROVADA' ELSE estado END "
                   "WHERE id = " + to_string(applicationId),
                   "Candidatura não encontrada ou já decidida.", err);
}

bool RejectApplication(int applicationId, const string& recruiter, string& err) {
    return Changed("UPDATE candidatura SET estado = 'REJEITADA', decidido_por = " + userId(recruiter)
                   + " WHERE id = " + to_string(applicationId)
                   + " AND estado NOT IN ('APROVADA', 'REJEITADA')",
                   "Candidatura não encontrada ou já decidida.", err);
}

bool RecruiterReport(int kind, Table& t, string& err) {
    const char* views[] = {"vw_candidatos_por_vaga", "vw_classificacao", "vw_admitidos"};
    if (kind < 1 || kind > 3) { err = "Relatório inválido."; return false; }
    return RunQuery(string("SELECT * FROM ") + views[kind - 1], t, err);
}

// ---------- Candidato ----------

bool HasProfile(const string& user) {
    Table t;
    string err;
    return RunQuery("SELECT 1 FROM candidato WHERE utilizador_id = " + userId(user), t, err)
           && !t.rows.empty();
}

bool SaveMyProfile(const string& user, const string& name, const string& birth,
                   const string& phone, const string& email, const string& address, string& err) {
    string sql;
    if (HasProfile(user))
        sql = "UPDATE candidato SET nome = " + q(name) + ", data_nascimento = " + q(birth)
              + ", telefone = " + q(phone) + ", email = " + q(email)
              + ", morada = " + qn(address) + " WHERE utilizador_id = " + userId(user);
    else
        sql = "INSERT INTO candidato (utilizador_id, nome, data_nascimento, telefone, email, morada) VALUES ("
              + userId(user) + ", " + q(name) + ", " + q(birth) + ", " + q(phone) + ", "
              + q(email) + ", " + qn(address) + ")";
    return RunCommand(sql, err);
}

bool AddEducation(const string& user, const string& institution, const string& course,
                  const string& level, const string& start, const string& end, string& err) {
    return RunCommand("INSERT INTO formacao (candidato_id, instituicao, curso, nivel, data_inicio, data_fim) VALUES ("
                      + myCid(user) + ", " + q(institution) + ", " + q(course) + ", " + qn(level)
                      + ", " + qn(start) + ", " + qn(end) + ")", err);
}

bool AddExperience(const string& user, const string& company, const string& role,
                   const string& start, const string& end, const string& description, string& err) {
    return RunCommand("INSERT INTO experiencia (candidato_id, empresa, funcao, data_inicio, data_fim, descricao) VALUES ("
                      + myCid(user) + ", " + q(company) + ", " + q(role) + ", " + q(start)
                      + ", " + qn(end) + ", " + qn(description) + ")", err);
}

bool MyDetails(const string& user, Table& info, Table& edu, Table& exp, string& err) {
    return loadDetails(myCid(user), info, edu, exp, err);
}

bool OpenVacancies(Table& t, string& err) {
    return RunQuery("SELECT id, titulo, departamento, requisitos, num_lugares AS lugares, prazo "
                    "FROM vaga WHERE estado = 'ABERTA' AND prazo >= CURDATE() ORDER BY prazo", t, err);
}

bool Apply(const string& user, int vacancyId, string& err) {
    return RunCommand("INSERT INTO candidatura (candidato_id, vaga_id) VALUES ("
                      + myCid(user) + ", " + to_string(vacancyId) + ")", err);
}

bool MyApplications(const string& user, Table& t, string& err) {
    return RunQuery("SELECT c.id, v.titulo, c.estado, c.data_candidatura AS data "
                    "FROM candidatura c JOIN vaga v ON v.id = c.vaga_id "
                    "WHERE c.candidato_id = " + myCid(user) + " ORDER BY c.id DESC", t, err);
}