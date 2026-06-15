#include "kernel.h"
#include "tcpnet.h"
#include "protocol.h"

Kernel::Kernel(QObject* parent)
    : QObject(parent)
    , m_pTcp(nullptr)
{
}

Kernel::~Kernel()
{
    if (m_pTcp) {
        m_pTcp->closeServer();
        delete m_pTcp;
        m_pTcp = nullptr;
    }
}

void Kernel::init(const char* ip, unsigned short port)
{
    m_pTcp = new TCPNet(this);
    m_pTcp->connectServer(ip, port);
}

bool Kernel::sendData(char* buf, int len)
{
    return m_pTcp ? m_pTcp->sendData(buf, len) : false;
}

bool Kernel::isConnected() const
{
    return m_pTcp && m_pTcp->isConnected();
}

void Kernel::dealData(char* buf, int len)
{
    if (!buf || len < 1)
        return;

    STRU_BASE* pBase = (STRU_BASE*)buf;

    switch (pBase->m_nType) {
    case _register_rs: {
        STRU_REGISTER_RS* p = (STRU_REGISTER_RS*)buf;
        emit signalRegister(p->m_nResult, p->m_nUserId);
        break;
    }
    case _register_nameexist: {
        emit signalRegister(-1, 0);
        break;
    }
    case _login_rs: {
        STRU_LOGIN_RS* p = (STRU_LOGIN_RS*)buf;
        emit signalLogin(p->m_nResult,
                         p->m_nUserId,
                         QString::fromUtf8(p->m_szUser));
        break;
    }
    case _login_usernoexists: {
        emit signalLogin(-1, 0, QString());
        break;
    }
    case _login_passworderr: {
        emit signalLogin(-2, 0, QString());
        break;
    }
    case _login_success: {
        emit signalLogin(0, 0, QString());
        break;
    }
    case _uploadfileinfo_rs: {
        STRU_UPLOADFILEINFO_RS* p = (STRU_UPLOADFILEINFO_RS*)buf;
        emit signalUploadInfo(p->m_nResult, p->m_nFileId, p->m_nFilePos);
        break;
    }
    case _uploadfileblock_rs: {
        STRU_UPLOADFILEBLOCK_RS* p = (STRU_UPLOADFILEBLOCK_RS*)buf;
        emit signalUploadBlock(p->m_nResult);
        break;
    }
    case _getfilelist_rs: {
        STRU_GETFILELIST_RS* p = (STRU_GETFILELIST_RS*)buf;
        emit signalFileList(p->m_nCount,
                            QString::fromUtf8(p->m_szFileName),
                            p->m_nFileSize,
                            QString::fromUtf8(p->m_szUploadTime),
                            p->m_nFileId,
                            p->m_nFileType);
        break;
    }
    case _deletefile_rs: {
        STRU_DELETEFILE_RS* p = (STRU_DELETEFILE_RS*)buf;
        emit signalDeleteFile(p->m_nResult);
        break;
    }
    case _selectfile_rs: {
        STRU_SELECTFILE_RS* p = (STRU_SELECTFILE_RS*)buf;
        emit signalSelectFile(p->m_nCount,
                              QString::fromUtf8(p->m_szFileName),
                              p->m_nFileSize,
                              QString::fromUtf8(p->m_szUploadTime));
        break;
    }
    case _sharelink_rs: {
        STRU_SHARELINK_RS* p = (STRU_SHARELINK_RS*)buf;
        emit signalShareLink(p->m_nResult,
                             QString::fromUtf8(p->m_szFileName),
                             QString::fromUtf8(p->m_szCode));
        break;
    }
    case _getlink_rs: {
        STRU_GETLINK_RS* p = (STRU_GETLINK_RS*)buf;
        emit signalGetLink(p->m_nResult,
                           p->m_nFileId,
                           QString::fromUtf8(p->m_szFileName),
                           p->m_nFileSize);
        break;
    }
    case _downloadfileblock_rs: {
        STRU_DOWNLOADFILEBLOCK_RS* p = (STRU_DOWNLOADFILEBLOCK_RS*)buf;
        QByteArray data(p->m_szBuf, BLOCK_SIZE);
        emit signalDownloadBlock(p->m_nResult,
                                 p->m_nFilePos,
                                 p->m_nFileSize,
                                 data);
        break;
    }
    case _createfolder_rs: {
        STRU_CREATEFOLDER_RS* p = (STRU_CREATEFOLDER_RS*)buf;
        emit signalCreateFolder(p->m_nResult, p->m_nFolderId);
        break;
    }
    case _heartbeat_rs: {
        break;
    }
    }
}
