#pragma once
#pragma pack(1)

enum enType {
    _register_rq          = 1,
    _register_rs          = 2,
    _login_rq             = 3,
    _login_rs             = 4,
    _uploadfileinfo_rq    = 5,
    _uploadfileinfo_rs    = 6,
    _uploadfileblock_rq   = 7,
    _uploadfileblock_rs   = 8,
    _getfilelist_rq       = 9,
    _getfilelist_rs       = 10,
    _deletefile_rq        = 11,
    _deletefile_rs        = 12,
    _selectfile_rq        = 13,
    _selectfile_rs        = 14,
    _sharelink_rq         = 15,
    _sharelink_rs         = 16,
    _getlink_rq           = 17,
    _getlink_rs           = 18,
    _downloadfileblock_rq = 19,
    _downloadfileblock_rs = 20,
    _register_nameexist   = 21,
    _login_usernoexists   = 22,
    _login_passworderr    = 23,
    _login_success        = 24,
    _createfolder_rq      = 24,
    _createfolder_rs      = 25,
    _heartbeat_rq         = 100,
    _heartbeat_rs         = 101,
};

enum enFileStatus {
    normal   = 0,
    flash    = 1,
    continue_= 2,
    repeat   = 3,
};

#define STRU_BASE_TYPE char
#ifdef FILENAME_MAX
#undef FILENAME_MAX
#endif
#define FILENAME_MAX 256
#define MD5_LEN 33
#define BLOCK_SIZE 65536
#define MAX_SHOW 15

struct STRU_BASE {
    STRU_BASE_TYPE m_nType;
};

struct STRU_REGISTER_RQ : public STRU_BASE {
    char m_szUser[32];
    char m_szPassword[128];
    char m_szTel[16];
    STRU_REGISTER_RQ() { m_nType = _register_rq; }
};

struct STRU_REGISTER_RS : public STRU_BASE {
    int  m_nResult;
    int  m_nUserId;
    STRU_REGISTER_RS() { m_nType = _register_rs; }
};

struct STRU_LOGIN_RQ : public STRU_BASE {
    char m_szUser[32];
    char m_szPassword[128];
    STRU_LOGIN_RQ() { m_nType = _login_rq; }
};

struct STRU_LOGIN_RS : public STRU_BASE {
    int  m_nResult;
    int  m_nUserId;
    char m_szUser[32];
    STRU_LOGIN_RS() { m_nType = _login_rs; }
};

struct STRU_UPLOADFILEINFO_RQ : public STRU_BASE {
    int         m_nUserId;
    int         m_nParentId;
    char        m_szFileName[FILENAME_MAX];
    long long   m_nFileSize;
    char        m_szFileMD5[MD5_LEN];
    STRU_UPLOADFILEINFO_RQ() { m_nType = _uploadfileinfo_rq; }
};

struct STRU_UPLOADFILEINFO_RS : public STRU_BASE {
    int         m_nResult;
    int         m_nFileId;
    long long   m_nFilePos;
    STRU_UPLOADFILEINFO_RS() { m_nType = _uploadfileinfo_rs; }
};

struct STRU_UPLOADFILEBLOCK_RQ : public STRU_BASE {
    int         m_nUserId;
    int         m_nFileId;
    long long   m_nFilePos;
    char        m_szBuf[BLOCK_SIZE];
    STRU_UPLOADFILEBLOCK_RQ() { m_nType = _uploadfileblock_rq; }
};

struct STRU_UPLOADFILEBLOCK_RS : public STRU_BASE {
    int m_nResult;
    STRU_UPLOADFILEBLOCK_RS() { m_nType = _uploadfileblock_rs; }
};

struct STRU_GETFILELIST_RQ : public STRU_BASE {
    int m_nUserId;
    STRU_GETFILELIST_RQ() { m_nType = _getfilelist_rq; }
};

struct STRU_GETFILELIST_RS : public STRU_BASE {
    int         m_nCount;
    char        m_szFileName[FILENAME_MAX];
    long long   m_nFileSize;
    char        m_szUploadTime[32];
    int         m_nFileId;
    int         m_nFileType;
    STRU_GETFILELIST_RS() { m_nType = _getfilelist_rs; }
};

struct STRU_DELETEFILE_RQ : public STRU_BASE {
    int  m_nUserId;
    int  m_nFileId;
    char m_szFileName[FILENAME_MAX];
    STRU_DELETEFILE_RQ() { m_nType = _deletefile_rq; }
};

struct STRU_DELETEFILE_RS : public STRU_BASE {
    int m_nResult;
    STRU_DELETEFILE_RS() { m_nType = _deletefile_rs; }
};

struct STRU_SELECTFILE_RQ : public STRU_BASE {
    int  m_nUserId;
    char m_szKey[64];
    STRU_SELECTFILE_RQ() { m_nType = _selectfile_rq; }
};

struct STRU_SELECTFILE_RS : public STRU_BASE {
    int         m_nCount;
    char        m_szFileName[FILENAME_MAX];
    long long   m_nFileSize;
    char        m_szUploadTime[32];
    STRU_SELECTFILE_RS() { m_nType = _selectfile_rs; }
};

struct STRU_SHARELINK_RQ : public STRU_BASE {
    int  m_nUserId;
    int  m_nFileId;
    char m_szFileName[FILENAME_MAX];
    STRU_SHARELINK_RQ() { m_nType = _sharelink_rq; }
};

struct STRU_SHARELINK_RS : public STRU_BASE {
    int  m_nResult;
    char m_szFileName[FILENAME_MAX];
    char m_szCode[8];
    STRU_SHARELINK_RS() { m_nType = _sharelink_rs; }
};

struct STRU_GETLINK_RQ : public STRU_BASE {
    int  m_nUserId;
    char m_szCode[8];
    STRU_GETLINK_RQ() { m_nType = _getlink_rq; }
};

struct STRU_GETLINK_RS : public STRU_BASE {
    int  m_nResult;
    int  m_nFileId;
    char m_szFileName[FILENAME_MAX];
    long long m_nFileSize;
    STRU_GETLINK_RS() { m_nType = _getlink_rs; }
};

struct STRU_CREATEFOLDER_RQ : public STRU_BASE {
    int  m_nUserId;
    int  m_nParentId;
    char m_szFolderName[FILENAME_MAX];
    STRU_CREATEFOLDER_RQ() { m_nType = _createfolder_rq; }
};

struct STRU_CREATEFOLDER_RS : public STRU_BASE {
    int m_nResult;
    int m_nFolderId;
    STRU_CREATEFOLDER_RS() { m_nType = _createfolder_rs; }
};

struct STRU_HEARTBEAT_RQ : public STRU_BASE {
    STRU_HEARTBEAT_RQ() { m_nType = _heartbeat_rq; }
};

struct STRU_HEARTBEAT_RS : public STRU_BASE {
    STRU_HEARTBEAT_RS() { m_nType = _heartbeat_rs; }
};

struct STRU_DOWNLOADFILEBLOCK_RQ : public STRU_BASE {
    int         m_nUserId;
    int         m_nFileId;
    long long   m_nResumePos;
    char        m_szFileName[FILENAME_MAX];
    STRU_DOWNLOADFILEBLOCK_RQ() { m_nType = _downloadfileblock_rq; }
};

struct STRU_DOWNLOADFILEBLOCK_RS : public STRU_BASE {
    int         m_nResult;
    long long   m_nFilePos;
    long long   m_nFileSize;
    char        m_szBuf[BLOCK_SIZE];
    STRU_DOWNLOADFILEBLOCK_RS() { m_nType = _downloadfileblock_rs; }
};

#pragma pack()
