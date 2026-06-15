#pragma once
#include "inet.h"
#include <list>
#include <map>
#include <mutex>
#include <functional>
#include <pthread.h>

struct RecvArg {
    class TCPNet* pNet;
    int clientId;
};

class TCPNet : public INet {
public:
    TCPNet();
    ~TCPNet();
    bool initNetWork() override;
    void sendData(int clientId, const char* buf, int len) override;
    void closeClient(int clientId) override;
    void setDealDataFunc(std::function<void(int, const char*, int)> func);
private:
    int m_sockListen;
    std::list<int> m_lstClient;
    std::map<pthread_t, int> m_mapThreadToSocket;
    std::mutex m_mutex;
    std::function<void(int, const char*, int)> m_dealData;

    static void* acceptThreadWrapper(void* arg);
    static void* recvThreadWrapper(void* arg);
    void acceptThread();
    void recvThread(int clientId);
    int recvAll(int sock, char* buf, int len);
};
