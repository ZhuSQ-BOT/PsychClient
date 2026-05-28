#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#include <QString>

namespace AppConfig {
    // Server connection
    const QString SERVER_HOST = "127.0.0.1";
    constexpr int TCP_PORT = 9527;
    constexpr int WS_PORT = 9528;

    // Timeouts
    constexpr int CONNECT_TIMEOUT_MS = 10000;
    constexpr int REQUEST_TIMEOUT_MS = 15000;
    constexpr int HEARTBEAT_INTERVAL_MS = 25000;
    constexpr int RECONNECT_INTERVAL_MS = 5000;

    // UI
    constexpr int MAX_MESSAGE_DISPLAY = 500;
    constexpr int POSTS_PER_PAGE = 20;
    constexpr int MESSAGES_PER_PAGE = 50;
}

#endif // APP_CONFIG_H
