#include "tcpnet.h"
#include "kernel.h"
#include "protocol.h"
#include <cstdio>
#include <cstdint>
#include <chrono>

TCPNet::TCPNet(Kernel* pKernel)
    : m_sockClient(INVALID_SOCKET)
    , m_bRunning(false)
    , m_nLastHeartbeat(0)
    , m_pKernel(pKernel)
{
}

TCPNet::~TCPNet()
{
    closeServer();
}

bool TCPNet::connectServer(const char* ip, unsigned short port)
{
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        printf("WSAStartup failed\n");
        return false;
    }

    m_sockClient = socket(AF_INET, SOCK_STREAM, 0);
    if (m_sockClient == INVALID_SOCKET) {
        printf("socket failed: %d\n", WSAGetLastError());
        WSACleanup();
        return false;
    }

    // Non-blocking connect with timeout to prevent UI freeze
    u_long mode = 1;
    ioctlsocket(m_sockClient, FIONBIO, &mode);

    sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_port   = htons(port);
    addr.sin_addr.s_addr = inet_addr(ip);

    connect(m_sockClient, (sockaddr*)&addr, sizeof(addr));

    fd_set fdWrite;
    FD_ZERO(&fdWrite);
    FD_SET(m_sockClient, &fdWrite);

    timeval tv;
    tv.tv_sec  = 3;
    tv.tv_usec = 0;

    int sel = select(0, nullptr, &fdWrite, nullptr, &tv);
    if (sel <= 0) {
        printf("connect timeout or failed\n");
        closesocket(m_sockClient);
        m_sockClient = INVALID_SOCKET;
        WSACleanup();
        return false;
    }

    // Set back to blocking mode for recv
    mode = 0;
    ioctlsocket(m_sockClient, FIONBIO, &mode);

    // Disable Nagle's algorithm for lower latency
    int nodelay = 1;
    setsockopt(m_sockClient, IPPROTO_TCP, TCP_NODELAY, (char*)&nodelay, sizeof(nodelay));

    m_bRunning = true;
    m_recvThread = std::thread(&TCPNet::recvThreadFunc, this);
    m_heartbeatThread = std::thread(&TCPNet::heartbeatThreadFunc, this);

    return true;
}

bool TCPNet::sendData(char* buf, int len)
{
    if (m_sockClient == INVALID_SOCKET || !buf || len <= 0)
        return false;

    // Send 4-byte size prefix in network byte order (sticky packet handling)
    uint32_t nSizeNet = htonl(len);
    int ret = send(m_sockClient, (char*)&nSizeNet, sizeof(uint32_t), 0);
    if (ret == SOCKET_ERROR) {
        printf("send size failed: %d\n", WSAGetLastError());
        return false;
    }

    // Send actual data
    int nSend = 0;
    while (nSend < len) {
        ret = send(m_sockClient, buf + nSend, len - nSend, 0);
        if (ret == SOCKET_ERROR) {
            printf("send data failed: %d\n", WSAGetLastError());
            return false;
        }
        nSend += ret;
    }
    return true;
}

void TCPNet::closeServer()
{
    m_bRunning = false;

    if (m_recvThread.joinable()) {
        if (m_sockClient != INVALID_SOCKET)
            shutdown(m_sockClient, SD_BOTH);
        m_recvThread.join();
    }

    if (m_heartbeatThread.joinable())
        m_heartbeatThread.join();

    if (m_sockClient != INVALID_SOCKET) {
        closesocket(m_sockClient);
        m_sockClient = INVALID_SOCKET;
    }

    WSACleanup();
}

void TCPNet::recvThreadFunc()
{
    const int MAX_BUFFER = 4 * 1024 * 1024; // 4 MB max packet
    char* recvBuf = new char[MAX_BUFFER];

    while (m_bRunning) {
        // Step 1: recv 4-byte packet size (network byte order)
        uint32_t nPackSizeNet = 0;
        int nRecvSize = 0;
        while (nRecvSize < (int)sizeof(uint32_t)) {
            int ret = recv(m_sockClient,
                           (char*)&nPackSizeNet + nRecvSize,
                           (int)sizeof(uint32_t) - nRecvSize, 0);
            if (ret <= 0) {
                m_bRunning = false;
                break;
            }
            nRecvSize += ret;
        }
        if (!m_bRunning) break;

        uint32_t nPackSize = ntohl(nPackSizeNet);
        if (nPackSize <= 0 || nPackSize > MAX_BUFFER) {
            printf("Invalid packet size: %u, disconnecting\n", nPackSize);
            m_bRunning = false;
            break;
        }

        // Step 2: recv the actual packet data
        nRecvSize = 0;
        while (nRecvSize < nPackSize) {
            int ret = recv(m_sockClient,
                           recvBuf + nRecvSize,
                           nPackSize - nRecvSize, 0);
            if (ret <= 0) {
                m_bRunning = false;
                break;
            }
            nRecvSize += ret;
        }
        if (!m_bRunning) break;

        // Step 3: hand off to kernel
        if (m_pKernel)
            m_pKernel->dealData(recvBuf, nPackSize);
    }

    delete[] recvBuf;
}

void TCPNet::heartbeatThreadFunc()
{
    STRU_HEARTBEAT_RQ rq;
    std::memset(&rq, 0, sizeof(rq));

    while (m_bRunning) {
        std::this_thread::sleep_for(std::chrono::seconds(30));

        if (!m_bRunning)
            break;

        // Send heartbeat using the same sticky-packet format
        uint32_t nSizeNet = htonl(sizeof(rq));
        int ret = send(m_sockClient, (char*)&nSizeNet, sizeof(uint32_t), 0);
        if (ret == SOCKET_ERROR)
            continue;

        ret = send(m_sockClient, (char*)&rq, sizeof(rq), 0);
        if (ret == SOCKET_ERROR)
            continue;

        // Update last heartbeat time
        {
            std::lock_guard<std::mutex> lock(m_heartbeatMutex);
            m_nLastHeartbeat = static_cast<int>(
                std::chrono::duration_cast<std::chrono::seconds>(
                    std::chrono::steady_clock::now().time_since_epoch()
                ).count());
        }
    }
}
