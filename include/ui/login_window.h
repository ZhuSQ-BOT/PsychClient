#ifndef LOGIN_WINDOW_H
#define LOGIN_WINDOW_H

#include <QWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QStackedWidget>
#include <QMessageBox>

/**
 * @brief 登录/注册窗口
 *
 * 提供用户登录和注册界面，登录成功后打开主窗口。
 */
class LoginWindow : public QWidget {
    Q_OBJECT

public:
    explicit LoginWindow(QWidget* parent = nullptr);

private slots:
    void onConnect();
    void onLogin();
    void onRegister();
    void switchToRegister();
    void switchToLogin();
    void onConnected();
    void onDisconnected();
    void onServerError(const QString& error);

private:
    void setupUi();
    void setupLoginTab();
    void setupRegisterTab();
    void showError(const QString& msg);
    void resetConnectionUI();

    QStackedWidget* m_stackedWidget;

    // Connection
    QLineEdit* m_serverHostEdit;
    QLineEdit* m_serverPortEdit;
    QPushButton* m_connectBtn;
    QLabel* m_connectionStatusLabel;

    // Login
    QLineEdit* m_loginUsernameEdit;
    QLineEdit* m_loginPasswordEdit;
    QPushButton* m_loginBtn;
    QPushButton* m_switchToRegisterBtn;
    QPushButton* m_quitBtn;

    // Register
    QLineEdit* m_regUsernameEdit;
    QLineEdit* m_regPasswordEdit;
    QLineEdit* m_regConfirmPasswordEdit;
    QLineEdit* m_regEmailEdit;
    QLineEdit* m_regNicknameEdit;
    QPushButton* m_registerBtn;
    QPushButton* m_switchToLoginBtn;

    bool m_isConnected = false;

protected:
    void paintEvent(QPaintEvent*) override;
};

#endif // LOGIN_WINDOW_H
