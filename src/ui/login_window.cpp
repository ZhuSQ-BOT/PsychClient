#include "ui/login_window.h"
#include "ui/main_window.h"
#include "network/tcp_client.h"
#include "utils/auth_manager.h"
#include "utils/style_helper.h"
#include "app_config.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QJsonDocument>
#include <QJsonObject>
#include <QApplication>
#include <QMessageBox>
#include <QPalette>
#include <QGradient>
#include <QPainter>
#include <QPainterPath>

LoginWindow::LoginWindow(QWidget* parent) : QWidget(parent) {
    setWindowTitle("心灵港湾 - 心理辅助诊疗与社区系统");
    setMinimumSize(500, 650);
    setWindowFlags(Qt::Window | Qt::WindowTitleHint | Qt::CustomizeWindowHint);
    
    setupUi();

    connect(&TcpClient::instance(), &TcpClient::connected,
            this, &LoginWindow::onConnected);
    connect(&TcpClient::instance(), &TcpClient::disconnected,
            this, &LoginWindow::onDisconnected);
    connect(&TcpClient::instance(), &TcpClient::errorOccurred,
            this, &LoginWindow::onServerError);
}

void LoginWindow::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    QLinearGradient gradient(0, 0, 0, height());
    gradient.setColorAt(0, QColor(255, 245, 245));
    gradient.setColorAt(0.5, QColor(255, 235, 240));
    gradient.setColorAt(1, QColor(255, 248, 250));
    painter.fillRect(rect(), gradient);
    
    // 添加装饰性波浪线条
    painter.setPen(QColor(255, 182, 193, 30));
    painter.setBrush(Qt::NoBrush);
    QPainterPath wavePath;
    wavePath.moveTo(0, height() * 0.3);
    for (int x = 0; x < width(); x += 20) {
        wavePath.lineTo(x, height() * 0.3 + sin(x * 0.02) * 15);
    }
    painter.drawPath(wavePath);
}

void LoginWindow::setupUi() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(30, 30, 30, 30);
    mainLayout->setSpacing(20);

    // Logo区域
    auto* logoLayout = new QHBoxLayout();
    logoLayout->setAlignment(Qt::AlignCenter);
    
    auto* logoLabel = new QLabel();
    logoLabel->setText("🌱");
    logoLabel->setStyleSheet("font-size: 48px;");
    logoLayout->addWidget(logoLabel);
    
    mainLayout->addLayout(logoLayout);

    // Title
    auto* titleLabel = new QLabel("心灵港湾");
    titleLabel->setAlignment(Qt::AlignCenter);
    titleLabel->setStyleSheet(
        "font-size: 28px; font-weight: 600; color: #5D4E6D; letter-spacing: 8px;"
    );
    mainLayout->addWidget(titleLabel);

    auto* subtitleLabel = new QLabel("心理辅助诊疗与社区系统");
    subtitleLabel->setAlignment(Qt::AlignCenter);
    subtitleLabel->setStyleSheet(
        "font-size: 14px; color: #8B7B9A; margin-bottom: 10px;"
    );
    mainLayout->addWidget(subtitleLabel);

    // Server connection group
    auto* connGroup = new QWidget();
    connGroup->setStyleSheet(StyleHelper::cardStyle());
    auto* connLayout = new QHBoxLayout(connGroup);
    connLayout->setContentsMargins(15, 15, 15, 15);
    connLayout->setSpacing(10);
    
    m_serverHostEdit = new QLineEdit(AppConfig::SERVER_HOST);
    m_serverHostEdit->setPlaceholderText("服务器地址");
    m_serverHostEdit->setStyleSheet(StyleHelper::lineEditStyle());
    m_serverHostEdit->setFixedHeight(38);
    
    m_serverPortEdit = new QLineEdit(QString::number(AppConfig::TCP_PORT));
    m_serverPortEdit->setFixedWidth(100);
    m_serverPortEdit->setPlaceholderText("端口");
    m_serverPortEdit->setStyleSheet(StyleHelper::lineEditStyle());
    m_serverPortEdit->setFixedHeight(38);
    
    m_connectBtn = new QPushButton("连接");
    m_connectBtn->setStyleSheet(StyleHelper::primaryButtonStyle());
    
    m_connectionStatusLabel = new QLabel("未连接");
    m_connectionStatusLabel->setStyleSheet("color: #F8B4B4; font-size: 12px;");
    
    connLayout->addWidget(m_serverHostEdit);
    connLayout->addWidget(m_serverPortEdit);
    connLayout->addWidget(m_connectBtn);
    connLayout->addWidget(m_connectionStatusLabel);
    mainLayout->addWidget(connGroup);

    connect(m_connectBtn, &QPushButton::clicked, this, &LoginWindow::onConnect);

    // Stacked widget for login/register
    m_stackedWidget = new QStackedWidget();
    m_stackedWidget->setStyleSheet("background: transparent;");
    mainLayout->addWidget(m_stackedWidget, 1);

    // Login page
    auto* loginWidget = new QWidget();
    loginWidget->setStyleSheet("background: transparent;");
    m_stackedWidget->addWidget(loginWidget);
    setupLoginTab();

    // Register page
    auto* registerWidget = new QWidget();
    registerWidget->setStyleSheet("background: transparent;");
    m_stackedWidget->addWidget(registerWidget);
    setupRegisterTab();

    m_stackedWidget->setCurrentIndex(0);

    // Auto-connect
    onConnect();
}

void LoginWindow::setupLoginTab() {
    auto* widget = m_stackedWidget->widget(0);
    auto* layout = new QVBoxLayout(widget);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(15);

    auto* loginCard = new QWidget();
    loginCard->setStyleSheet(StyleHelper::elevatedCardStyle());
    
    auto* cardLayout = new QVBoxLayout(loginCard);
    cardLayout->setContentsMargins(25, 25, 25, 25);
    cardLayout->setSpacing(20);

    // Card title
    auto* cardTitle = new QLabel("欢迎回来");
    cardTitle->setStyleSheet("font-size: 20px; font-weight: 500; color: #5D4E6D;");
    cardLayout->addWidget(cardTitle);

    // Form
    m_loginUsernameEdit = new QLineEdit();
    m_loginUsernameEdit->setPlaceholderText("请输入用户名");
    m_loginUsernameEdit->setStyleSheet(StyleHelper::lineEditStyle());
    m_loginUsernameEdit->setFixedHeight(40);
    cardLayout->addWidget(m_loginUsernameEdit);

    m_loginPasswordEdit = new QLineEdit();
    m_loginPasswordEdit->setEchoMode(QLineEdit::Password);
    m_loginPasswordEdit->setPlaceholderText("请输入密码");
    m_loginPasswordEdit->setStyleSheet(StyleHelper::lineEditStyle());
    m_loginPasswordEdit->setFixedHeight(40);
    cardLayout->addWidget(m_loginPasswordEdit);

    // Login button
    m_loginBtn = new QPushButton("登 录");
    m_loginBtn->setStyleSheet(StyleHelper::primaryButtonStyle());
    m_loginBtn->setFixedHeight(42);
    cardLayout->addWidget(m_loginBtn);

    layout->addWidget(loginCard);

    // Switch button
    m_switchToRegisterBtn = new QPushButton("还没有账号？立即注册");
    m_switchToRegisterBtn->setFlat(true);
    m_switchToRegisterBtn->setStyleSheet(
        "color: #FFB6C1; font-size: 13px; padding: 8px;"
        "QPushButton:hover { color: #5D4E6D; text-decoration: underline; }"
    );
    m_switchToRegisterBtn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    layout->addWidget(m_switchToRegisterBtn);

    // Quit button
    m_quitBtn = new QPushButton("退出应用");
    m_quitBtn->setFlat(true);
    m_quitBtn->setStyleSheet(
        "color: #B0B0B0; font-size: 12px; padding: 6px;"
        "QPushButton:hover { color: #5D4E6D; text-decoration: underline; }"
    );
    m_quitBtn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    layout->addWidget(m_quitBtn);

    connect(m_loginBtn, &QPushButton::clicked, this, &LoginWindow::onLogin);
    connect(m_switchToRegisterBtn, &QPushButton::clicked, this, &LoginWindow::switchToRegister);
    connect(m_quitBtn, &QPushButton::clicked, qApp, &QApplication::quit);
    connect(m_loginPasswordEdit, &QLineEdit::returnPressed, this, &LoginWindow::onLogin);
}

void LoginWindow::setupRegisterTab() {
    auto* widget = m_stackedWidget->widget(1);
    auto* layout = new QVBoxLayout(widget);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(15);

    auto* registerCard = new QWidget();
    registerCard->setStyleSheet(StyleHelper::elevatedCardStyle());
    
    auto* cardLayout = new QVBoxLayout(registerCard);
    cardLayout->setContentsMargins(25, 25, 25, 25);
    cardLayout->setSpacing(15);

    // Card title
    auto* cardTitle = new QLabel("创建账号");
    cardTitle->setStyleSheet("font-size: 20px; font-weight: 500; color: #5D4E6D;");
    cardLayout->addWidget(cardTitle);

    // Form
    m_regUsernameEdit = new QLineEdit();
    m_regUsernameEdit->setPlaceholderText("用户名 (3-50 个字符)");
    m_regUsernameEdit->setStyleSheet(StyleHelper::lineEditStyle());
    m_regUsernameEdit->setFixedHeight(38);
    cardLayout->addWidget(m_regUsernameEdit);

    m_regPasswordEdit = new QLineEdit();
    m_regPasswordEdit->setEchoMode(QLineEdit::Password);
    m_regPasswordEdit->setPlaceholderText("密码 (至少 6 个字符)");
    m_regPasswordEdit->setStyleSheet(StyleHelper::lineEditStyle());
    m_regPasswordEdit->setFixedHeight(38);
    cardLayout->addWidget(m_regPasswordEdit);

    m_regConfirmPasswordEdit = new QLineEdit();
    m_regConfirmPasswordEdit->setEchoMode(QLineEdit::Password);
    m_regConfirmPasswordEdit->setPlaceholderText("确认密码");
    m_regConfirmPasswordEdit->setStyleSheet(StyleHelper::lineEditStyle());
    m_regConfirmPasswordEdit->setFixedHeight(38);
    cardLayout->addWidget(m_regConfirmPasswordEdit);

    auto* rowLayout = new QHBoxLayout();
    rowLayout->setSpacing(10);
    
    m_regEmailEdit = new QLineEdit();
    m_regEmailEdit->setPlaceholderText("邮箱 (可选)");
    m_regEmailEdit->setStyleSheet(StyleHelper::lineEditStyle());
    m_regEmailEdit->setFixedHeight(38);
    rowLayout->addWidget(m_regEmailEdit);
    
    m_regNicknameEdit = new QLineEdit();
    m_regNicknameEdit->setPlaceholderText("昵称 (可选)");
    m_regNicknameEdit->setStyleSheet(StyleHelper::lineEditStyle());
    m_regNicknameEdit->setFixedHeight(38);
    rowLayout->addWidget(m_regNicknameEdit);
    
    cardLayout->addLayout(rowLayout);

    // Register button
    m_registerBtn = new QPushButton("注 册");
    m_registerBtn->setStyleSheet(StyleHelper::primaryButtonStyle());
    m_registerBtn->setFixedHeight(42);
    cardLayout->addWidget(m_registerBtn);

    layout->addWidget(registerCard);

    // Switch button
    m_switchToLoginBtn = new QPushButton("已有账号？返回登录");
    m_switchToLoginBtn->setFlat(true);
    m_switchToLoginBtn->setStyleSheet(
        "color: #FFB6C1; font-size: 13px; padding: 8px;"
        "QPushButton:hover { color: #5D4E6D; text-decoration: underline; }"
    );
    m_switchToLoginBtn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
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
    m_connectionStatusLabel->setStyleSheet("color: #FFE4B5; font-size: 12px;");
    m_connectBtn->setEnabled(false);

    TcpClient::instance().connectToServer(host, port);
}

void LoginWindow::onConnected() {
    m_isConnected = true;
    m_connectionStatusLabel->setText("已连接");
    m_connectionStatusLabel->setStyleSheet("color: #B8D4B8; font-size: 12px;");
    m_connectBtn->setEnabled(false);
}

void LoginWindow::resetConnectionUI() {
    m_isConnected = false;
    m_connectionStatusLabel->setText("未连接");
    m_connectionStatusLabel->setStyleSheet("color: #F8B4B4; font-size: 12px;");
    m_connectBtn->setEnabled(true);
    m_serverHostEdit->setEnabled(true);
    m_serverPortEdit->setEnabled(true);
}

void LoginWindow::onDisconnected() {
    resetConnectionUI();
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
    if (username.length() < 3) {
        showError("用户名至少 3 个字符");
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
            qint64 userId = user["userId"].toInteger();
            QString username = user["username"].toString();
            QString token = user["token"].toString();
            QString role = user["role"].toString();
            QString nickname = user["nickname"].toString();
            
            AuthManager::instance().saveCredentials(userId, username, token, role, nickname);
            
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
    if (username.length() < 3 || username.length() > 50) {
        showError("用户名长度需在 3-50 个字符之间");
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
    if (!email.isEmpty()) {
        // Simple email format check
        QRegularExpression emailRx(R"(\b[A-Za-z0-9._%+\-]+@[A-Za-z0-9.\-]+\.[A-Za-z]{2,}\b)");
        if (!emailRx.match(email).hasMatch()) {
            showError("邮箱格式不正确");
            return;
        }
    }
    if (!nickname.isEmpty() && nickname.length() > 50) {
        showError("昵称长度不能超过 50 个字符");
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