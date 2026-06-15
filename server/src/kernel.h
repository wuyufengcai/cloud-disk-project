#pragma once
#include "inet.h"
#include "cmysql.h"
#include <unordered_map>
#include <mutex>
#include <cstdio>

#define STORAGE_PATH "/disk/"

struct fileInfo {
    FILE* pFile;
    long long fileId;
    long long filePos;
    long long fileSize;
    long long userId;
    char md5[45];
};

class Kernel {
public:
    static Kernel* getInstance();
    void init(INet* pNet, CMySql* pMySql);
    void dealData(int clientId, const char* buf, int len);
private:
    Kernel() {}
    static Kernel* m_pkernel;
    INet* m_pNet;
    CMySql* m_pMySql;
    std::unordered_map<int, fileInfo*> m_mapFileList;
    std::mutex m_mutex;

    void registerRq(int clientId, const char* buf);
    void loginRq(int clientId, const char* buf);
    void uploadFileInfoRq(int clientId, const char* buf);
    void uploadFileBlockRq(int clientId, const char* buf);
    void getFileListRq(int clientId, const char* buf);
    void deleteFileRq(int clientId, const char* buf);
    void selectFileRq(int clientId, const char* buf);
    void shareLinkRq(int clientId, const char* buf);
    void getLinkRq(int clientId, const char* buf);
    void downloadFileBlockRq(int clientId, const char* buf);
    void createFolderRq(int clientId, const char* buf);

    void saveUploadStatus(int userId, int fileId, long long filePos, long long fileSize, const char* md5);
    void removeUploadStatus(int userId, int fileId);
    long long getUploadPos(int userId, int fileId);
};
