#pragma once
#include <mysql.h>
#include <list>
#include <string>
#include <vector>
#include <mutex>
#include <openssl/sha.h>

class CMySql {
public:
    CMySql();
    ~CMySql();
    bool ConnectMySql(const char* host, const char* user, const char* pwd, const char* db);
    std::list<std::string> SelectMySql(const char* sql, int nColumn);
    bool UpdateMySql(const char* sql);

    bool UpdateMySqlBind(const char* sql, const std::vector<std::string>& params);
    long long InsertMySqlBind(const char* sql, const std::vector<std::string>& params);
    std::list<std::string> SelectMySqlBind(const char* sql, int nColumn, const std::vector<std::string>& params);

    std::string hashPassword(const std::string& password);
    bool verifyPassword(const std::string& input, const std::string& stored);
private:
    static std::string sha256(const std::string& input);
    MYSQL* m_mysql;
    std::mutex m_mutex;
};
