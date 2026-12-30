#pragma once
#include <string>
#include <vector>

struct UserInfo {
    int id;
    std::string username;
    std::string profile;
    bool active;
};

bool CreateAccount(const std::string& username, const std::string& password,
                   const std::string& profile, std::string& error);

bool CreateCandidateAccount(const std::string& username,
                            const std::string& password,
                            std::string& error);

bool LoginUser(const std::string& username, const std::string& password,
               std::string& profile, std::string& error);

bool ListUsers(std::vector<UserInfo>& users, std::string& error);

bool SetUserActive(int id, bool active, std::string& error);