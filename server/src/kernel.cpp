#include "kernel.h"
#include "protocol.h"
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <vector>
#include <unistd.h>
#include <sys/stat.h>
#include <ctime>

Kernel* Kernel::m_pkernel = new Kernel;

Kernel* Kernel::getInstance() {
    return m_pkernel;
}

void Kernel::init(INet* pNet, CMySql* pMySql) {
    m_pNet = pNet;
    m_pMySql = pMySql;
}

void Kernel::dealData(int clientId, const char* buf, int len) {
    (void)len;
    STRU_BASE* pBase = (STRU_BASE*)buf;
    switch (pBase->m_nType) {
    case _register_rq:
        registerRq(clientId, buf);
        break;
    case _login_rq:
        loginRq(clientId, buf);
        break;
    case _uploadfileinfo_rq:
        uploadFileInfoRq(clientId, buf);
        break;
    case _uploadfileblock_rq:
        uploadFileBlockRq(clientId, buf);
        break;
    case _getfilelist_rq:
        getFileListRq(clientId, buf);
        break;
    case _deletefile_rq:
        deleteFileRq(clientId, buf);
        break;
    case _selectfile_rq:
        selectFileRq(clientId, buf);
        break;
    case _sharelink_rq:
        shareLinkRq(clientId, buf);
        break;
    case _getlink_rq:
        getLinkRq(clientId, buf);
        break;
    case _downloadfileblock_rq:
        downloadFileBlockRq(clientId, buf);
        break;
    case _createfolder_rq:
        createFolderRq(clientId, buf);
        break;
    default:
        printf("Unknown protocol type: %d\n", pBase->m_nType);
        break;
    }
}

void Kernel::registerRq(int clientId, const char* buf) {
    STRU_REGISTER_RQ* pRq = (STRU_REGISTER_RQ*)buf;
    STRU_REGISTER_RS rs;
    rs.m_nResult = -1;
    rs.m_nUserId = -1;

    printf("[registerRq] user='%s' tel='%s'\n",
           pRq->m_szUser, pRq->m_szTel);

    std::string hashedPwd = m_pMySql->hashPassword(pRq->m_szPassword);

    int userId = (int)m_pMySql->InsertMySqlBind(
        "INSERT INTO user(u_tel, u_name, u_password) VALUES(?, ?, ?)",
        {pRq->m_szTel, pRq->m_szUser, hashedPwd});

    if (userId <= 0) {
        printf("[registerRq] INSERT failed (name may exist)\n");
        rs.m_nResult = _register_nameexist;
        m_pNet->sendData(clientId, (char*)&rs, sizeof(rs));
        return;
    }
    printf("[registerRq] inserted userId=%d\n", userId);

    if (userId > 0) {
        char dirPath[256];
        snprintf(dirPath, sizeof(dirPath), STORAGE_PATH "%d", userId);
        mkdir(dirPath, 0755);

        rs.m_nResult = 0;
        rs.m_nUserId = userId;
    } else {
        printf("[registerRq] ERROR: userId invalid\n");
    }

    m_pNet->sendData(clientId, (char*)&rs, sizeof(rs));
}

void Kernel::loginRq(int clientId, const char* buf) {
    STRU_LOGIN_RQ* pRq = (STRU_LOGIN_RQ*)buf;
    STRU_LOGIN_RS rs;

    printf("[loginRq] user='%s'\n", pRq->m_szUser);

    std::list<std::string> result = m_pMySql->SelectMySqlBind(
        "SELECT u_id, u_password FROM user WHERE u_name = ?",
        2, {pRq->m_szUser});
    printf("[loginRq] result count=%zu\n", result.size());

    if (result.empty()) {
        rs.m_nResult = _login_usernoexists;
        rs.m_nUserId = -1;
        strncpy(rs.m_szUser, pRq->m_szUser, 31);
        m_pNet->sendData(clientId, (char*)&rs, sizeof(rs));
        return;
    }

    auto it = result.begin();
    int userId = atoi(it->c_str());
    ++it;
    std::string dbPassword = *it;

    if (!m_pMySql->verifyPassword(pRq->m_szPassword, dbPassword)) {
        rs.m_nResult = _login_passworderr;
        rs.m_nUserId = -1;
    } else {
        rs.m_nResult = _login_success;
        rs.m_nUserId = userId;
    }
    strncpy(rs.m_szUser, pRq->m_szUser, 31);

    m_pNet->sendData(clientId, (char*)&rs, sizeof(rs));
}

void Kernel::uploadFileInfoRq(int clientId, const char* buf) {
    STRU_UPLOADFILEINFO_RQ* pRq = (STRU_UPLOADFILEINFO_RQ*)buf;
    STRU_UPLOADFILEINFO_RS rs;

    std::list<std::string> result = m_pMySql->SelectMySqlBind(
        "SELECT u_id, f_id FROM myview WHERE f_md5 = ?",
        2, {pRq->m_szFileMD5});
    int nTotal = (int)result.size() / 2;
    auto it = result.begin();

    int nSameFileId = 0;
    int nOtherFileId = 0;

    for (int i = 0; i < nTotal; i++) {
        int uid = atoi(it->c_str()); ++it;
        int fid = atoi(it->c_str()); ++it;
        if (uid == pRq->m_nUserId) {
            nSameFileId = fid;
        } else if (nOtherFileId == 0) {
            nOtherFileId = fid;
        }
    }

    if (nTotal == 0) {
        // normal - new file, need to upload
        char path[512];
        snprintf(path, sizeof(path), STORAGE_PATH "%d/", pRq->m_nUserId);
        mkdir(path, 0755);

        // Insert file record with bind
        char fileSizeStr[32];
        snprintf(fileSizeStr, sizeof(fileSizeStr), "%lld", (long long)pRq->m_nFileSize);

        std::string parentIdStr = pRq->m_nParentId > 0 ? std::to_string(pRq->m_nParentId) : "NULL";
        int newFileId = (int)m_pMySql->InsertMySqlBind(
            pRq->m_nParentId > 0
                ? "INSERT INTO file(f_name, f_size, f_path, f_md5, f_parent_id) VALUES(?, ?, '', ?, ?)"
                : "INSERT INTO file(f_name, f_size, f_path, f_md5) VALUES(?, ?, '', ?)",
            pRq->m_nParentId > 0
                ? std::vector<std::string>{pRq->m_szFileName, fileSizeStr, pRq->m_szFileMD5, parentIdStr}
                : std::vector<std::string>{pRq->m_szFileName, fileSizeStr, pRq->m_szFileMD5});

        if (newFileId <= 0) {
            rs.m_nResult = -1;
            m_pNet->sendData(clientId, (char*)&rs, sizeof(rs));
            return;
        }

        // Update path with file ID
        snprintf(path, sizeof(path), STORAGE_PATH "%d/%d_%s",
            pRq->m_nUserId, newFileId, pRq->m_szFileName);
        m_pMySql->UpdateMySqlBind(
            "UPDATE file SET f_path = ? WHERE f_id = ?",
            {path, std::to_string(newFileId)});

        // Add user_file mapping
        m_pMySql->UpdateMySqlBind(
            "INSERT INTO user_file(u_id, f_id) VALUES(?, ?)",
            {std::to_string(pRq->m_nUserId), std::to_string(newFileId)});

        // Create empty physical file
        FILE* fp = fopen(path, "wb");
        if (fp) fclose(fp);

        // Create fileInfo for tracking upload progress
        fileInfo* pInfo = new fileInfo;
        pInfo->pFile = fopen(path, "ab");
        pInfo->fileId = newFileId;
        pInfo->filePos = 0;
        pInfo->fileSize = pRq->m_nFileSize;
        pInfo->userId = pRq->m_nUserId;
        strncpy(pInfo->md5, pRq->m_szFileMD5, 44);

        {
            std::lock_guard<std::mutex> lock(m_mutex);
            m_mapFileList[newFileId] = pInfo;
        }

        rs.m_nResult = enFileStatus::normal;
        rs.m_nFileId = newFileId;
        rs.m_nFilePos = 0;

    } else if (nSameFileId > 0) {
        // File exists for this user
        std::lock_guard<std::mutex> lock(m_mutex);
        auto fit = m_mapFileList.find(nSameFileId);
        if (fit != m_mapFileList.end()) {
            // continue_ - resume upload (in memory)
            rs.m_nResult = enFileStatus::continue_;
            rs.m_nFileId = nSameFileId;
            rs.m_nFilePos = fit->second->filePos;
        } else {
            // Check database for persisted upload status
            long long pos = getUploadPos(pRq->m_nUserId, nSameFileId);
            if (pos > 0) {
                // Resume from DB - get file info and create fileInfo
                std::list<std::string> fileResult = m_pMySql->SelectMySqlBind(
                    "SELECT f_path, f_size FROM file WHERE f_id = ?",
                    2, {std::to_string(nSameFileId)});
                if (fileResult.size() >= 2) {
                    auto fit2 = fileResult.begin();
                    std::string f_path = *fit2; ++fit2;
                    long long f_size = atoll(fit2->c_str());

                    fileInfo* pInfo = new fileInfo;
                    pInfo->pFile = fopen(f_path.c_str(), "ab");
                    pInfo->fileId = nSameFileId;
                    pInfo->filePos = pos;
                    pInfo->fileSize = f_size;
                    pInfo->userId = pRq->m_nUserId;
                    strncpy(pInfo->md5, pRq->m_szFileMD5, 44);

                    m_mapFileList[nSameFileId] = pInfo;

                    rs.m_nResult = enFileStatus::continue_;
                    rs.m_nFileId = nSameFileId;
                    rs.m_nFilePos = pos;
                } else {
                    rs.m_nResult = enFileStatus::repeat;
                    rs.m_nFileId = nSameFileId;
                    rs.m_nFilePos = 0;
                }
            } else {
                // repeat - already uploaded
                rs.m_nResult = enFileStatus::repeat;
                rs.m_nFileId = nSameFileId;
                rs.m_nFilePos = 0;
            }
        }
    } else {
        // flash - another user already uploaded, just link
        m_pMySql->UpdateMySqlBind(
            "INSERT INTO user_file(u_id, f_id) VALUES(?, ?)",
            {std::to_string(pRq->m_nUserId), std::to_string(nOtherFileId)});

        m_pMySql->UpdateMySqlBind(
            "UPDATE file SET f_count = f_count + 1 WHERE f_id = ?",
            {std::to_string(nOtherFileId)});

        rs.m_nResult = enFileStatus::flash;
        rs.m_nFileId = nOtherFileId;
        rs.m_nFilePos = 0;
    }

    m_pNet->sendData(clientId, (char*)&rs, sizeof(rs));
}

void Kernel::uploadFileBlockRq(int clientId, const char* buf) {
    STRU_UPLOADFILEBLOCK_RQ* pRq = (STRU_UPLOADFILEBLOCK_RQ*)buf;
    STRU_UPLOADFILEBLOCK_RS rs;
    rs.m_nResult = -1;

    std::lock_guard<std::mutex> lock(m_mutex);
    auto it = m_mapFileList.find(pRq->m_nFileId);
    if (it != m_mapFileList.end()) {
        fileInfo* pFile = it->second;
        long long remaining = pFile->fileSize - pFile->filePos;
        long long writeSize = (remaining < BLOCK_SIZE) ? remaining : BLOCK_SIZE;

        if (writeSize > 0) {
            fwrite(pRq->m_szBuf, 1, writeSize, pFile->pFile);
            pFile->filePos += writeSize;
            saveUploadStatus(pFile->userId, pFile->fileId,
                pFile->filePos, pFile->fileSize, pFile->md5);
        }

        if (pFile->filePos >= pFile->fileSize) {
            fclose(pFile->pFile);
            pFile->pFile = nullptr;
            removeUploadStatus(pFile->userId, pFile->fileId);
            delete pFile;
            m_mapFileList.erase(it);
            printf("Upload complete: fileId=%lld\n", (long long)pRq->m_nFileId);
        }
        rs.m_nResult = 0;
    }

    m_pNet->sendData(clientId, (char*)&rs, sizeof(rs));
}

void Kernel::getFileListRq(int clientId, const char* buf) {
    STRU_GETFILELIST_RQ* pRq = (STRU_GETFILELIST_RQ*)buf;

    std::list<std::string> result = m_pMySql->SelectMySqlBind(
        "SELECT f_id, f_name, f_size, f_uploadtime, f_type FROM myview WHERE u_id = ?",
        5, {std::to_string(pRq->m_nUserId)});
    int count = (int)result.size() / 5;
    auto it = result.begin();

    if (count == 0) {
        STRU_GETFILELIST_RS rs;
        std::memset(&rs, 0, sizeof(rs));
        rs.m_nType = _getfilelist_rs;
        rs.m_nCount = 0;
        m_pNet->sendData(clientId, (char*)&rs, sizeof(rs));
    }

    for (int i = 0; i < count; i++) {
        STRU_GETFILELIST_RS rs;
        std::memset(&rs, 0, sizeof(rs));
        rs.m_nType = _getfilelist_rs;
        rs.m_nCount = count;
        rs.m_nFileId = atoi(it->c_str()); ++it;
        strncpy(rs.m_szFileName, it->c_str(), FILENAME_MAX - 1); ++it;
        rs.m_nFileSize = atoll(it->c_str()); ++it;
        strncpy(rs.m_szUploadTime, it->c_str(), 31); ++it;
        rs.m_nFileType = atoi(it->c_str()); ++it;

        m_pNet->sendData(clientId, (char*)&rs, sizeof(rs));
    }
}

void Kernel::createFolderRq(int clientId, const char* buf) {
    STRU_CREATEFOLDER_RQ* pRq = (STRU_CREATEFOLDER_RQ*)buf;
    STRU_CREATEFOLDER_RS rs;
    std::memset(&rs, 0, sizeof(rs));
    rs.m_nType = _createfolder_rs;

    std::string parentStr = pRq->m_nParentId > 0 ? std::to_string(pRq->m_nParentId) : "NULL";

    int folderId = (int)m_pMySql->InsertMySqlBind(
        pRq->m_nParentId > 0
            ? "INSERT INTO file(f_name, f_size, f_path, f_md5, f_type, f_parent_id) VALUES(?, 0, '', '', 1, ?)"
            : "INSERT INTO file(f_name, f_size, f_path, f_md5, f_type) VALUES(?, 0, '', '', 1)",
        pRq->m_nParentId > 0
            ? std::vector<std::string>{pRq->m_szFolderName, parentStr}
            : std::vector<std::string>{pRq->m_szFolderName});

    if (folderId <= 0) {
        rs.m_nResult = -1;
        m_pNet->sendData(clientId, (char*)&rs, sizeof(rs));
        return;
    }

    m_pMySql->UpdateMySqlBind(
        "INSERT INTO user_file(u_id, f_id) VALUES(?, ?)",
        {std::to_string(pRq->m_nUserId), std::to_string(folderId)});

    rs.m_nResult = 0;
    rs.m_nFolderId = folderId;
    m_pNet->sendData(clientId, (char*)&rs, sizeof(rs));
}

void Kernel::deleteFileRq(int clientId, const char* buf) {
    STRU_DELETEFILE_RQ* pRq = (STRU_DELETEFILE_RQ*)buf;
    STRU_DELETEFILE_RS rs;

    std::list<std::string> result = m_pMySql->SelectMySqlBind(
        "SELECT f_count, f_path FROM file WHERE f_id = ?",
        2, {std::to_string(pRq->m_nFileId)});

    if (result.size() < 2) {
        rs.m_nResult = -1;
        m_pNet->sendData(clientId, (char*)&rs, sizeof(rs));
        return;
    }

    auto it = result.begin();
    int f_count = atoi(it->c_str()); ++it;
    std::string f_path = *it;

    // Delete user_file mapping
    m_pMySql->UpdateMySqlBind(
        "DELETE FROM user_file WHERE u_id = ? AND f_id = ?",
        {std::to_string(pRq->m_nUserId), std::to_string(pRq->m_nFileId)});

    if (f_count <= 1) {
        // Last reference - delete file record and physical file
        m_pMySql->UpdateMySqlBind(
            "DELETE FROM file WHERE f_id = ?",
            {std::to_string(pRq->m_nFileId)});

        if (!f_path.empty()) {
            unlink(f_path.c_str());
        }
        printf("File deleted: id=%d path=%s\n", pRq->m_nFileId, f_path.c_str());
    } else {
        // Multiple references - just decrement count
        m_pMySql->UpdateMySqlBind(
            "UPDATE file SET f_count = f_count - 1 WHERE f_id = ?",
            {std::to_string(pRq->m_nFileId)});
    }

    rs.m_nResult = 0;
    m_pNet->sendData(clientId, (char*)&rs, sizeof(rs));
}

void Kernel::selectFileRq(int clientId, const char* buf) {
    STRU_SELECTFILE_RQ* pRq = (STRU_SELECTFILE_RQ*)buf;

    std::string likePattern = std::string("%") + pRq->m_szKey + "%";
    std::list<std::string> result = m_pMySql->SelectMySqlBind(
        "SELECT f_name, f_size, f_uploadtime FROM myview WHERE u_id = ? AND f_name LIKE ?",
        3, {std::to_string(pRq->m_nUserId), likePattern});
    int count = (int)result.size() / 3;
    auto it = result.begin();

    for (int i = 0; i < count; i++) {
        STRU_SELECTFILE_RS rs;
        rs.m_nCount = count;
        strncpy(rs.m_szFileName, it->c_str(), FILENAME_MAX - 1); ++it;
        rs.m_nFileSize = atoll(it->c_str()); ++it;
        strncpy(rs.m_szUploadTime, it->c_str(), 31); ++it;

        m_pNet->sendData(clientId, (char*)&rs, sizeof(rs));
    }
}

void Kernel::shareLinkRq(int clientId, const char* buf) {
    STRU_SHARELINK_RQ* pRq = (STRU_SHARELINK_RQ*)buf;
    STRU_SHARELINK_RS rs;

    const char charset[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
    char code[9] = {0};
    for (int i = 0; i < 4; i++) {
        code[i] = charset[rand() % 36];
    }

    if (m_pMySql->UpdateMySqlBind(
        "INSERT INTO user_shared(u_id, f_id, code) VALUES(?, ?, ?)",
        {std::to_string(pRq->m_nUserId), std::to_string(pRq->m_nFileId), code})) {
        rs.m_nResult = 0;
        strncpy(rs.m_szFileName, pRq->m_szFileName, FILENAME_MAX - 1);
        strncpy(rs.m_szCode, code, 7);
    } else {
        rs.m_nResult = -1;
    }

    m_pNet->sendData(clientId, (char*)&rs, sizeof(rs));
}

void Kernel::getLinkRq(int clientId, const char* buf) {
    STRU_GETLINK_RQ* pRq = (STRU_GETLINK_RQ*)buf;
    STRU_GETLINK_RS rs;

    std::list<std::string> result = m_pMySql->SelectMySqlBind(
        "SELECT u_id, f_id FROM user_shared WHERE code = ?",
        2, {pRq->m_szCode});

    if (result.size() < 2) {
        rs.m_nResult = -1;
        m_pNet->sendData(clientId, (char*)&rs, sizeof(rs));
        return;
    }

    auto it = result.begin();
    int ownerId = atoi(it->c_str()); ++it;
    int f_id = atoi(it->c_str());

    if (ownerId == pRq->m_nUserId) {
        // Cannot extract own shared file
        rs.m_nResult = -1;
        m_pNet->sendData(clientId, (char*)&rs, sizeof(rs));
        return;
    }

    // Add user_file mapping
    m_pMySql->UpdateMySqlBind(
        "INSERT INTO user_file(u_id, f_id) VALUES(?, ?)",
        {std::to_string(pRq->m_nUserId), std::to_string(f_id)});

    // Increment reference count
    m_pMySql->UpdateMySqlBind(
        "UPDATE file SET f_count = f_count + 1 WHERE f_id = ?",
        {std::to_string(f_id)});

    // Get file info
    std::list<std::string> fileInfo = m_pMySql->SelectMySqlBind(
        "SELECT f_name, f_size FROM file WHERE f_id = ?",
        2, {std::to_string(f_id)});

    if (fileInfo.size() >= 2) {
        auto it2 = fileInfo.begin();
        rs.m_nResult = 0;
        rs.m_nFileId = f_id;
        strncpy(rs.m_szFileName, it2->c_str(), FILENAME_MAX - 1); ++it2;
        rs.m_nFileSize = atoll(it2->c_str());
    } else {
        rs.m_nResult = -1;
    }

    m_pNet->sendData(clientId, (char*)&rs, sizeof(rs));
}

void Kernel::downloadFileBlockRq(int clientId, const char* buf) {
    STRU_DOWNLOADFILEBLOCK_RQ* pRq = (STRU_DOWNLOADFILEBLOCK_RQ*)buf;

    std::list<std::string> result = m_pMySql->SelectMySqlBind(
        "SELECT f_path, f_size FROM file WHERE f_id = ?",
        2, {std::to_string(pRq->m_nFileId)});

    if (result.size() < 2) {
        return;
    }

    auto it = result.begin();
    std::string f_path = *it; ++it;
    long long f_size = atoll(it->c_str());

    FILE* fp = fopen(f_path.c_str(), "rb");
    if (!fp) {
        printf("Failed to open file for download: %s\n", f_path.c_str());
        return;
    }

    if (pRq->m_nResumePos > 0)
        fseek(fp, pRq->m_nResumePos, SEEK_SET);

    long long filePos = pRq->m_nResumePos;
    while (filePos < f_size) {
        STRU_DOWNLOADFILEBLOCK_RS rs;
        rs.m_nResult = 0;
        rs.m_nFilePos = filePos;
        rs.m_nFileSize = f_size;

        long long toRead = (f_size - filePos < BLOCK_SIZE) ? (f_size - filePos) : BLOCK_SIZE;
        size_t nRead = fread(rs.m_szBuf, 1, toRead, fp);

        if (nRead <= 0) break;

        m_pNet->sendData(clientId, (char*)&rs, sizeof(rs));
        filePos += nRead;
    }

    fclose(fp);
}

void Kernel::saveUploadStatus(int userId, int fileId, long long filePos, long long fileSize, const char* md5) {
    m_pMySql->UpdateMySqlBind(
        "INSERT INTO upload_status(u_id, f_id, filepos, filesize, md5) "
        "VALUES(?, ?, ?, ?, ?) ON DUPLICATE KEY UPDATE "
        "filepos=VALUES(filepos), filesize=VALUES(filesize), md5=VALUES(md5)",
        {std::to_string(userId), std::to_string(fileId),
         std::to_string(filePos), std::to_string(fileSize),
         md5 ? md5 : ""});
}

void Kernel::removeUploadStatus(int userId, int fileId) {
    m_pMySql->UpdateMySqlBind(
        "DELETE FROM upload_status WHERE u_id = ? AND f_id = ?",
        {std::to_string(userId), std::to_string(fileId)});
}

long long Kernel::getUploadPos(int userId, int fileId) {
    std::list<std::string> result = m_pMySql->SelectMySqlBind(
        "SELECT filepos FROM upload_status WHERE u_id = ? AND f_id = ?",
        1, {std::to_string(userId), std::to_string(fileId)});
    if (result.empty())
        return 0;
    return atoll(result.front().c_str());
}
