#pragma once
#ifndef LOGIN_H
#define LOGIN_H

#include <QWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QFrame>

class Kernel;

class Login : public QWidget {
    Q_OBJECT
public:
    explicit Login(Kernel* kernel, QWidget* parent = nullptr);
    void setStatus(const QString& text, bool connected = false);

signals:
    void signalLoginSuccess(int userId, QString user);

private slots:
    void slotRegister();
    void slotLogin();
    void onRegisterResult(int result, int userId);
    void onLoginResult(int result, int userId, QString user);

private:
    void initUI();
    void initConnect();
    QByteArray hashPassword(const QString& password);

    QFrame*       m_pCard;
    QLabel*       m_pTitle;
    QLabel*       m_pSubtitle;
    QLineEdit*    m_pUser;
    QLineEdit*    m_pPassword;
    QLineEdit*    m_pPhone;
    QPushButton*  m_pRegister;
    QPushButton*  m_pLogin;
    QLabel*       m_pStatus;
    QLabel*       m_pStatusDot;
    Kernel*       m_pKernel;
};

#endif
