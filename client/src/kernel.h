#pragma once
#ifndef KERNEL_H
#define KERNEL_H

#include <QObject>
#include <QString>
#include <QByteArray>

class TCPNet;

class Kernel : public QObject {
    Q_OBJECT
public:
    explicit Kernel(QObject* parent = nullptr);
    ~Kernel();

    void init(const char* ip = "127.0.0.1", unsigned short port = 8080);
    bool isConnected() const;
    bool sendData(char* buf, int len);
    void dealData(char* buf, int len);

signals:
    void signalRegister    (int result, int userId);
    void signalLogin       (int result, int userId, QString user);
    void signalUploadInfo  (int result, int fileId, long long filePos);
    void signalUploadBlock (int result);
    void signalFileList    (int count, QString name, long long size, QString time, int fileId, int fileType);
    void signalDeleteFile  (int result);
    void signalSelectFile  (int count, QString name, long long size, QString time);
    void signalShareLink   (int result, QString fileName, QString code);
    void signalGetLink     (int result, int fileId, QString fileName, long long fileSize);
    void signalDownloadBlock(int result, long long filePos, long long fileSize, QByteArray data);
    void signalCreateFolder(int result, int folderId);

private:
    TCPNet* m_pTcp;
};

#endif
