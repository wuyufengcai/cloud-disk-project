#pragma once
#ifndef WIDGET_H
#define WIDGET_H

#include <QWidget>
#include <QTableWidget>
#include <QPushButton>
#include <QLineEdit>
#include <QLabel>
#include <QFile>
#include <QProgressBar>
#include <QFrame>

class Kernel;

class Widget : public QWidget {
    Q_OBJECT
public:
    explicit Widget(Kernel* kernel, QWidget* parent = nullptr);
    ~Widget();

    void setUserInfo(int userId, const QString& user);
    void requestFileList();
    void setConnectionStatus(bool connected);

private slots:
    void slotUploadFile();
    void slotUploadFolder();
    void slotDownloadFile();
    void slotDeleteFile();
    void slotShareFile();
    void slotExtractFile();
    void slotSearchFile();
    void slotRefresh();

    void slotFileList       (int count, QString name, long long size, QString time, int fileId, int fileType);
    void slotUploadInfo     (int result, int fileId, long long filePos);
    void slotUploadBlock    (int result);
    void slotDeleteFileResult(int result);
    void slotSelectFile     (int count, QString name, long long size, QString time);
    void slotShareLink      (int result, QString fileName, QString code);
    void slotGetLink        (int result, int fileId, QString fileName, long long fileSize);
    void slotDownloadBlock  (int result, long long filePos, long long fileSize, QByteArray data);

private:
    void initUI();
    void initConnect();
    void addFileToTable(const QString& name, long long size, const QString& time, int fileId);
    void sendNextUploadBlock();
    void setProgress(int percent, const QString& text);
    void hideProgress();

    // Top bar
    QLabel*       m_pTitleLabel;
    QLabel*       m_pUserLabel;
    QLabel*       m_pConnDot;
    QLabel*       m_pConnText;
    QPushButton*  m_pRefresh;

    // Search bar
    QLineEdit*    m_pSearchEdit;
    QPushButton*  m_pSearch;

    // Action buttons
    QPushButton*  m_pUpload;
    QPushButton*  m_pUploadFolder;
    QPushButton*  m_pDownload;
    QPushButton*  m_pDelete;
    QPushButton*  m_pShare;
    QPushButton*  m_pExtract;

    // File table + progress
    QTableWidget* m_pFileList;
    QProgressBar* m_pProgressBar;
    QLabel*       m_pStatusLabel;

    // User info
    Kernel* m_pKernel;
    int     m_nUserId;
    QString m_strUser;

    // Upload state
    bool    m_bUploading;
    int     m_nUploadFileId;
    qint64  m_nUploadFilePos;
    QString m_strUploadFilePath;
    QFile*  m_pUploadFile;

    // Folder zip temp file (empty = not a folder upload)
    QString m_strTempZipFile;

    // Download state
    bool    m_bDownloading;
    qint64  m_nDownloadFilePos;
    qint64  m_nDownloadFileSize;
    qint64  m_nDownloadResumePos;
    QString m_strDownloadPath;
    QFile*  m_pDownloadFile;
};

#endif
