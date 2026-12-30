#pragma once
#include <string>
#include "Database.h"

// Recrutador
bool ListVacancies(Table& t, std::string& err);
bool CreateVacancy(const std::string& title, const std::string& dept, const std::string& req,
                   const std::string& seats, const std::string& deadline, std::string& err);
bool UpdateVacancy(int id, const std::string& title, const std::string& dept, const std::string& req,
                   const std::string& seats, const std::string& deadline, std::string& err);
bool CloseVacancy(int id, std::string& err);
bool ListApplications(int vacancyId, Table& t, std::string& err);
bool ApplicantDetails(int applicationId, Table& info, Table& edu, Table& exp, std::string& err);
bool RegisterScore(int applicationId, const std::string& recruiter, const std::string& score,
                   const std::string& notes, std::string& err);
bool AdvanceApplication(int applicationId, const std::string& recruiter, std::string& err);
bool RejectApplication(int applicationId, const std::string& recruiter, std::string& err);
bool RecruiterReport(int kind, Table& t, std::string& err);

// Candidato
bool HasProfile(const std::string& user);
bool SaveMyProfile(const std::string& user, const std::string& name, const std::string& birth,
                   const std::string& phone, const std::string& email,
                   const std::string& address, std::string& err);
bool AddEducation(const std::string& user, const std::string& institution, const std::string& course,
                  const std::string& level, const std::string& start, const std::string& end,
                  std::string& err);
bool AddExperience(const std::string& user, const std::string& company, const std::string& role,
                   const std::string& start, const std::string& end,
                   const std::string& description, std::string& err);
bool MyDetails(const std::string& user, Table& info, Table& edu, Table& exp, std::string& err);
bool OpenVacancies(Table& t, std::string& err);
bool Apply(const std::string& user, int vacancyId, std::string& err);
bool MyApplications(const std::string& user, Table& t, std::string& err);