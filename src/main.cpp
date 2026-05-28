#include <QApplication>
#include "app_config.h"

// Forward declaration - will be implemented in UI module
class LoginWindow;

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName("PsychClient");
    app.setApplicationVersion("1.0.0");
    app.setOrganizationName("PsychSystem");

    // Set application style
    app.setStyle("Fusion");

    // LoginWindow will be created when UI module is ready
    // For now, just verify the app starts
    qInfo() << "Psychology Counseling Client starting...";
    qInfo() << "Connecting to server:" << AppConfig::SERVER_HOST
            << "TCP:" << AppConfig::TCP_PORT
            << "WS:" << AppConfig::WS_PORT;

    return app.exec();
}
