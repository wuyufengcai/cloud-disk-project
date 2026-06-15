#include <QApplication>
#include <QTimer>
#include <QInputDialog>
#include "kernel.h"
#include "login.h"
#include "widget.h"

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);

    qRegisterMetaType<long long>("long long");

    // Get server IP – default 127.0.0.1, or pass as argument
    QString ip = "127.0.0.1";
    if (argc >= 2)
        ip = argv[1];

    Kernel kernel;
    kernel.init(ip.toUtf8().constData(), 8080);

    Login  login(&kernel);
    Widget widget(&kernel);

    // Check connection status after event loop starts
    QTimer::singleShot(500, [&]() {
        if (kernel.isConnected())
            login.setStatus(QStringLiteral("已连接服务器"), true);
        else
            login.setStatus(QStringLiteral("服务器未连接"), false);
    });

    QObject::connect(&login, &Login::signalLoginSuccess,
                     [&](int userId, QString user) {
                         widget.setUserInfo(userId, user);
                         widget.show();
                         login.close();
                         widget.requestFileList();
                     });

    login.show();

    return app.exec();
}
