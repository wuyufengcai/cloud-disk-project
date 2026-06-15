#include "kernel.h"
#include "tcpnet.h"
#include "cmysql.h"
#include <cstdio>
#include <csignal>
#include <cstdlib>
#include <ctime>
#include <unistd.h>
#include <sys/stat.h>

static bool g_bRun = true;

void sigintHandler(int) {
    printf("\nShutting down server...\n");
    g_bRun = false;
}

int main() {
    signal(SIGINT, sigintHandler);
    signal(SIGPIPE, SIG_IGN);
    srand((unsigned int)time(nullptr));

    // Ensure base storage directory exists
    mkdir(STORAGE_PATH, 0755);

    // Database layer
    CMySql mysql;
    if (!mysql.ConnectMySql("localhost", "root", "123456", "disk")) {
        printf("Failed to connect to MySQL. Exiting.\n");
        return 1;
    }

    // Network layer
    TCPNet net;
    if (!net.initNetWork()) {
        printf("Failed to initialize network. Exiting.\n");
        return 1;
    }

    // Business logic layer (singleton)
    Kernel* kernel = Kernel::getInstance();
    kernel->init(&net, &mysql);

    // Wire network layer to kernel
    net.setDealDataFunc([](int clientId, const char* buf, int len) {
        Kernel::getInstance()->dealData(clientId, buf, len);
    });

    printf("Disk server started successfully.\n");

    // Main loop - keep running until Ctrl+C
    while (g_bRun) {
        sleep(1);
    }

    printf("Server stopped.\n");
    return 0;
}
