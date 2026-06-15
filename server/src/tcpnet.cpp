#include "tcpnet.h"
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <arpa/inet.h>
#include <unistd.h>

TCPNet::TCPNet() : m_sockListen(-1) {
}

TCPNet::~TCPNet() {
    if (m_sockListen >= 0) {
        close(m_sockListen);
    }
    std::lock_guard<std::mutex> lock(m_mutex);
    for (int fd : m_lstClient) {
        close(fd);
    }
    m_lstClient.clear();
    m_mapThreadToSocket.clear();
}

void TCPNet::setDealDataFunc(std::function<void(int, const char*, int)> func) {
    m_dealData = func;
}

bool TCPNet::initNetWork() {
    m_sockListen = socket(AF_INET, SOCK_STREAM, 0);
    if (m_sockListen < 0) {
        perror("socket");
        return false;
    }

    int opt = 1;
    if (setsockopt(m_sockListen, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        perror("setsockopt");
    }

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(8080);

    if (bind(m_sockListen, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        perror("bind");
        close(m_sockListen);
        return false;
    }

    if (listen(m_sockListen, 128) < 0) {
        perror("listen");
        close(m_sockListen);
        return false;
    }

    printf("Server listening on port 8080...\n");

    pthread_t tid;
    pthread_create(&tid, nullptr, acceptThreadWrapper, this);
    pthread_detach(tid);

    return true;
}

void* TCPNet::acceptThreadWrapper(void* arg) {
    TCPNet* pNet = static_cast<TCPNet*>(arg);
    pNet->acceptThread();
    return nullptr;
}

void* TCPNet::recvThreadWrapper(void* arg) {
    RecvArg* pArg = static_cast<RecvArg*>(arg);
    TCPNet* pNet = pArg->pNet;
    int clientId = pArg->clientId;
    delete pArg;
    pNet->recvThread(clientId);
    return nullptr;
}

void TCPNet::acceptThread() {
    while (true) {
        struct sockaddr_in clientAddr;
        socklen_t addrLen = sizeof(clientAddr);
        int clientId = accept(m_sockListen, (struct sockaddr*)&clientAddr, &addrLen);
        if (clientId < 0) {
            perror("accept");
            continue;
        }

        // Disable Nagle for lower latency
        int nodelay = 1;
        setsockopt(clientId, IPPROTO_TCP, TCP_NODELAY, &nodelay, sizeof(nodelay));

        char ip[32] = {0};
        inet_ntop(AF_INET, &clientAddr.sin_addr, ip, sizeof(ip));
        printf("Client connected: %s:%d (fd=%d)\n", ip, ntohs(clientAddr.sin_port), clientId);

        {
            std::lock_guard<std::mutex> lock(m_mutex);
            m_lstClient.push_back(clientId);
        }

        RecvArg* arg = new RecvArg{this, clientId};
        pthread_t tid;
        pthread_create(&tid, nullptr, recvThreadWrapper, arg);
        pthread_detach(tid);

        {
            std::lock_guard<std::mutex> lock(m_mutex);
            m_mapThreadToSocket[tid] = clientId;
        }
    }
}

int TCPNet::recvAll(int sock, char* buf, int len) {
    int total = 0;
    while (total < len) {
        int ret = recv(sock, buf + total, len - total, 0);
        if (ret <= 0) {
            return ret;
        }
        total += ret;
    }
    return total;
}

void TCPNet::recvThread(int clientId) {
    bool running = true;
    while (running) {
        uint32_t netLen = 0;
        int ret = recvAll(clientId, (char*)&netLen, 4);
        if (ret <= 0) {
            break;
        }

        uint32_t len = ntohl(netLen);
        if (len > 10 * 1024 * 1024) {
            printf("Packet too large: %u, closing client %d\n", len, clientId);
            break;
        }

        char* buf = new char[len];
        ret = recvAll(clientId, buf, len);
        if (ret <= 0) {
            delete[] buf;
            break;
        }

        if (m_dealData) {
            m_dealData(clientId, buf, len);
        }
        delete[] buf;
    }

    printf("Client disconnected: fd=%d\n", clientId);
    close(clientId);

    std::lock_guard<std::mutex> lock(m_mutex);
    m_lstClient.remove(clientId);
    m_mapThreadToSocket.erase(pthread_self());
}

void TCPNet::sendData(int clientId, const char* buf, int len) {
    uint32_t netLen = htonl(len);

    int total = 0;
    while (total < 4) {
        int ret = send(clientId, (const char*)&netLen + total, 4 - total, MSG_NOSIGNAL);
        if (ret <= 0) return;
        total += ret;
    }

    total = 0;
    while (total < len) {
        int ret = send(clientId, buf + total, len - total, MSG_NOSIGNAL);
        if (ret <= 0) return;
        total += ret;
    }
}

void TCPNet::closeClient(int clientId) {
    shutdown(clientId, SHUT_RD);
    close(clientId);
    std::lock_guard<std::mutex> lock(m_mutex);
    m_lstClient.remove(clientId);
    for (auto it = m_mapThreadToSocket.begin(); it != m_mapThreadToSocket.end(); ++it) {
        if (it->second == clientId) {
            m_mapThreadToSocket.erase(it);
            break;
        }
    }
}
