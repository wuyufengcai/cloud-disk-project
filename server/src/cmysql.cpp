#include "cmysql.h"
#include <cstdio>
#include <cstring>
#include <cstdlib>

CMySql::CMySql() {
    m_mysql = mysql_init(nullptr);
}

CMySql::~CMySql() {
    if (m_mysql) {
        mysql_close(m_mysql);
    }
}

bool CMySql::ConnectMySql(const char* host, const char* user, const char* pwd, const char* db) {
    std::lock_guard<std::mutex> lock(m_mutex);
    if (!mysql_real_connect(m_mysql, host, user, pwd, db, 3306, nullptr, 0)) {
        printf("MySQL connect error: %s\n", mysql_error(m_mysql));
        return false;
    }
    mysql_set_character_set(m_mysql, "utf8");
    printf("MySQL connected: %s@%s/%s\n", user, host, db);
    return true;
}

std::list<std::string> CMySql::SelectMySql(const char* sql, int nColumn) {
    std::lock_guard<std::mutex> lock(m_mutex);
    std::list<std::string> result;

    if (mysql_query(m_mysql, sql)) {
        printf("MySQL query error: %s\nSQL: %s\n", mysql_error(m_mysql), sql);
        return result;
    }

    MYSQL_RES* res = mysql_store_result(m_mysql);
    if (!res) {
        printf("MySQL store result error: %s\n", mysql_error(m_mysql));
        return result;
    }

    MYSQL_ROW row;
    while ((row = mysql_fetch_row(res))) {
        unsigned long* lengths = mysql_fetch_lengths(res);
        for (int i = 0; i < nColumn; i++) {
            if (row[i]) {
                result.push_back(std::string(row[i], lengths[i]));
            } else {
                result.push_back("");
            }
        }
    }

    mysql_free_result(res);
    return result;
}

bool CMySql::UpdateMySql(const char* sql) {
    std::lock_guard<std::mutex> lock(m_mutex);
    if (mysql_query(m_mysql, sql)) {
        printf("MySQL update error: %s\nSQL: %s\n", mysql_error(m_mysql), sql);
        return false;
    }
    return true;
}

std::string CMySql::sha256(const std::string& input) {
    unsigned char hash[SHA256_DIGEST_LENGTH];
    SHA256((unsigned char*)input.data(), input.size(), hash);
    char buf[65];
    for (int i = 0; i < SHA256_DIGEST_LENGTH; i++)
        sprintf(buf + i * 2, "%02x", hash[i]);
    return std::string(buf, 64);
}

std::string CMySql::hashPassword(const std::string& password) {
    static const char chars[] = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
    std::string salt;
    for (int i = 0; i < 16; i++)
        salt += chars[rand() % 62];
    std::string hash = sha256(salt + password);
    return salt + ":" + hash;
}

bool CMySql::verifyPassword(const std::string& input, const std::string& stored) {
    size_t colon = stored.find(':');
    if (colon == std::string::npos || colon != 16)
        return false;
    std::string salt = stored.substr(0, 16);
    std::string storedHash = stored.substr(17);
    std::string computedHash = sha256(salt + input);
    return computedHash == storedHash;
}

long long CMySql::InsertMySqlBind(const char* sql, const std::vector<std::string>& params) {
    std::lock_guard<std::mutex> lock(m_mutex);
    MYSQL_STMT* stmt = mysql_stmt_init(m_mysql);
    if (!stmt) return -1;
    if (mysql_stmt_prepare(stmt, sql, strlen(sql))) {
        printf("MySQL stmt prepare error: %s\nSQL: %s\n", mysql_error(m_mysql), sql);
        mysql_stmt_close(stmt);
        return -1;
    }
    std::vector<MYSQL_BIND> bind(params.size());
    std::vector<unsigned long> lengths(params.size());
    for (size_t i = 0; i < params.size(); i++) {
        memset(&bind[i], 0, sizeof(MYSQL_BIND));
        bind[i].buffer_type = MYSQL_TYPE_STRING;
        bind[i].buffer = (void*)params[i].data();
        bind[i].buffer_length = params[i].size();
        lengths[i] = params[i].size();
        bind[i].length = &lengths[i];
    }
    if (!bind.empty() && mysql_stmt_bind_param(stmt, bind.data())) {
        printf("MySQL stmt bind error: %s\n", mysql_error(m_mysql));
        mysql_stmt_close(stmt);
        return -1;
    }
    if (mysql_stmt_execute(stmt)) {
        printf("MySQL stmt execute error: %s\nSQL: %s\n", mysql_error(m_mysql), sql);
        mysql_stmt_close(stmt);
        return -1;
    }
    long long id = (long long)mysql_stmt_insert_id(stmt);
    mysql_stmt_close(stmt);
    return id;
}

bool CMySql::UpdateMySqlBind(const char* sql, const std::vector<std::string>& params) {
    std::lock_guard<std::mutex> lock(m_mutex);
    MYSQL_STMT* stmt = mysql_stmt_init(m_mysql);
    if (!stmt) return false;
    if (mysql_stmt_prepare(stmt, sql, strlen(sql))) {
        printf("MySQL stmt prepare error: %s\nSQL: %s\n", mysql_error(m_mysql), sql);
        mysql_stmt_close(stmt);
        return false;
    }
    std::vector<MYSQL_BIND> bind(params.size());
    std::vector<unsigned long> lengths(params.size());
    for (size_t i = 0; i < params.size(); i++) {
        memset(&bind[i], 0, sizeof(MYSQL_BIND));
        bind[i].buffer_type = MYSQL_TYPE_STRING;
        bind[i].buffer = (void*)params[i].data();
        bind[i].buffer_length = params[i].size();
        lengths[i] = params[i].size();
        bind[i].length = &lengths[i];
    }
    if (!bind.empty() && mysql_stmt_bind_param(stmt, bind.data())) {
        printf("MySQL stmt bind error: %s\n", mysql_error(m_mysql));
        mysql_stmt_close(stmt);
        return false;
    }
    bool ok = mysql_stmt_execute(stmt) == 0;
    if (!ok)
        printf("MySQL stmt execute error: %s\nSQL: %s\n", mysql_error(m_mysql), sql);
    mysql_stmt_close(stmt);
    return ok;
}

std::list<std::string> CMySql::SelectMySqlBind(const char* sql, int nColumn, const std::vector<std::string>& params) {
    std::lock_guard<std::mutex> lock(m_mutex);
    std::list<std::string> result;

    MYSQL_STMT* stmt = mysql_stmt_init(m_mysql);
    if (!stmt) return result;
    if (mysql_stmt_prepare(stmt, sql, strlen(sql))) {
        printf("MySQL stmt prepare error: %s\nSQL: %s\n", mysql_error(m_mysql), sql);
        mysql_stmt_close(stmt);
        return result;
    }
    std::vector<MYSQL_BIND> bind(params.size());
    std::vector<unsigned long> lengths(params.size());
    for (size_t i = 0; i < params.size(); i++) {
        memset(&bind[i], 0, sizeof(MYSQL_BIND));
        bind[i].buffer_type = MYSQL_TYPE_STRING;
        bind[i].buffer = (void*)params[i].data();
        bind[i].buffer_length = params[i].size();
        lengths[i] = params[i].size();
        bind[i].length = &lengths[i];
    }
    if (!bind.empty() && mysql_stmt_bind_param(stmt, bind.data())) {
        printf("MySQL stmt bind error: %s\n", mysql_error(m_mysql));
        mysql_stmt_close(stmt);
        return result;
    }
    if (mysql_stmt_execute(stmt)) {
        printf("MySQL stmt execute error: %s\nSQL: %s\n", mysql_error(m_mysql), sql);
        mysql_stmt_close(stmt);
        return result;
    }
    MYSQL_RES* res = mysql_stmt_result_metadata(stmt);
    if (!res) {
        mysql_stmt_close(stmt);
        return result;
    }
    MYSQL_ROW row;
    while ((row = mysql_fetch_row(res))) {
        (void)row;
    }
    mysql_free_result(res);

    // Use mysql_stmt_store_result for fetching
    if (mysql_stmt_store_result(stmt)) {
        printf("MySQL stmt store result error: %s\n", mysql_error(m_mysql));
        mysql_stmt_close(stmt);
        return result;
    }

    MYSQL_BIND* resultBind = new MYSQL_BIND[nColumn];
    std::vector<std::vector<char>> buffers(nColumn);
    std::vector<unsigned long> actualLengths(nColumn);
    bool* isNull = new bool[nColumn]();

    for (int i = 0; i < nColumn; i++) {
        memset(&resultBind[i], 0, sizeof(MYSQL_BIND));
        buffers[i].resize(1024);
        resultBind[i].buffer_type = MYSQL_TYPE_STRING;
        resultBind[i].buffer = buffers[i].data();
        resultBind[i].buffer_length = 1024;
        resultBind[i].length = &actualLengths[i];
        resultBind[i].is_null = &isNull[i];
    }

    if (mysql_stmt_bind_result(stmt, resultBind)) {
        printf("MySQL stmt bind result error: %s\n", mysql_error(m_mysql));
        delete[] resultBind;
        delete[] isNull;
        mysql_stmt_close(stmt);
        return result;
    }

    while (mysql_stmt_fetch(stmt) == 0) {
        for (int i = 0; i < nColumn; i++) {
            if (isNull[i]) {
                result.push_back("");
            } else {
                result.push_back(std::string(buffers[i].data(), actualLengths[i]));
            }
        }
    }

    delete[] resultBind;
    delete[] isNull;
    mysql_stmt_close(stmt);
    return result;
}
