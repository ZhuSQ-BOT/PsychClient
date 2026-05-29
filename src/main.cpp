#include <QApplication>
#include "ui/login_window.h"
#include "app_config.h"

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

    // Heap-allocated: LoginWindow deletes itself via deleteLater()
    auto* loginWindow = new LoginWindow();
    loginWindow->show();

    return app.exec();
}
