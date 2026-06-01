#include <QApplication>
#include "ui/login_window.h"
#include "ui/main_window.h"
#include "utils/auth_manager.h"
#include "network/tcp_client.h"
#include "app_config.h"
#include <QMessageBox>
#include <QTimer>
#include <QEventLoop>

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName("PsychClient");
    app.setApplicationVersion("1.0.0");
    app.setOrganizationName("PsychSystem");

    // Set application style
    app.setStyle("Fusion");

    qInfo() << "Psychology Counseling Client starting...";
    qInfo() << "Connecting to server:" << AppConfig::SERVER_HOST
            << "TCP:" << AppConfig::TCP_PORT
            << "WS:" << AppConfig::WS_PORT;

    // 检查是否有保存的登录凭证
    AuthManager& auth = AuthManager::instance();

    if (auth.hasSavedCredentials()) {
        qInfo() << "Found saved credentials, attempting auto-login...";

        // 加载凭证到TcpClient
        if (auth.loadCredentialsToClient()) {
            qInfo() << "Credentials loaded for user ID:" << TcpClient::instance().currentUserId();

            // 创建登录窗口（用于错误时显示）
            auto* loginWindow = new LoginWindow();

            // 用 QEventLoop 等待连接和验证结果
            QEventLoop loop;
            enum class AutoLoginResult { Pending, Success, Failed };
            AutoLoginResult result = AutoLoginResult::Pending;

            // 连接成功 → 验证 token
            QObject::connect(&TcpClient::instance(), &TcpClient::connected, [&]() {
                qInfo() << "Connected to server, validating token...";
                auth.validateToken([&](bool valid) {
                    if (valid) {
                        result = AutoLoginResult::Success;
                        qInfo() << "Token validation successful, opening main window...";
                        loop.quit();
                    } else {
                        result = AutoLoginResult::Failed;
                        qWarning() << "Token validation failed";
                        loop.quit();
                    }
                });
            });

            // 连接失败
            QObject::connect(&TcpClient::instance(), &TcpClient::errorOccurred,
                    [&](const QString& error) {
                qWarning() << "Connection failed:" << error;
                result = AutoLoginResult::Failed;
                loop.quit();
            });

            // 开始连接服务器（在连接信号之后）
            TcpClient::instance().connectToServer(AppConfig::SERVER_HOST, AppConfig::TCP_PORT);

            // 5 秒超时
            QTimer::singleShot(5000, [&]() {
                if (result == AutoLoginResult::Pending) {
                    qWarning() << "Connection timeout";
                    result = AutoLoginResult::Failed;
                    loop.quit();
                }
            });

            loop.exec(); // 阻塞等待结果

            if (result == AutoLoginResult::Success) {
                // Token 有效，直接进入主界面
                auto* mainWindow = new MainWindow();
                mainWindow->show();
                loginWindow->deleteLater();
                return app.exec();
            } else {
                // 验证失败，清除凭证并显示登录窗口
                auth.clearCredentials();
                loginWindow->show();
                return app.exec();
            }
        }
    }

    // 没有保存的凭证，显示登录窗口
    qInfo() << "No saved credentials, showing login window...";
    auto* loginWindow = new LoginWindow();
    loginWindow->show();

    return app.exec();
}
