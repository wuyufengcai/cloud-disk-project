#include "login.h"
#include "kernel.h"
#include "protocol.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QMessageBox>
#include <QCryptographicHash>
#include <QGraphicsDropShadowEffect>
#include <QFont>
#include <cstdlib>
#include <cstring>

// ===========================================================================
// Stylesheets (raw string literals)
// ===========================================================================

static const char* kInputStyle = R"(
    QLineEdit {
        padding: 11px 14px;
        border: 2px solid #e2e8f0;
        border-radius: 10px;
        font-size: 14px;
        background-color: #f8fafc;
        color: #0f172a;
        min-height: 20px;
        selection-background-color: #2563eb;
        selection-color: #ffffff;
    }
    QLineEdit:focus {
        border-color: #2563eb;
        background-color: #ffffff;
    }
    QLineEdit:hover {
        border-color: #93c5fd;
    }
    QLineEdit:disabled {
        background-color: #f1f5f9;
        color: #94a3b8;
    }
)";

static const char* kLabelStyle = R"(
    QLabel {
        color: #0f172a;
        font-size: 14px;
        font-weight: 600;
    }
)";

static const char* kPrimaryBtnStyle = R"(
    QPushButton {
        background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
            stop:0 #2563eb, stop:1 #3b82f6);
        color: #ffffff;
        border: none;
        border-radius: 10px;
        padding: 12px 24px;
        font-size: 14px;
        font-weight: bold;
        min-height: 20px;
    }
    QPushButton:hover {
        background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
            stop:0 #1d4ed8, stop:1 #2563eb);
    }
    QPushButton:pressed {
        background: #1e40af;
    }
    QPushButton:disabled {
        background: #94c5fd;
        color: #bfdbfe;
    }
)";

static const char* kSecondaryBtnStyle = R"(
    QPushButton {
        background: #ffffff;
        color: #1e293b;
        border: 2px solid #e2e8f0;
        border-radius: 10px;
        padding: 12px 24px;
        font-size: 14px;
        font-weight: 600;
        min-height: 20px;
    }
    QPushButton:hover {
        border-color: #2563eb;
        color: #2563eb;
        background: #eff6ff;
    }
    QPushButton:pressed {
        background: #dbeafe;
    }
    QPushButton:disabled {
        border-color: #e2e8f0;
        color: #cbd5e1;
        background: #f8fafc;
    }
)";

// ===========================================================================
// Constructor
// ===========================================================================

Login::Login(Kernel* kernel, QWidget* parent)
    : QWidget(parent)
    , m_pKernel(kernel)
{
    initUI();
    initConnect();
}

// ===========================================================================
// UI Setup
// ===========================================================================

void Login::initUI()
{
    setWindowTitle(QStringLiteral("\u4E91\u76D8 - \u767B\u5F55"));
    resize(400, 480);

    setStyleSheet(QStringLiteral(
        "Login { background-color: #f1f5f9; font-family: 'Microsoft YaHei', 'Segoe UI', sans-serif; }"
    ));

    QVBoxLayout* outerLayout = new QVBoxLayout(this);
    outerLayout->setAlignment(Qt::AlignCenter);
    outerLayout->setContentsMargins(20, 20, 20, 20);

    // ---- Card container ----
    m_pCard = new QFrame(this);
    m_pCard->setObjectName(QStringLiteral("loginCard"));
    m_pCard->setFixedWidth(360);
    m_pCard->setStyleSheet(QStringLiteral(
        "#loginCard {"
        "  background-color: #ffffff;"
        "  border-radius: 16px;"
        "  padding: 0px;"
        "}"
    ));

    QGraphicsDropShadowEffect* shadow = new QGraphicsDropShadowEffect(this);
    shadow->setBlurRadius(48);
    shadow->setOffset(0, 10);
    shadow->setColor(QColor(0, 0, 0, 50));
    m_pCard->setGraphicsEffect(shadow);

    QVBoxLayout* cardLayout = new QVBoxLayout(m_pCard);
    cardLayout->setSpacing(0);
    cardLayout->setContentsMargins(32, 0, 32, 28);

    // ---- Accent bar ----
    QFrame* accentBar = new QFrame(m_pCard);
    accentBar->setFixedHeight(4);
    accentBar->setStyleSheet(QStringLiteral(
        "background: qlineargradient(x1:0, y1:0, x2:1, y2:0,"
        "  stop:0 #2563eb, stop:0.5 #3b82f6, stop:1 #60a5fa);"
        "border-radius: 0px 0px 2px 2px;"
    ));
    cardLayout->addWidget(accentBar);
    cardLayout->addSpacing(28);

    // ---- Title ----
    m_pTitle = new QLabel(QStringLiteral("\u2601 \u4E91\u76D8"), m_pCard);
    m_pTitle->setAlignment(Qt::AlignCenter);
    QFont titleFont = m_pTitle->font();
    titleFont.setPointSize(24);
    titleFont.setBold(true);
    m_pTitle->setFont(titleFont);
    m_pTitle->setStyleSheet(QStringLiteral("color: #0f172a;"));
    cardLayout->addWidget(m_pTitle);

    // ---- Subtitle ----
    m_pSubtitle = new QLabel(QStringLiteral("\u5B89\u5168\u53EF\u9760\u7684\u4E91\u7AEF\u5B58\u50A8"), m_pCard);
    m_pSubtitle->setAlignment(Qt::AlignCenter);
    QFont subFont = m_pSubtitle->font();
    subFont.setPointSize(10);
    m_pSubtitle->setFont(subFont);
    m_pSubtitle->setStyleSheet(QStringLiteral("color: #334155; margin-bottom: 8px;"));
    cardLayout->addWidget(m_pSubtitle);

    cardLayout->addSpacing(28);

    // ---- Form ----
    QFormLayout* formLayout = new QFormLayout();
    formLayout->setSpacing(16);
    formLayout->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    formLayout->setHorizontalSpacing(16);
    formLayout->setContentsMargins(0, 0, 0, 0);

    // 用户名
    m_pUser = new QLineEdit(m_pCard);
    m_pUser->setPlaceholderText(QStringLiteral("\u8BF7\u8F93\u5165\u7528\u6237\u540D"));
    m_pUser->setStyleSheet(kInputStyle);
    m_pUser->setMinimumHeight(44);

    QLabel* userLabel = new QLabel(QStringLiteral("\u7528\u6237\u540D"), m_pCard);
    userLabel->setStyleSheet(kLabelStyle);
    formLayout->addRow(userLabel, m_pUser);

    // 密码
    m_pPassword = new QLineEdit(m_pCard);
    m_pPassword->setPlaceholderText(QStringLiteral("\u8BF7\u8F93\u5165\u5BC6\u7801"));
    m_pPassword->setEchoMode(QLineEdit::Password);
    m_pPassword->setStyleSheet(kInputStyle);
    m_pPassword->setMinimumHeight(44);

    QLabel* pwdLabel = new QLabel(QStringLiteral("\u5BC6\u7801"), m_pCard);
    pwdLabel->setStyleSheet(kLabelStyle);
    formLayout->addRow(pwdLabel, m_pPassword);

    // 手机号
    m_pPhone = new QLineEdit(m_pCard);
    m_pPhone->setPlaceholderText(QStringLiteral("\u624B\u673A\u53F7\uFF08\u6CE8\u518C\u7528\uFF09"));
    m_pPhone->setStyleSheet(kInputStyle);
    m_pPhone->setMinimumHeight(44);

    QLabel* phoneLabel = new QLabel(QStringLiteral("\u624B\u673A\u53F7"), m_pCard);
    phoneLabel->setStyleSheet(kLabelStyle);
    formLayout->addRow(phoneLabel, m_pPhone);

    cardLayout->addLayout(formLayout);
    cardLayout->addSpacing(24);

    // ---- Buttons ----
    QHBoxLayout* btnLayout = new QHBoxLayout();
    btnLayout->setSpacing(12);

    m_pRegister = new QPushButton(QStringLiteral("\u6CE8\u518C"), m_pCard);
    m_pRegister->setStyleSheet(kSecondaryBtnStyle);
    m_pRegister->setMinimumHeight(44);
    m_pRegister->setCursor(Qt::PointingHandCursor);
    btnLayout->addWidget(m_pRegister);

    m_pLogin = new QPushButton(QStringLiteral("\u767B\u5F55"), m_pCard);
    m_pLogin->setStyleSheet(kPrimaryBtnStyle);
    m_pLogin->setMinimumHeight(44);
    m_pLogin->setCursor(Qt::PointingHandCursor);
    btnLayout->addWidget(m_pLogin);

    cardLayout->addLayout(btnLayout);
    cardLayout->addSpacing(20);

    // ---- Status ----
    QHBoxLayout* statusLayout = new QHBoxLayout();
    statusLayout->setAlignment(Qt::AlignCenter);
    statusLayout->setSpacing(6);

    m_pStatusDot = new QLabel(m_pCard);
    m_pStatusDot->setFixedSize(8, 8);
    m_pStatusDot->setStyleSheet(QStringLiteral(
        "background-color: #ef4444; border-radius: 4px;"
    ));

    m_pStatus = new QLabel(QStringLiteral("\u6B63\u5728\u8FDE\u63A5\u670D\u52A1\u5668..."), m_pCard);
    m_pStatus->setStyleSheet(QStringLiteral("color: #334155; font-size: 12px;"));
    m_pStatus->setAlignment(Qt::AlignCenter);

    statusLayout->addWidget(m_pStatusDot);
    statusLayout->addWidget(m_pStatus);
    cardLayout->addLayout(statusLayout);

    outerLayout->addWidget(m_pCard);
}

// ===========================================================================
// Connections (unchanged logic)
// ===========================================================================

void Login::initConnect()
{
    connect(m_pRegister, &QPushButton::clicked, this, &Login::slotRegister);
    connect(m_pLogin,    &QPushButton::clicked, this, &Login::slotLogin);

    connect(m_pKernel, &Kernel::signalRegister,
            this,      &Login::onRegisterResult,
            Qt::BlockingQueuedConnection);

    connect(m_pKernel, &Kernel::signalLogin,
            this,      &Login::onLoginResult,
            Qt::BlockingQueuedConnection);
}

QByteArray Login::hashPassword(const QString& password)
{
    QByteArray data = password.toUtf8();
    return QCryptographicHash::hash(data, QCryptographicHash::Sha256).toHex();
}

// ===========================================================================
// Slots (unchanged business logic)
// ===========================================================================

void Login::slotRegister()
{
    QString user     = m_pUser->text().trimmed();
    QString password = m_pPassword->text();
    QString phone    = m_pPhone->text().trimmed();

    if (user.isEmpty() || password.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("\u63D0\u793A"),
                             QStringLiteral("\u7528\u6237\u540D\u548C\u5BC6\u7801\u4E0D\u80FD\u4E3A\u7A7A\uFF01"));
        return;
    }

    STRU_REGISTER_RQ rq;
    std::memset(&rq, 0, sizeof(rq));
    rq.m_nType = _register_rq;

    QByteArray u = user.toUtf8().left(sizeof(rq.m_szUser) - 1);
    QByteArray t = phone.toUtf8().left(sizeof(rq.m_szTel) - 1);
    QByteArray hashed = hashPassword(password);

    std::memcpy(rq.m_szUser,     u.constData(), u.size());
    std::memcpy(rq.m_szPassword, hashed.constData(), qMin((size_t)hashed.size(), sizeof(rq.m_szPassword) - 1));
    std::memcpy(rq.m_szTel,      t.constData(), t.size());

    if (!m_pKernel->sendData((char*)&rq, sizeof(rq))) {
        QMessageBox::warning(this, QStringLiteral("\u63D0\u793A"),
                             QStringLiteral("\u65E0\u6CD5\u8FDE\u63A5\u5230\u670D\u52A1\u5668\uFF01\n\u8BF7\u786E\u4FDD\u670D\u52A1\u7AEF\u5DF2\u542F\u52A8\u3002"));
        return;
    }

    m_pRegister->setEnabled(false);
    m_pLogin->setEnabled(false);
}

void Login::slotLogin()
{
    QString user     = m_pUser->text().trimmed();
    QString password = m_pPassword->text();

    if (user.isEmpty() || password.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("\u63D0\u793A"),
                             QStringLiteral("\u7528\u6237\u540D\u548C\u5BC6\u7801\u4E0D\u80FD\u4E3A\u7A7A\uFF01"));
        return;
    }

    STRU_LOGIN_RQ rq;
    std::memset(&rq, 0, sizeof(rq));
    rq.m_nType = _login_rq;

    QByteArray u = user.toUtf8().left(sizeof(rq.m_szUser) - 1);
    QByteArray hashed = hashPassword(password);

    std::memcpy(rq.m_szUser,     u.constData(), u.size());
    std::memcpy(rq.m_szPassword, hashed.constData(), qMin((size_t)hashed.size(), sizeof(rq.m_szPassword) - 1));

    if (!m_pKernel->sendData((char*)&rq, sizeof(rq))) {
        QMessageBox::warning(this, QStringLiteral("\u63D0\u793A"),
                             QStringLiteral("\u65E0\u6CD5\u8FDE\u63A5\u5230\u670D\u52A1\u5668\uFF01\n\u8BF7\u786E\u4FDD\u670D\u52A1\u7AEF\u5DF2\u542F\u52A8\u3002"));
        return;
    }

    m_pRegister->setEnabled(false);
    m_pLogin->setEnabled(false);
}

void Login::onRegisterResult(int result, int userId)
{
    m_pRegister->setEnabled(true);
    m_pLogin->setEnabled(true);

    if (result == 0) {
        QMessageBox::information(this, QStringLiteral("\u6210\u529F"),
                                 QStringLiteral("\u6CE8\u518C\u6210\u529F\uFF01\u8BF7\u767B\u5F55\u3002"));
    } else if (result == _register_nameexist) {
        QMessageBox::warning(this, QStringLiteral("\u5931\u8D25"),
                             QStringLiteral("\u7528\u6237\u540D\u5DF2\u5B58\u5728\uFF01"));
    } else {
        QMessageBox::warning(this, QStringLiteral("\u5931\u8D25"),
                             QStringLiteral("\u6CE8\u518C\u5931\u8D25\uFF01"));
    }
}

void Login::onLoginResult(int result, int userId, QString user)
{
    m_pRegister->setEnabled(true);
    m_pLogin->setEnabled(true);

    if (result == _login_success) {
        emit signalLoginSuccess(userId, user);
    } else if (result == _login_usernoexists) {
        QMessageBox::warning(this, QStringLiteral("\u5931\u8D25"),
                             QStringLiteral("\u7528\u6237\u4E0D\u5B58\u5728\uFF01"));
    } else if (result == _login_passworderr) {
        QMessageBox::warning(this, QStringLiteral("\u5931\u8D25"),
                             QStringLiteral("\u5BC6\u7801\u9519\u8BEF\uFF01"));
    } else {
        QMessageBox::warning(this, QStringLiteral("\u5931\u8D25"),
                             QStringLiteral("\u767B\u5F55\u5931\u8D25\uFF01"));
    }
}

void Login::setStatus(const QString& text, bool connected)
{
    if (m_pStatus)
        m_pStatus->setText(text);
    if (m_pStatusDot) {
        if (connected)
            m_pStatusDot->setStyleSheet(QStringLiteral(
                "background-color: #22c55e; border-radius: 4px;"
            ));
        else
            m_pStatusDot->setStyleSheet(QStringLiteral(
                "background-color: #ef4444; border-radius: 4px;"
            ));
    }
}
