#pragma once
#ifndef TCPNET_H
#define TCPNET_H

#include <winsock2.h>
#include <thread>
#include <mutex>

class Kernel;

class TCPNet {
public:
    TCPNet(Kernel* pKernel = nullptr);
    ~TCPNet();

    bool connectServer(const char* ip, unsigned short port);
    bool sendData(char* buf, int len);
    void closeServer();

    bool isConnected() const { return m_sockClient != INVALID_SOCKET; }
    void setKernel(Kernel* pKernel) { m_pKernel = pKernel; }

private:
    void recvThreadFunc();
    void heartbeatThreadFunc();

    SOCKET      m_sockClient;
    bool        m_bRunning;
    std::thread m_recvThread;
    std::thread m_heartbeatThread;
    int         m_nLastHeartbeat;
    std::mutex  m_heartbeatMutex;
    Kernel*     m_pKernel;
};

#endif
