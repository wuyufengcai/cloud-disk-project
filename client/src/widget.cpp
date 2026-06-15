#include "widget.h"
#include "kernel.h"
#include "protocol.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QFileDialog>
#include <QMessageBox>
#include <QInputDialog>
#include <QCryptographicHash>
#include <QFileInfo>
#include <QApplication>
#include <QStyle>
#include <QDir>
#include <QProcess>
#include <cstring>

// ===========================================================================
// Stylesheets (raw string literals)
// ===========================================================================

static const char* kTopBarStyle = R"(
    QFrame#topBar {
        background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
            stop:0 #1e3a5f, stop:0.4 #2563eb, stop:1 #3b82f6);
        border-radius: 0px;
        padding: 0px 20px;
    }
)";

static const char* kRefreshBtnStyle = R"(
    QPushButton {
        background: rgba(255,255,255,0.15);
        border: none;
        border-radius: 18px;
    }
    QPushButton:hover {
        background: rgba(255,255,255,0.3);
    }
    QPushButton:pressed {
        background: rgba(255,255,255,0.1);
    }
)";

static const char* kActionBtnStyle = R"(
    QPushButton {
        background-color: #ffffff;
        color: #1e293b;
        border: 1px solid #e2e8f0;
        border-radius: 8px;
        padding: 8px 16px;
        font-size: 13px;
        font-weight: 600;
        min-height: 18px;
    }
    QPushButton:hover {
        background-color: #eff6ff;
        border-color: #2563eb;
        color: #2563eb;
    }
    QPushButton:pressed {
        background-color: #dbeafe;
    }
    QPushButton:disabled {
        color: #94a3b8;
        border-color: #e2e8f0;
        background-color: #f8fafc;
    }
)";

static const char* kPrimaryBtnStyle = R"(
    QPushButton {
        background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
            stop:0 #2563eb, stop:1 #3b82f6);
        color: #ffffff;
        border: none;
        border-radius: 8px;
        padding: 8px 20px;
        font-size: 13px;
        font-weight: bold;
        min-height: 18px;
    }
    QPushButton:hover {
        background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
            stop:0 #1d4ed8, stop:1 #2563eb);
    }
    QPushButton:pressed {
        background: #1e40af;
    }
)";

static const char* kTableStyle = R"(
    QTableWidget {
        background-color: #ffffff;
        border: 1px solid #e2e8f0;
        border-radius: 8px;
        gridline-color: #f1f5f9;
        font-size: 13px;
        color: #1e293b;
        outline: none;
        alternate-background-color: #f8fafc;
    }
    QTableWidget::item {
        padding: 10px 14px;
        border-bottom: 1px solid #f1f5f9;
        min-height: 24px;
    }
    QTableWidget::item:selected {
        background-color: #dbeafe;
        color: #1e293b;
    }
    QTableWidget::item:hover {
        background-color: #f1f5f9;
    }
    QHeaderView::section {
        background-color: #f8fafc;
        color: #475569;
        font-weight: 700;
        font-size: 12px;
        padding: 10px 14px;
        border: none;
        border-bottom: 2px solid #e2e8f0;
    }
)";

static const char* kSearchEditStyle = R"(
    QLineEdit {
        padding: 8px 14px;
        border: 1px solid #e2e8f0;
        border-radius: 8px;
        font-size: 13px;
        background-color: #ffffff;
        color: #0f172a;
        min-height: 18px;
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
)";

static const char* kProgressStyle = R"(
    QProgressBar {
        background-color: #e2e8f0;
        border: none;
        border-radius: 4px;
    }
    QProgressBar::chunk {
        background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
            stop:0 #2563eb, stop:1 #3b82f6);
        border-radius: 4px;
    }
)";

// ===========================================================================
// Constructor / Destructor
// ===========================================================================

Widget::Widget(Kernel* kernel, QWidget* parent)
    : QWidget(parent)
    , m_pKernel(kernel)
    , m_nUserId(0)
    , m_bUploading(false)
    , m_nUploadFileId(0)
    , m_nUploadFilePos(0)
    , m_pUploadFile(nullptr)
    , m_bDownloading(false)
    , m_nDownloadFilePos(0)
    , m_nDownloadFileSize(0)
    , m_nDownloadResumePos(0)
    , m_pDownloadFile(nullptr)
    , m_strTempZipFile()
{
    initUI();
    initConnect();
}

Widget::~Widget()
{
    if (m_pUploadFile) {
        m_pUploadFile->close();
        delete m_pUploadFile;
    }
    if (m_pDownloadFile) {
        m_pDownloadFile->close();
        delete m_pDownloadFile;
    }
}

void Widget::setUserInfo(int userId, const QString& user)
{
    m_nUserId = userId;
    m_strUser = user;
    m_pUserLabel->setText(QStringLiteral("\u2601 %1").arg(user));
    setWindowTitle(QStringLiteral("\u4E91\u76D8 - %1").arg(user));
}

void Widget::setConnectionStatus(bool connected)
{
    if (connected) {
        m_pConnDot->setStyleSheet(QStringLiteral(
            "background-color: #22c55e; border-radius: 5px; min-width: 10px; min-height: 10px; max-width: 10px; max-height: 10px;"
        ));
        m_pConnText->setText(QStringLiteral("\u5DF2\u8FDE\u63A5"));
    } else {
        m_pConnDot->setStyleSheet(QStringLiteral(
            "background-color: #ef4444; border-radius: 5px; min-width: 10px; min-height: 10px; max-width: 10px; max-height: 10px;"
        ));
        m_pConnText->setText(QStringLiteral("\u672A\u8FDE\u63A5"));
    }
}

void Widget::requestFileList()
{
    STRU_GETFILELIST_RQ rq;
    std::memset(&rq, 0, sizeof(rq));
    rq.m_nType   = _getfilelist_rq;
    rq.m_nUserId = m_nUserId;
    m_pKernel->sendData((char*)&rq, sizeof(rq));
}

// ===========================================================================
// UI Setup
// ===========================================================================

void Widget::initUI()
{
    setWindowTitle(QStringLiteral("\u4E91\u76D8"));
    resize(960, 640);
    setMinimumSize(720, 480);

    setStyleSheet(QStringLiteral(
        "Widget { background-color: #f1f5f9; font-family: 'Microsoft YaHei', 'Segoe UI', sans-serif; }"
    ));

    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // ---- Top Bar ----
    QFrame* topBar = new QFrame(this);
    topBar->setObjectName(QStringLiteral("topBar"));
    topBar->setStyleSheet(kTopBarStyle);
    topBar->setFixedHeight(56);

    QHBoxLayout* topLayout = new QHBoxLayout(topBar);
    topLayout->setContentsMargins(20, 0, 20, 0);

    m_pTitleLabel = new QLabel(QStringLiteral("\u2601 \u4E91\u76D8"), topBar);
    QFont titleFont = m_pTitleLabel->font();
    titleFont.setPointSize(16);
    titleFont.setBold(true);
    m_pTitleLabel->setFont(titleFont);
    m_pTitleLabel->setStyleSheet(QStringLiteral("color: #ffffff;"));
    topLayout->addWidget(m_pTitleLabel);

    topLayout->addStretch();

    m_pUserLabel = new QLabel(topBar);
    m_pUserLabel->setStyleSheet(QStringLiteral("color: #e0e7ff; font-size: 13px; font-weight: 500;"));
    topLayout->addWidget(m_pUserLabel);
    topLayout->addSpacing(16);

    m_pConnDot = new QLabel(topBar);
    m_pConnDot->setFixedSize(10, 10);
    topLayout->addWidget(m_pConnDot);

    m_pConnText = new QLabel(QStringLiteral("\u672A\u8FDE\u63A5"), topBar);
    m_pConnText->setStyleSheet(QStringLiteral("color: #e0e7ff; font-size: 12px;"));
    topLayout->addWidget(m_pConnText);
    topLayout->addSpacing(16);

    m_pRefresh = new QPushButton(topBar);
    m_pRefresh->setIcon(style()->standardIcon(QStyle::SP_BrowserReload));
    m_pRefresh->setFixedSize(36, 36);
    m_pRefresh->setStyleSheet(kRefreshBtnStyle);
    m_pRefresh->setToolTip(QStringLiteral("\u5237\u65B0\u6587\u4EF6\u5217\u8868"));
    m_pRefresh->setCursor(Qt::PointingHandCursor);
    topLayout->addWidget(m_pRefresh);

    mainLayout->addWidget(topBar);

    // ---- Content area ----
    QVBoxLayout* contentLayout = new QVBoxLayout();
    contentLayout->setContentsMargins(24, 20, 24, 20);
    contentLayout->setSpacing(12);

    // Search bar row
    QHBoxLayout* searchLayout = new QHBoxLayout();
    searchLayout->setSpacing(8);

    m_pSearchEdit = new QLineEdit(this);
    m_pSearchEdit->setPlaceholderText(QStringLiteral("\u641C\u7D22\u6587\u4EF6..."));
    m_pSearchEdit->setStyleSheet(kSearchEditStyle);
    m_pSearchEdit->setMinimumHeight(36);
    searchLayout->addWidget(m_pSearchEdit, 1);

    m_pSearch = new QPushButton(QStringLiteral("\u641C\u7D22"), this);
    m_pSearch->setStyleSheet(kPrimaryBtnStyle);
    m_pSearch->setMinimumHeight(36);
    m_pSearch->setCursor(Qt::PointingHandCursor);
    searchLayout->addWidget(m_pSearch);

    contentLayout->addLayout(searchLayout);

    // Action buttons row
    QHBoxLayout* actionLayout = new QHBoxLayout();
    actionLayout->setSpacing(8);

    m_pUpload = new QPushButton(QStringLiteral("\u4E0A\u4F20\u6587\u4EF6"), this);
    m_pUpload->setIcon(style()->standardIcon(QStyle::SP_FileDialogNewFolder));
    m_pUpload->setStyleSheet(kActionBtnStyle);
    m_pUpload->setMinimumHeight(36);
    m_pUpload->setCursor(Qt::PointingHandCursor);
    m_pUpload->setToolTip(QStringLiteral("\u4E0A\u4F20\u6587\u4EF6\u5230\u4E91\u76D8"));
    actionLayout->addWidget(m_pUpload);

    m_pUploadFolder = new QPushButton(QStringLiteral("\u4E0A\u4F20\u6587\u4EF6\u5939"), this);
    m_pUploadFolder->setIcon(style()->standardIcon(QStyle::SP_FileDialogNewFolder));
    m_pUploadFolder->setStyleSheet(kActionBtnStyle);
    m_pUploadFolder->setMinimumHeight(36);
    m_pUploadFolder->setCursor(Qt::PointingHandCursor);
    m_pUploadFolder->setToolTip(QStringLiteral("\u4E0A\u4F20\u6574\u4E2A\u6587\u4EF6\u5939"));
    actionLayout->addWidget(m_pUploadFolder);

    m_pDownload = new QPushButton(QStringLiteral("\u4E0B\u8F7D"), this);
    m_pDownload->setIcon(style()->standardIcon(QStyle::SP_ArrowDown));
    m_pDownload->setStyleSheet(kActionBtnStyle);
    m_pDownload->setMinimumHeight(36);
    m_pDownload->setCursor(Qt::PointingHandCursor);
    m_pDownload->setToolTip(QStringLiteral("\u4E0B\u8F7D\u9009\u4E2D\u6587\u4EF6"));
    actionLayout->addWidget(m_pDownload);

    m_pDelete = new QPushButton(QStringLiteral("\u5220\u9664"), this);
    m_pDelete->setIcon(style()->standardIcon(QStyle::SP_TrashIcon));
    m_pDelete->setStyleSheet(kActionBtnStyle);
    m_pDelete->setMinimumHeight(36);
    m_pDelete->setCursor(Qt::PointingHandCursor);
    m_pDelete->setToolTip(QStringLiteral("\u5220\u9664\u9009\u4E2D\u6587\u4EF6"));
    actionLayout->addWidget(m_pDelete);

    m_pShare = new QPushButton(QStringLiteral("\u5206\u4EAB"), this);
    m_pShare->setIcon(style()->standardIcon(QStyle::SP_FileLinkIcon));
    m_pShare->setStyleSheet(kActionBtnStyle);
    m_pShare->setMinimumHeight(36);
    m_pShare->setCursor(Qt::PointingHandCursor);
    m_pShare->setToolTip(QStringLiteral("\u751F\u6210\u6587\u4EF6\u63D0\u53D6\u7801"));
    actionLayout->addWidget(m_pShare);

    m_pExtract = new QPushButton(QStringLiteral("\u63D0\u53D6"), this);
    m_pExtract->setIcon(style()->standardIcon(QStyle::SP_DialogOpenButton));
    m_pExtract->setStyleSheet(kActionBtnStyle);
    m_pExtract->setMinimumHeight(36);
    m_pExtract->setCursor(Qt::PointingHandCursor);
    m_pExtract->setToolTip(QStringLiteral("\u901A\u8FC7\u63D0\u53D6\u7801\u83B7\u53D6\u6587\u4EF6"));
    actionLayout->addWidget(m_pExtract);

    actionLayout->addStretch();

    contentLayout->addLayout(actionLayout);

    // ---- File table ----
    m_pFileList = new QTableWidget(this);
    m_pFileList->setColumnCount(4);
    m_pFileList->setHorizontalHeaderLabels({
        QStringLiteral("\u6587\u4EF6\u540D"),
        QStringLiteral("\u5927\u5C0F"),
        QStringLiteral("\u4E0A\u4F20\u65F6\u95F4"),
        QStringLiteral("ID")
    });
    m_pFileList->setStyleSheet(kTableStyle);
    m_pFileList->setAlternatingRowColors(true);
    m_pFileList->setShowGrid(false);
    m_pFileList->verticalHeader()->setVisible(false);
    m_pFileList->horizontalHeader()->setStretchLastSection(false);
    m_pFileList->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_pFileList->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_pFileList->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_pFileList->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_pFileList->setSelectionMode(QAbstractItemView::SingleSelection);
    m_pFileList->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_pFileList->setColumnHidden(3, true);

    contentLayout->addWidget(m_pFileList, 1);

    // ---- Progress bar ----
    QHBoxLayout* progressLayout = new QHBoxLayout();
    progressLayout->setSpacing(10);

    m_pProgressBar = new QProgressBar(this);
    m_pProgressBar->setRange(0, 100);
    m_pProgressBar->setValue(0);
    m_pProgressBar->setFixedHeight(8);
    m_pProgressBar->setTextVisible(false);
    m_pProgressBar->setStyleSheet(kProgressStyle);
    m_pProgressBar->hide();
    progressLayout->addWidget(m_pProgressBar, 1);

    contentLayout->addLayout(progressLayout);

    // ---- Status label ----
    m_pStatusLabel = new QLabel(QStringLiteral("\u5C31\u7EEA"), this);
    m_pStatusLabel->setStyleSheet(QStringLiteral(
        "color: #334155; font-size: 12px; padding: 2px 0;"
    ));
    contentLayout->addWidget(m_pStatusLabel);

    mainLayout->addLayout(contentLayout);
}

void Widget::initConnect()
{
    connect(m_pUpload,       &QPushButton::clicked, this, &Widget::slotUploadFile);
    connect(m_pUploadFolder, &QPushButton::clicked, this, &Widget::slotUploadFolder);
    connect(m_pDownload,     &QPushButton::clicked, this, &Widget::slotDownloadFile);
    connect(m_pDelete,   &QPushButton::clicked, this, &Widget::slotDeleteFile);
    connect(m_pShare,    &QPushButton::clicked, this, &Widget::slotShareFile);
    connect(m_pExtract,  &QPushButton::clicked, this, &Widget::slotExtractFile);
    connect(m_pSearch,   &QPushButton::clicked, this, &Widget::slotSearchFile);
    connect(m_pSearchEdit, &QLineEdit::returnPressed, this, &Widget::slotSearchFile);
    connect(m_pRefresh,  &QPushButton::clicked, this, &Widget::slotRefresh);

    connect(m_pKernel, &Kernel::signalFileList,
            this,      &Widget::slotFileList,
            Qt::BlockingQueuedConnection);
    connect(m_pKernel, &Kernel::signalUploadInfo,
            this,      &Widget::slotUploadInfo,
            Qt::BlockingQueuedConnection);
    connect(m_pKernel, &Kernel::signalUploadBlock,
            this,      &Widget::slotUploadBlock,
            Qt::BlockingQueuedConnection);
    connect(m_pKernel, &Kernel::signalDeleteFile,
            this,      &Widget::slotDeleteFileResult,
            Qt::BlockingQueuedConnection);
    connect(m_pKernel, &Kernel::signalSelectFile,
            this,      &Widget::slotSelectFile,
            Qt::BlockingQueuedConnection);
    connect(m_pKernel, &Kernel::signalShareLink,
            this,      &Widget::slotShareLink,
            Qt::BlockingQueuedConnection);
    connect(m_pKernel, &Kernel::signalGetLink,
            this,      &Widget::slotGetLink,
            Qt::BlockingQueuedConnection);
    connect(m_pKernel, &Kernel::signalDownloadBlock,
            this,      &Widget::slotDownloadBlock,
            Qt::BlockingQueuedConnection);
}

// ===========================================================================
// Helpers
// ===========================================================================

void Widget::addFileToTable(const QString& name, long long size,
                            const QString& time, int fileId)
{
    int row = m_pFileList->rowCount();
    m_pFileList->insertRow(row);
    m_pFileList->setRowHeight(row, 44);

    QTableWidgetItem* nameItem = new QTableWidgetItem(name);
    nameItem->setData(Qt::UserRole, fileId);
    QFont nameFont = nameItem->font();
    nameFont.setPointSize(12);
    nameItem->setFont(nameFont);
    m_pFileList->setItem(row, 0, nameItem);

    QString sizeStr;
    if (size < 1024)
        sizeStr = QStringLiteral("%1 B").arg(size);
    else if (size < 1024 * 1024)
        sizeStr = QStringLiteral("%1 KB").arg(size / 1024.0, 0, 'f', 1);
    else if (size < 1024LL * 1024 * 1024)
        sizeStr = QStringLiteral("%1 MB").arg(size / (1024.0 * 1024.0), 0, 'f', 2);
    else
        sizeStr = QStringLiteral("%1 GB").arg(size / (1024.0 * 1024.0 * 1024.0), 0, 'f', 2);

    QTableWidgetItem* sizeItem = new QTableWidgetItem(sizeStr);
    sizeItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_pFileList->setItem(row, 1, sizeItem);

    QTableWidgetItem* timeItem = new QTableWidgetItem(time);
    timeItem->setTextAlignment(Qt::AlignCenter);
    m_pFileList->setItem(row, 2, timeItem);

    m_pFileList->setItem(row, 3, new QTableWidgetItem(QString::number(fileId)));
}

void Widget::setProgress(int percent, const QString& text)
{
    m_pProgressBar->setValue(percent);
    m_pProgressBar->show();
    m_pStatusLabel->setText(text);
}

void Widget::hideProgress()
{
    m_pProgressBar->setValue(0);
    m_pProgressBar->hide();
}

// ===========================================================================
// Button actions (unchanged business logic)
// ===========================================================================

void Widget::slotUploadFile()
{
    if (m_bUploading) {
        QMessageBox::warning(this, QStringLiteral("\u63D0\u793A"),
                             QStringLiteral("\u4E0A\u4F20\u6B63\u5728\u8FDB\u884C\u4E2D\uFF01"));
        return;
    }

    QString filePath = QFileDialog::getOpenFileName(
        this, QStringLiteral("\u9009\u62E9\u8981\u4E0A\u4F20\u7684\u6587\u4EF6"));
    if (filePath.isEmpty())
        return;

    QFileInfo fi(filePath);
    QString   fileName = fi.fileName();
    qint64    fileSize = fi.size();

    if (fileSize <= 0) {
        QMessageBox::warning(this, QStringLiteral("\u9519\u8BEF"),
                             QStringLiteral("\u6587\u4EF6\u4E3A\u7A7A\uFF01"));
        return;
    }

    setProgress(0, QStringLiteral("\u6B63\u5728\u8BA1\u7B97MD5..."));

    QFile md5File(filePath);
    if (!md5File.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(this, QStringLiteral("\u9519\u8BEF"),
                             QStringLiteral("\u65E0\u6CD5\u6253\u5F00\u6587\u4EF6\uFF01"));
        hideProgress();
        return;
    }
    QCryptographicHash hash(QCryptographicHash::Md5);
    while (!md5File.atEnd())
        hash.addData(md5File.read(BLOCK_SIZE));
    md5File.close();

    QByteArray md5Hex = hash.result().toHex();

    STRU_UPLOADFILEINFO_RQ rq;
    std::memset(&rq, 0, sizeof(rq));
    rq.m_nType     = _uploadfileinfo_rq;
    rq.m_nUserId   = m_nUserId;
    rq.m_nFileSize = fileSize;

    QByteArray nb = fileName.toUtf8().left(sizeof(rq.m_szFileName) - 1);
    std::memcpy(rq.m_szFileName, nb.constData(), nb.size());
    std::memcpy(rq.m_szFileMD5, md5Hex.constData(),
                qMin((size_t)md5Hex.size(), sizeof(rq.m_szFileMD5) - 1));

    m_bUploading       = true;
    m_nUploadFileId    = 0;
    m_nUploadFilePos   = 0;
    m_strUploadFilePath = filePath;
    m_pUploadFile      = nullptr;

    m_pKernel->sendData((char*)&rq, sizeof(rq));
    setProgress(0, QStringLiteral("\u6B63\u5728\u4E0A\u4F20\u6587\u4EF6\u4FE1\u606F..."));
}

void Widget::slotUploadFolder()
{
    if (m_bUploading) {
        QMessageBox::warning(this, QStringLiteral("\u63D0\u793A"),
                             QStringLiteral("\u4E0A\u4F20\u6B63\u5728\u8FDB\u884C\u4E2D\uFF01"));
        return;
    }

    QString dir = QFileDialog::getExistingDirectory(
        this, QStringLiteral("\u9009\u62E9\u8981\u4E0A\u4F20\u7684\u6587\u4EF6\u5939"));
    if (dir.isEmpty())
        return;

    QString dirName = QFileInfo(dir).fileName();
    if (dirName.isEmpty()) dirName = QStringLiteral("\u65E0\u540D\u6587\u4EF6\u5939");
    QString zipPath = QDir::tempPath() + "/" + dirName + ".zip";
    QFile::remove(zipPath);

    m_pStatusLabel->setText(QStringLiteral("\u6B63\u5728\u538B\u7F29\u6587\u4EF6\u5939..."));
    QApplication::processEvents();

    QProcess proc;
    QString escapedDir = QString(dir).replace("'", "''");
    QString escapedZip = QString(zipPath).replace("'", "''");
    proc.start("powershell", QStringList()
        << "-NoProfile" << "-Command"
        << QString("Compress-Archive -LiteralPath '%1' -DestinationPath '%2'")
               .arg(escapedDir, escapedZip));
    proc.waitForFinished(-1);

    if (proc.exitCode() != 0 || !QFile::exists(zipPath)) {
        QMessageBox::warning(this, QStringLiteral("\u9519\u8BEF"),
                             QStringLiteral("\u6587\u4EF6\u5939\u538B\u7F29\u5931\u8D25\uFF01"));
        m_pStatusLabel->setText(QStringLiteral("\u538B\u7F29\u5931\u8D25"));
        return;
    }

    qint64 fileSize = QFileInfo(zipPath).size();
    if (fileSize <= 0) {
        QMessageBox::information(this, QStringLiteral("\u63D0\u793A"),
                                 QStringLiteral("\u6587\u4EF6\u5939\u4E3A\u7A7A\uFF01"));
        QFile::remove(zipPath);
        m_pStatusLabel->setText(QStringLiteral("\u6587\u4EF6\u5939\u4E3A\u7A7A"));
        return;
    }

    // Hash the zip file
    QFile md5File(zipPath);
    if (!md5File.open(QIODevice::ReadOnly)) {
        QFile::remove(zipPath);
        QMessageBox::warning(this, QStringLiteral("\u9519\u8BEF"),
                             QStringLiteral("\u65E0\u6CD5\u8BFB\u53D6\u538B\u7F29\u6587\u4EF6\uFF01"));
        m_pStatusLabel->setText(QStringLiteral("\u538B\u7F29\u5931\u8D25"));
        return;
    }
    QCryptographicHash hash(QCryptographicHash::Md5);
    while (!md5File.atEnd())
        hash.addData(md5File.read(BLOCK_SIZE));
    md5File.close();
    QByteArray md5Hex = hash.result().toHex();

    m_strTempZipFile = zipPath;
    m_strUploadFilePath = zipPath;
    m_bUploading = true;
    m_nUploadFileId = 0;
    m_nUploadFilePos = 0;
    m_pUploadFile = nullptr;

    QString zipDisplayName = dirName + ".zip";
    STRU_UPLOADFILEINFO_RQ rq;
    std::memset(&rq, 0, sizeof(rq));
    rq.m_nType = _uploadfileinfo_rq;
    rq.m_nUserId = m_nUserId;
    rq.m_nParentId = 0;
    rq.m_nFileSize = fileSize;
    QByteArray nb = zipDisplayName.toUtf8().left(sizeof(rq.m_szFileName) - 1);
    std::memcpy(rq.m_szFileName, nb.constData(), nb.size());
    std::memcpy(rq.m_szFileMD5, md5Hex.constData(),
                qMin((size_t)md5Hex.size(), sizeof(rq.m_szFileMD5) - 1));
    m_pKernel->sendData((char*)&rq, sizeof(rq));
    m_pStatusLabel->setText(QStringLiteral("\u6B63\u5728\u4E0A\u4F20 %1").arg(zipDisplayName));
}

void Widget::slotDownloadFile()
{
    int row = m_pFileList->currentRow();
    if (row < 0) {
        QMessageBox::warning(this, QStringLiteral("\u63D0\u793A"),
                             QStringLiteral("\u8BF7\u5148\u9009\u62E9\u4E00\u4E2A\u6587\u4EF6\uFF01"));
        return;
    }
    if (m_bDownloading) {
        QMessageBox::warning(this, QStringLiteral("\u63D0\u793A"),
                             QStringLiteral("\u4E0B\u8F7D\u6B63\u5728\u8FDB\u884C\u4E2D\uFF01"));
        return;
    }

    QString fileName = m_pFileList->item(row, 0)->text();
    int     fileId   = m_pFileList->item(row, 0)->data(Qt::UserRole).toInt();

    QString savePath = QFileDialog::getSaveFileName(
        this, QStringLiteral("\u4FDD\u5B58\u6587\u4EF6"), fileName);
    if (savePath.isEmpty())
        return;

    QFileInfo existingInfo(savePath);
    if (existingInfo.exists() && existingInfo.size() > 0) {
        m_nDownloadResumePos = existingInfo.size();
        m_pDownloadFile = new QFile(savePath);
        if (!m_pDownloadFile->open(QIODevice::Append)) {
            QMessageBox::warning(this, QStringLiteral("\u9519\u8BEF"),
                                 QStringLiteral("\u65E0\u6CD5\u6253\u5F00\u6587\u4EF6\u7EED\u4F20\uFF01"));
            delete m_pDownloadFile;
            m_pDownloadFile = nullptr;
            return;
        }
        setProgress(50, QStringLiteral("\u68C0\u6D4B\u5230\u5DF2\u6709\u6587\u4EF6\uFF0C\u4ECE%1\u5B57\u8282\u5904\u7EED\u4F20...").arg(m_nDownloadResumePos));
    } else {
        m_nDownloadResumePos = 0;
        m_pDownloadFile = new QFile(savePath);
        if (!m_pDownloadFile->open(QIODevice::WriteOnly)) {
            QMessageBox::warning(this, QStringLiteral("\u9519\u8BEF"),
                                 QStringLiteral("\u65E0\u6CD5\u6253\u5F00\u6587\u4EF6\u5199\u5165\uFF01"));
            delete m_pDownloadFile;
            m_pDownloadFile = nullptr;
            return;
        }
    }

    m_bDownloading      = true;
    m_nDownloadFilePos  = m_nDownloadResumePos;
    m_nDownloadFileSize = 0;
    m_strDownloadPath   = savePath;

    STRU_DOWNLOADFILEBLOCK_RQ rq;
    std::memset(&rq, 0, sizeof(rq));
    rq.m_nType      = _downloadfileblock_rq;
    rq.m_nUserId    = m_nUserId;
    rq.m_nFileId    = fileId;
    rq.m_nResumePos = m_nDownloadResumePos;

    QByteArray nb = fileName.toUtf8().left(sizeof(rq.m_szFileName) - 1);
    std::memcpy(rq.m_szFileName, nb.constData(), nb.size());

    m_pKernel->sendData((char*)&rq, sizeof(rq));
    setProgress(0, QStringLiteral("\u6B63\u5728\u4E0B\u8F7D..."));
}

void Widget::slotDeleteFile()
{
    int row = m_pFileList->currentRow();
    if (row < 0) {
        QMessageBox::warning(this, QStringLiteral("\u63D0\u793A"),
                             QStringLiteral("\u8BF7\u5148\u9009\u62E9\u4E00\u4E2A\u6587\u4EF6\uFF01"));
        return;
    }

    QString fileName = m_pFileList->item(row, 0)->text();
    int     fileId   = m_pFileList->item(row, 0)->data(Qt::UserRole).toInt();

    auto reply = QMessageBox::question(
        this,         QStringLiteral("\u786E\u8BA4\u5220\u9664"),
        QStringLiteral("\u786E\u5B9A\u8981\u5220\u9664 '%1' \u5417\uFF1F").arg(fileName),
        QMessageBox::Yes | QMessageBox::No);

    if (reply != QMessageBox::Yes)
        return;

    STRU_DELETEFILE_RQ rq;
    std::memset(&rq, 0, sizeof(rq));
    rq.m_nType   = _deletefile_rq;
    rq.m_nUserId = m_nUserId;
    rq.m_nFileId = fileId;

    QByteArray nb = fileName.toUtf8().left(sizeof(rq.m_szFileName) - 1);
    std::memcpy(rq.m_szFileName, nb.constData(), nb.size());

    m_pKernel->sendData((char*)&rq, sizeof(rq));
    m_pStatusLabel->setText(QStringLiteral("\u6B63\u5728\u5220\u9664..."));
}

void Widget::slotShareFile()
{
    int row = m_pFileList->currentRow();
    if (row < 0) {
        QMessageBox::warning(this, QStringLiteral("\u63D0\u793A"),
                             QStringLiteral("\u8BF7\u5148\u9009\u62E9\u4E00\u4E2A\u6587\u4EF6\uFF01"));
        return;
    }

    QString fileName = m_pFileList->item(row, 0)->text();
    int     fileId   = m_pFileList->item(row, 0)->data(Qt::UserRole).toInt();

    STRU_SHARELINK_RQ rq;
    std::memset(&rq, 0, sizeof(rq));
    rq.m_nType   = _sharelink_rq;
    rq.m_nUserId = m_nUserId;
    rq.m_nFileId = fileId;

    QByteArray nb = fileName.toUtf8().left(sizeof(rq.m_szFileName) - 1);
    std::memcpy(rq.m_szFileName, nb.constData(), nb.size());

    m_pKernel->sendData((char*)&rq, sizeof(rq));
    m_pStatusLabel->setText(QStringLiteral("\u6B63\u5728\u5206\u4EAB..."));
}

void Widget::slotExtractFile()
{
    bool ok = false;
    QString code = QInputDialog::getText(
        this,         QStringLiteral("\u63D0\u53D6\u6587\u4EF6"),
        QStringLiteral("\u8BF7\u8F93\u5165\u63D0\u53D6\u7801:"),
        QLineEdit::Normal, QString(), &ok);

    if (!ok || code.trimmed().isEmpty())
        return;

    STRU_GETLINK_RQ rq;
    std::memset(&rq, 0, sizeof(rq));
    rq.m_nType   = _getlink_rq;
    rq.m_nUserId = m_nUserId;

    QByteArray cb = code.trimmed().toUtf8().left(sizeof(rq.m_szCode) - 1);
    std::memcpy(rq.m_szCode, cb.constData(), cb.size());

    m_pKernel->sendData((char*)&rq, sizeof(rq));
    m_pStatusLabel->setText(QStringLiteral("\u6B63\u5728\u63D0\u53D6..."));
}

void Widget::slotSearchFile()
{
    QString key = m_pSearchEdit->text().trimmed();

    STRU_SELECTFILE_RQ rq;
    std::memset(&rq, 0, sizeof(rq));
    rq.m_nType   = _selectfile_rq;
    rq.m_nUserId = m_nUserId;

    QByteArray kb = key.toUtf8().left(sizeof(rq.m_szKey) - 1);
    std::memcpy(rq.m_szKey, kb.constData(), kb.size());

    m_pKernel->sendData((char*)&rq, sizeof(rq));
    m_pFileList->setRowCount(0);
    m_pStatusLabel->setText(QStringLiteral("\u6B63\u5728\u641C\u7D22..."));
}

void Widget::slotRefresh()
{
    m_pFileList->setRowCount(0);
    m_pStatusLabel->setText(QStringLiteral("\u6B63\u5728\u5237\u65B0..."));
    requestFileList();
}

// ===========================================================================
// Kernel response slots (unchanged business logic)
// ===========================================================================

void Widget::slotFileList(int count, QString name,
                          long long size, QString time, int fileId, int fileType)
{
    if (count == 0 && name.isEmpty()) {
        m_pStatusLabel->setText(QStringLiteral("\u6682\u65E0\u6587\u4EF6"));
        return;
    }
    addFileToTable(fileType == 1
        ? QStringLiteral("[%1] %2").arg(QStringLiteral("\u6587\u4EF6\u5939"), name)
        : name, size, time, fileId);
    m_pStatusLabel->setText(
        QStringLiteral("\u5171 %1 \u4E2A\u6587\u4EF6").arg(count));
}

void Widget::slotUploadInfo(int result, int fileId, long long filePos)
{
    if (!m_bUploading) return;

    if (result == 0) {
        m_nUploadFileId  = fileId;
        m_nUploadFilePos = filePos;

        m_pUploadFile = new QFile(m_strUploadFilePath);
        if (!m_pUploadFile->open(QIODevice::ReadOnly)) {
            m_bUploading = false;
            delete m_pUploadFile;
            m_pUploadFile = nullptr;
            hideProgress();
            QMessageBox::warning(this, QStringLiteral("\u9519\u8BEF"),
                                 QStringLiteral("\u65E0\u6CD5\u6253\u5F00\u6587\u4EF6\u4E0A\u4F20\uFF01"));
            return;
        }
        m_pUploadFile->seek(m_nUploadFilePos);
        sendNextUploadBlock();
    } else if (result == 1) {
        m_bUploading = false;
        QMessageBox::information(this, QStringLiteral("\u6210\u529F"),
                                 QStringLiteral("\u6587\u4EF6\u79D2\u4F20\u6210\u529F\uFF01"));
        hideProgress();
        m_pStatusLabel->setText(QStringLiteral("\u79D2\u4F20\u5B8C\u6210"));
        requestFileList();
    } else if (result == 2) {
        m_nUploadFileId  = fileId;
        m_nUploadFilePos = filePos;

        m_pUploadFile = new QFile(m_strUploadFilePath);
        if (!m_pUploadFile->open(QIODevice::ReadOnly)) {
            m_bUploading = false;
            delete m_pUploadFile;
            m_pUploadFile = nullptr;
            hideProgress();
            QMessageBox::warning(this, QStringLiteral("\u9519\u8BEF"),
                                 QStringLiteral("\u65E0\u6CD5\u6253\u5F00\u6587\u4EF6\u4E0A\u4F20\uFF01"));
            return;
        }
        m_pUploadFile->seek(m_nUploadFilePos);
        QFileInfo fi2(m_strUploadFilePath);
        int resumePct = fi2.size() > 0 ? (int)((double)m_nUploadFilePos / fi2.size() * 100.0) : 0;
        setProgress(resumePct, QStringLiteral("\u7EE7\u7EED\u65AD\u70B9\u7EED\u4F20..."));
        sendNextUploadBlock();
    } else if (result == 3) {
        m_bUploading = false;
        QMessageBox::information(this, QStringLiteral("\u63D0\u793A"),
                                 QStringLiteral("\u6587\u4EF6\u5DF2\u5B58\u5728\uFF01"));
        hideProgress();
        m_pStatusLabel->setText(QStringLiteral("\u4E0A\u4F20\u5DF2\u53D6\u6D88"));
    } else {
        m_bUploading = false;
        QMessageBox::warning(this, QStringLiteral("\u9519\u8BEF"),
                             QStringLiteral("\u4E0A\u4F20\u4FE1\u606F\u8BF7\u6C42\u5931\u8D25\uFF01"));
        hideProgress();
        m_pStatusLabel->setText(QStringLiteral("\u4E0A\u4F20\u5931\u8D25"));
    }
}

void Widget::sendNextUploadBlock()
{
    if (!m_pUploadFile) return;

    QByteArray block = m_pUploadFile->read(BLOCK_SIZE);
    if (block.isEmpty()) {
        m_bUploading = false;
        m_pUploadFile->close();
        delete m_pUploadFile;
        m_pUploadFile = nullptr;
        hideProgress();

        // Clean up temp zip file if this was a folder upload
        if (!m_strTempZipFile.isEmpty()) {
            QFile::remove(m_strTempZipFile);
            m_strTempZipFile.clear();
        }

        QMessageBox::information(this, QStringLiteral("\u6210\u529F"),
                                 QStringLiteral("\u6587\u4EF6\u4E0A\u4F20\u5B8C\u6210\uFF01"));
        m_pStatusLabel->setText(QStringLiteral("\u4E0A\u4F20\u5B8C\u6210"));
        requestFileList();
        return;
    }

    STRU_UPLOADFILEBLOCK_RQ rq;
    std::memset(&rq, 0, sizeof(rq));
    rq.m_nType    = _uploadfileblock_rq;
    rq.m_nUserId  = m_nUserId;
    rq.m_nFileId  = m_nUploadFileId;
    rq.m_nFilePos = m_nUploadFilePos;
    std::memcpy(rq.m_szBuf, block.constData(), block.size());

    m_pKernel->sendData((char*)&rq, sizeof(rq));
    m_nUploadFilePos += block.size();

    QFileInfo fi(m_strUploadFilePath);
    int pct = (int)((double)m_nUploadFilePos / fi.size() * 100.0);
    setProgress(pct, QStringLiteral("\u4E0A\u4F20\u4E2D... %1%").arg(pct));
}

void Widget::slotUploadBlock(int result)
{
    if (!m_bUploading || !m_pUploadFile) return;

    if (result != 0) {
        m_bUploading = false;
        m_pUploadFile->close();
        delete m_pUploadFile;
        m_pUploadFile = nullptr;
        QMessageBox::warning(this, QStringLiteral("\u9519\u8BEF"),
                             QStringLiteral("\u4E0A\u4F20\u6570\u636E\u5757\u5931\u8D25\uFF01"));
        hideProgress();
        m_pStatusLabel->setText(QStringLiteral("\u4E0A\u4F20\u5931\u8D25"));
        return;
    }

    sendNextUploadBlock();
}

void Widget::slotDeleteFileResult(int result)
{
    if (result == 0) {
        m_pStatusLabel->setText(QStringLiteral("\u6587\u4EF6\u5DF2\u5220\u9664"));
        requestFileList();
    } else {
        QMessageBox::warning(this, QStringLiteral("\u9519\u8BEF"),
                             QStringLiteral("\u5220\u9664\u5931\u8D25\uFF01"));
        m_pStatusLabel->setText(QStringLiteral("\u5220\u9664\u5931\u8D25"));
    }
}

void Widget::slotSelectFile(int count, QString name,
                            long long size, QString time)
{
    addFileToTable(name, size, time, 0);
    m_pStatusLabel->setText(
        QStringLiteral("\u641C\u7D22\u7ED3\u679C: %1 \u4E2A\u6587\u4EF6").arg(count));
}

void Widget::slotShareLink(int result, QString fileName, QString code)
{
    if (result == 0) {
        QMessageBox::information(
            this, QStringLiteral("\u5206\u4EAB\u94FE\u63A5"),
            QStringLiteral("\u6587\u4EF6: %1\n\u63D0\u53D6\u7801: %2\n\n"
                           "\u5C06\u6B64\u63D0\u53D6\u7801\u5206\u4EAB\u7ED9\u5176\u4ED6\u4EBA\u5373\u53EF\u8BBF\u95EE\u6B64\u6587\u4EF6\u3002")
                .arg(fileName).arg(code));
        m_pStatusLabel->setText(QStringLiteral("\u5206\u4EAB\u94FE\u63A5\u5DF2\u751F\u6210"));
    } else {
        QMessageBox::warning(this, QStringLiteral("\u9519\u8BEF"),
                             QStringLiteral("\u5206\u4EAB\u5931\u8D25\uFF01"));
        m_pStatusLabel->setText(QStringLiteral("\u5206\u4EAB\u5931\u8D25"));
    }
}

void Widget::slotGetLink(int result, int fileId,
                         QString fileName, long long fileSize)
{
    if (result == 0) {
        QMessageBox::information(
            this, QStringLiteral("\u6210\u529F"),
            QStringLiteral("\u6587\u4EF6 '%1' \u5DF2\u6DFB\u52A0\u5230\u60A8\u7684\u6587\u4EF6\u5217\u8868\uFF01")
                .arg(fileName));
        m_pStatusLabel->setText(QStringLiteral("\u6587\u4EF6\u5DF2\u63D0\u53D6"));
        requestFileList();
    } else {
        QMessageBox::warning(this, QStringLiteral("\u9519\u8BEF"),
                             QStringLiteral("\u63D0\u53D6\u5931\u8D25\uFF01\n"
                                            "\u63D0\u53D6\u7801\u65E0\u6548\u6216\u4E0D\u80FD\u63D0\u53D6\u81EA\u5DF1\u7684\u6587\u4EF6\u3002"));
        m_pStatusLabel->setText(QStringLiteral("\u63D0\u53D6\u5931\u8D25"));
    }
}

void Widget::slotDownloadBlock(int result, long long filePos,
                               long long fileSize, QByteArray data)
{
    if (!m_bDownloading || !m_pDownloadFile) return;

    if (result != 0) {
        m_bDownloading = false;
        m_pDownloadFile->close();
        delete m_pDownloadFile;
        m_pDownloadFile = nullptr;
        QMessageBox::warning(this, QStringLiteral("\u9519\u8BEF"),
                             QStringLiteral("\u4E0B\u8F7D\u5931\u8D25\uFF01"));
        hideProgress();
        m_pStatusLabel->setText(QStringLiteral("\u4E0B\u8F7D\u5931\u8D25"));
        return;
    }

    m_nDownloadFileSize = fileSize;

    qint64 validBytes = BLOCK_SIZE;
    if (filePos + BLOCK_SIZE > fileSize)
        validBytes = fileSize - filePos;

    m_pDownloadFile->write(data.constData(), validBytes);
    m_nDownloadFilePos = filePos + validBytes;

    int pct = (int)((double)m_nDownloadFilePos / m_nDownloadFileSize * 100.0);
    setProgress(pct, QStringLiteral("\u4E0B\u8F7D\u4E2D... %1%").arg(pct));

    if (m_nDownloadFilePos >= m_nDownloadFileSize) {
        m_bDownloading = false;
        m_pDownloadFile->close();
        delete m_pDownloadFile;
        m_pDownloadFile = nullptr;
        QMessageBox::information(this, QStringLiteral("\u6210\u529F"),
                                 QStringLiteral("\u4E0B\u8F7D\u5B8C\u6210\uFF01"));
        hideProgress();
        m_pStatusLabel->setText(QStringLiteral("\u4E0B\u8F7D\u5B8C\u6210"));
    }
}
