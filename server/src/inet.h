#pragma once

class INet {
public:
    virtual ~INet() {}
    virtual bool initNetWork() = 0;
    virtual void sendData(int clientId, const char* buf, int len) = 0;
    virtual void closeClient(int clientId) = 0;
};
