#include <QApplication>
#include "ui/login_window.h"
#include "ui/main_window.h"
#include "utils/auth_manager.h"
#include "network/tcp_client.h"
#include "app_config.h"
#include <QMessageBox>
#include <QTimer>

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
        qInfo() << "Found saved credentials for user:" << auth.getSavedUsername();
        
        // 加载凭证到TcpClient
        if (auth.loadCredentialsToClient()) {
            // 连接到服务器
            TcpClient::instance().connectToServer(AppConfig::SERVER_HOST, AppConfig::TCP_PORT);
            
            // 创建登录窗口（但不显示），用于处理连接状态
            auto* loginWindow = new LoginWindow();
            
            // 等待连接成功后验证token
            QObject::connect(&TcpClient::instance(), &TcpClient::connected, [&]() {
                qInfo() << "Connected to server, validating token...";
                
                // 验证token是否有效
                auth.validateToken([&](bool valid) {
                    if (valid) {
                        qInfo() << "Token validation successful, opening main window...";
                        // Token有效，直接进入主界面
                        auto* mainWindow = new MainWindow();
                        mainWindow->show();
                        loginWindow->deleteLater();
                    } else {
                        qWarning() << "Token validation failed, showing login window...";
                        // Token无效，清除凭证并显示登录窗口
                        auth.clearCredentials();
                        loginWindow->show();
                    }
                });
            });
            
            // 连接失败处理
            QObject::connect(&TcpClient::instance(), &TcpClient::errorOccurred, [&](const QString& error) {
                qWarning() << "Connection failed:" << error;
                QMessageBox::warning(nullptr, "连接失败", 
                    "无法连接到服务器，请检查网络设置。\n错误信息：" + error);
                loginWindow->show();
            });
            
            // 设置超时：如果5秒内没有连接成功，显示登录窗口
            QTimer::singleShot(5000, [&]() {
                if (!TcpClient::instance().isConnected()) {
                    qWarning() << "Connection timeout, showing login window...";
                    loginWindow->show();
                }
            });
            
            return app.exec();
        }
    }
    
    // 没有保存的凭证，显示登录窗口
    qInfo() << "No saved credentials, showing login window...";
    auto* loginWindow = new LoginWindow();
    loginWindow->show();

    return app.exec();
}
