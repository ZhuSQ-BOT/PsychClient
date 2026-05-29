#include "ui/login_window.h"
#include "ui/main_window.h"
#include "network/tcp_client.h"
#include "app_config.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QJsonDocument>
#include <QJsonObject>

LoginWindow::LoginWindow(QWidget* parent) : QWidget(parent) {
    setWindowTitle("心理辅助诊疗与社区系统 - 登录");
    setFixedSize(420, 500);
    setupUi();

    connect(&TcpClient::instance(), &TcpClient::connected,
            this, &LoginWindow::onConnected);
    connect(&TcpClient::instance(), &TcpClient::disconnected,
            this, &LoginWindow::onDisconnected);
    connect(&TcpClient::instance(), &TcpClient::errorOccurred,
            this, &LoginWindow::onServerError);
}

void LoginWindow::setupUi() {
    auto* mainLayout = new QVBoxLayout(this);

    // Title
    auto* titleLabel = new QLabel("心理辅助诊疗与社区系统");
    titleLabel->setAlignment(Qt::AlignCenter);
    titleLabel->setStyleSheet("font-size: 20px; font-weight: bold; color: #2196F3; padding: 10px;");
    mainLayout->addWidget(titleLabel);

    // Server connection group
    auto* connGroup = new QGroupBox("服务器连接");
    auto* connLayout = new QHBoxLayout(connGroup);
    m_serverHostEdit = new QLineEdit(AppConfig::SERVER_HOST);
    m_serverHostEdit->setPlaceholderText("服务器地址");
    m_serverPortEdit = new QLineEdit(QString::number(AppConfig::TCP_PORT));
    m_serverPortEdit->setFixedWidth(80);
    m_serverPortEdit->setPlaceholderText("端口");
    m_connectBtn = new QPushButton("连接");
    m_connectionStatusLabel = new QLabel("未连接");
    m_connectionStatusLabel->setStyleSheet("color: red;");
    connLayout->addWidget(m_serverHostEdit);
    connLayout->addWidget(m_serverPortEdit);
    connLayout->addWidget(m_connectBtn);
    connLayout->addWidget(m_connectionStatusLabel);
    mainLayout->addWidget(connGroup);

    connect(m_connectBtn, &QPushButton::clicked, this, &LoginWindow::onConnect);

    // Stacked widget for login/register
    m_stackedWidget = new QStackedWidget();
    mainLayout->addWidget(m_stackedWidget);

    // Login page
    auto* loginWidget = new QWidget();
    m_stackedWidget->addWidget(loginWidget);
    setupLoginTab();

    // Register page
    auto* registerWidget = new QWidget();
    m_stackedWidget->addWidget(registerWidget);
    setupRegisterTab();

    m_stackedWidget->setCurrentIndex(0);

    // Auto-connect
    onConnect();
}

void LoginWindow::setupLoginTab() {
    auto* widget = m_stackedWidget->widget(0);
    auto* layout = new QVBoxLayout(widget);

    auto* group = new QGroupBox("用户登录");
    auto* formLayout = new QFormLayout(group);

    m_loginUsernameEdit = new QLineEdit();
    m_loginUsernameEdit->setPlaceholderText("请输入用户名");
    m_loginPasswordEdit = new QLineEdit();
    m_loginPasswordEdit->setEchoMode(QLineEdit::Password);
    m_loginPasswordEdit->setPlaceholderText("请输入密码");

    formLayout->addRow("用户名:", m_loginUsernameEdit);
    formLayout->addRow("密码:", m_loginPasswordEdit);

    m_loginBtn = new QPushButton("登 录");
    m_loginBtn->setStyleSheet(
        "QPushButton { background-color: #2196F3; color: white; "
        "padding: 10px; font-size: 14px; border-radius: 5px; }"
        "QPushButton:hover { background-color: #1976D2; }");

    m_switchToRegisterBtn = new QPushButton("没有账号？点击注册");
    m_switchToRegisterBtn->setFlat(true);
    m_switchToRegisterBtn->setStyleSheet("color: #2196F3;");

    layout->addWidget(group);
    layout->addWidget(m_loginBtn);
    layout->addWidget(m_switchToRegisterBtn);

    connect(m_loginBtn, &QPushButton::clicked, this, &LoginWindow::onLogin);
    connect(m_switchToRegisterBtn, &QPushButton::clicked, this, &LoginWindow::switchToRegister);
    connect(m_loginPasswordEdit, &QLineEdit::returnPressed, this, &LoginWindow::onLogin);
}

void LoginWindow::setupRegisterTab() {
    auto* widget = m_stackedWidget->widget(1);
    auto* layout = new QVBoxLayout(widget);

    auto* group = new QGroupBox("用户注册");
    auto* formLayout = new QFormLayout(group);

    m_regUsernameEdit = new QLineEdit();
    m_regUsernameEdit->setPlaceholderText("3-50 个字符");
    m_regPasswordEdit = new QLineEdit();
    m_regPasswordEdit->setEchoMode(QLineEdit::Password);
    m_regPasswordEdit->setPlaceholderText("至少 6 个字符");
    m_regConfirmPasswordEdit = new QLineEdit();
    m_regConfirmPasswordEdit->setEchoMode(QLineEdit::Password);
    m_regEmailEdit = new QLineEdit();
    m_regEmailEdit->setPlaceholderText("可选");
    m_regNicknameEdit = new QLineEdit();
    m_regNicknameEdit->setPlaceholderText("可选，默认使用用户名");

    formLayout->addRow("用户名:", m_regUsernameEdit);
    formLayout->addRow("密码:", m_regPasswordEdit);
    formLayout->addRow("确认密码:", m_regConfirmPasswordEdit);
    formLayout->addRow("邮箱:", m_regEmailEdit);
    formLayout->addRow("昵称:", m_regNicknameEdit);

    m_registerBtn = new QPushButton("注 册");
    m_registerBtn->setStyleSheet(
        "QPushButton { background-color: #4CAF50; color: white; "
        "padding: 10px; font-size: 14px; border-radius: 5px; }"
        "QPushButton:hover { background-color: #388E3C; }");

    m_switchToLoginBtn = new QPushButton("已有账号？点击登录");
    m_switchToLoginBtn->setFlat(true);
    m_switchToLoginBtn->setStyleSheet("color: #2196F3;");

    layout->addWidget(group);
    layout->addWidget(m_registerBtn);
    layout->addWidget(m_switchToLoginBtn);

    connect(m_registerBtn, &QPushButton::clicked, this, &LoginWindow::onRegister);
    connect(m_switchToLoginBtn, &QPushButton::clicked, this, &LoginWindow::switchToLogin);
}

void LoginWindow::onConnect() {
    QString host = m_serverHostEdit->text().trimmed();
    int port = m_serverPortEdit->text().toInt();

    if (host.isEmpty() || port <= 0) {
        showError("请输入有效的服务器地址和端口");
        return;
    }

    m_connectionStatusLabel->setText("连接中...");
    m_connectionStatusLabel->setStyleSheet("color: orange;");
    m_connectBtn->setEnabled(false);

    TcpClient::instance().connectToServer(host, port);
}

void LoginWindow::onConnected() {
    m_isConnected = true;
    m_connectionStatusLabel->setText("已连接");
    m_connectionStatusLabel->setStyleSheet("color: green;");
    m_connectBtn->setEnabled(false);
}

void LoginWindow::onDisconnected() {
    m_isConnected = false;
    m_connectionStatusLabel->setText("已断开");
    m_connectionStatusLabel->setStyleSheet("color: red;");
    m_connectBtn->setEnabled(true);
}

void LoginWindow::onLogin() {
    if (!m_isConnected) {
        showError("请先连接到服务器");
        return;
    }

    QString username = m_loginUsernameEdit->text().trimmed();
    QString password = m_loginPasswordEdit->text();

    if (username.isEmpty() || password.isEmpty()) {
        showError("用户名和密码不能为空");
        return;
    }

    m_loginBtn->setEnabled(false);
    m_loginBtn->setText("登录中...");

    QJsonObject payload;
    payload["username"] = username;
    payload["password"] = password;

    Message msg(Protocol::MessageType::LOGIN_REQUEST, 0, payload);
    TcpClient::instance().send(msg, [this](const Message& resp) {
        QJsonObject data = resp.payload();
        int code = data["code"].toInt();

        if (code == static_cast<int>(Protocol::ErrorCode::SUCCESS)) {
            QJsonObject user = data["data"].toObject()["user"].toObject();
            TcpClient::instance().setCurrentUserId(user["userId"].toInt());
            TcpClient::instance().setCurrentUsername(user["username"].toString());
            TcpClient::instance().setCurrentToken(user["token"].toString());
            TcpClient::instance().setCurrentRole(user["role"].toString());

            // Open main window
            auto* mainWindow = new MainWindow();
            mainWindow->show();
            this->close();
            this->deleteLater();
        } else {
            showError(data["message"].toString("登录失败"));
            m_loginBtn->setEnabled(true);
            m_loginBtn->setText("登 录");
        }
    });
}

void LoginWindow::onRegister() {
    if (!m_isConnected) {
        showError("请先连接到服务器");
        return;
    }

    QString username = m_regUsernameEdit->text().trimmed();
    QString password = m_regPasswordEdit->text();
    QString confirmPassword = m_regConfirmPasswordEdit->text();
    QString email = m_regEmailEdit->text().trimmed();
    QString nickname = m_regNicknameEdit->text().trimmed();

    if (username.isEmpty() || password.isEmpty()) {
        showError("用户名和密码不能为空");
        return;
    }
    if (password != confirmPassword) {
        showError("两次输入的密码不一致");
        return;
    }
    if (password.length() < 6) {
        showError("密码长度至少为 6 个字符");
        return;
    }

    m_registerBtn->setEnabled(false);
    m_registerBtn->setText("注册中...");

    QJsonObject payload;
    payload["username"] = username;
    payload["password"] = password;
    payload["email"] = email;
    payload["nickname"] = nickname;

    Message msg(Protocol::MessageType::REGISTER_REQUEST, 0, payload);
    TcpClient::instance().send(msg, [this](const Message& resp) {
        QJsonObject data = resp.payload();
        int code = data["code"].toInt();

        if (code == static_cast<int>(Protocol::ErrorCode::SUCCESS)) {
            QMessageBox::information(this, "注册成功", "注册成功！请使用新账号登录。");
            switchToLogin();
            m_loginUsernameEdit->setText(m_regUsernameEdit->text());
        } else {
            showError(data["message"].toString("注册失败"));
            m_registerBtn->setEnabled(true);
            m_registerBtn->setText("注 册");
        }
    });
}

void LoginWindow::switchToRegister() {
    m_stackedWidget->setCurrentIndex(1);
}

void LoginWindow::switchToLogin() {
    m_stackedWidget->setCurrentIndex(0);
}

void LoginWindow::onServerError(const QString& error) {
    showError("服务器错误: " + error);
}

void LoginWindow::showError(const QString& msg) {
    QMessageBox::warning(this, "提示", msg);
}
