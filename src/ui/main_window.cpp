#include "ui/main_window.h"
#include "ui/login_window.h"
#include "ui/assessment_page.h"
#include "ui/history_page.h"
#include "ui/chat_page.h"
#include "ui/forum_page.h"
#include "ui/appointment_page.h"
#include "ui/resource_page.h"
#include "ui/profile_page.h"
#include "ui/admin_page.h"
#include "network/tcp_client.h"
#include "utils/style_helper.h"
#include "protocol.h"
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QMessageBox>
#include <QTimer>
#include <QButtonGroup>

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle("心灵港湾 - 心理辅助诊疗与社区系统");
    resize(1100, 700);
    setupUi();

    auto& tcp = TcpClient::instance();
    
    tcp.registerPushHandler(Protocol::MessageType::RECEIVE_MESSAGE, 
        [this](const Message& msg) {
            QMetaObject::invokeMethod(this, [this, msg]() {
                if (m_chatPage && this->isVisible()) {
                    static_cast<ChatPage*>(m_chatPage)->handleIncomingMessage(msg.payload());
                }
            }, Qt::QueuedConnection);
        });
    
    tcp.registerPushHandler(Protocol::MessageType::ONLINE_STATUS_UPDATE, 
        [this](const Message& msg) {
            QMetaObject::invokeMethod(this, [this, msg]() {
                if (m_chatPage && this->isVisible()) {
                    static_cast<ChatPage*>(m_chatPage)->handleOnlineStatusUpdate(msg.payload());
                }
            }, Qt::QueuedConnection);
        });
}

MainWindow::~MainWindow() {
    auto& tcp = TcpClient::instance();
    tcp.registerPushHandler(Protocol::MessageType::RECEIVE_MESSAGE, nullptr);
    tcp.registerPushHandler(Protocol::MessageType::ONLINE_STATUS_UPDATE, nullptr);
}

void MainWindow::setupUi() {
    auto* centralWidget = new QWidget(this);
    centralWidget->setStyleSheet("background-color: #FFF5F5;");
    setCentralWidget(centralWidget);

    auto* mainLayout = new QHBoxLayout(centralWidget);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->setSpacing(10);

    setupSidebar();
    mainLayout->addWidget(m_sidebar);

    m_contentStack = new QStackedWidget();
    m_contentStack->setStyleSheet("background-color: #FFFAFA; border-radius: 12px;");
    setupPages();
    mainLayout->addWidget(m_contentStack, 1);

    QTimer::singleShot(100, this, [this]() {
        if (!m_navButtons.isEmpty()) {
            m_navButtons[0]->setChecked(true);
            switchPage(0);
        }
    });
}

void MainWindow::setupSidebar() {
    m_sidebar = new QWidget();
    m_sidebar->setFixedWidth(220);
    m_sidebar->setStyleSheet(
        "QWidget {"
        "    background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #FFB6C1, stop:1 #FFC0CB);"
        "    border-radius: 16px;"
        "    box-shadow: 0 4px 20px rgba(255, 182, 193, 0.3);"
        "}"
        "QLabel { color: #5D4E6D; }"
    );

    auto* layout = new QVBoxLayout(m_sidebar);
    layout->setContentsMargins(20, 25, 20, 25);
    layout->setSpacing(10);

    // Logo area
    auto* logoLayout = new QHBoxLayout();
    logoLayout->setAlignment(Qt::AlignCenter);
    
    auto* logoLabel = new QLabel("🌱");
    logoLabel->setStyleSheet("font-size: 36px;");
    logoLayout->addWidget(logoLabel);
    
    layout->addLayout(logoLayout);

    // App title
    auto* titleLabel = new QLabel("心灵港湾");
    titleLabel->setAlignment(Qt::AlignCenter);
    titleLabel->setStyleSheet("font-size: 20px; font-weight: 600; letter-spacing: 4px;");
    layout->addWidget(titleLabel);

    auto* subtitleLabel = new QLabel("心理辅助诊疗与社区系统");
    subtitleLabel->setAlignment(Qt::AlignCenter);
    subtitleLabel->setStyleSheet("font-size: 11px; color: #8B7B9A;");
    layout->addWidget(subtitleLabel);

    layout->addSpacing(20);

    // User info card
    auto* userCard = new QWidget();
    userCard->setStyleSheet(
        "background-color: rgba(255, 255, 255, 0.8);"
        "border-radius: 12px;"
        "padding: 15px;"
    );
    auto* userLayout = new QVBoxLayout(userCard);
    userLayout->setContentsMargins(0, 0, 0, 0);
    userLayout->setSpacing(5);

    m_userInfoLabel = new QLabel();
    m_userInfoLabel->setAlignment(Qt::AlignCenter);
    m_userInfoLabel->setStyleSheet("font-size: 13px; font-weight: 500;");
    userLayout->addWidget(m_userInfoLabel);

    m_roleLabel = new QLabel();
    m_roleLabel->setAlignment(Qt::AlignCenter);
    m_roleLabel->setStyleSheet(
        "font-size: 11px; color: #8B7B9A;"
        "background-color: rgba(255, 182, 193, 0.3);"
        "border-radius: 10px;"
        "padding: 3px 8px;"
    );
    userLayout->addWidget(m_roleLabel);

    layout->addWidget(userCard);
    updateUserInfo();

    layout->addSpacing(20);

    // Navigation buttons
    QStringList navItems = {
        "📊 心理测评",
        "📜 测评历史",
        "💬 即时通信",
        "🌐 社区论坛",
        "📅 预约咨询",
        "📚 资源中心",
        "👤 个人中心"
    };

    QString role = TcpClient::instance().currentRole();
    if (role == "admin") {
        navItems << "⚙️ 管理后台";
    }

    QString btnStyle =
        "QPushButton {"
        "    text-align: left; padding: 12px 16px;"
        "    color: #5D4E6D; background-color: transparent;"
        "    border: none; border-radius: 10px;"
        "    font-size: 14px; font-weight: 500;"
        "}"
        "QPushButton:hover {"
        "    background-color: rgba(255, 255, 255, 0.5);"
        "    transform: translateX(5px);"
        "}"
        "QPushButton:checked {"
        "    background-color: rgba(255, 255, 255, 0.8);"
        "    font-weight: 600;"
        "    box-shadow: 0 2px 8px rgba(0, 0, 0, 0.1);"
        "}";

    auto* btnGroup = new QButtonGroup(this);

    for (int i = 0; i < navItems.size(); ++i) {
        auto* btn = new QPushButton(navItems[i]);
        btn->setCheckable(true);
        btn->setStyleSheet(btnStyle);
        btn->setCursor(Qt::PointingHandCursor);
        btnGroup->addButton(btn, i);
        layout->addWidget(btn);
        m_navButtons.append(btn);

        connect(btn, &QPushButton::clicked, this, [this, i]() {
            switchPage(i);
        });
    }

    if (!m_navButtons.isEmpty()) {
        m_navButtons[0]->setChecked(true);
    }

    layout->addStretch();

    // Logout button
    auto* logoutBtn = new QPushButton("🚪 退出登录");
    logoutBtn->setStyleSheet(
        "QPushButton {"
        "    padding: 12px;"
        "    color: #8B7B9A;"
        "    background-color: rgba(255, 255, 255, 0.6);"
        "    border: none;"
        "    border-radius: 10px;"
        "    font-size: 13px;"
        "}"
        "QPushButton:hover {"
        "    background-color: rgba(248, 180, 180, 0.8);"
        "    color: #5D4E6D;"
        "}");
    layout->addWidget(logoutBtn);
    connect(logoutBtn, &QPushButton::clicked, this, &MainWindow::onLogout);
}

void MainWindow::setupPages() {
    m_assessmentPage = new AssessmentPage();
    m_historyPage = new HistoryPage();
    m_chatPage = new ChatPage();
    m_forumPage = new ForumPage();
    m_appointmentPage = new AppointmentPage();
    m_resourcePage = new ResourcePage();
    m_profilePage = new ProfilePage();

    m_contentStack->addWidget(m_assessmentPage);
    m_contentStack->addWidget(m_historyPage);
    m_contentStack->addWidget(m_chatPage);
    m_contentStack->addWidget(m_forumPage);
    m_contentStack->addWidget(m_appointmentPage);
    m_contentStack->addWidget(m_resourcePage);
    m_contentStack->addWidget(m_profilePage);

    if (TcpClient::instance().currentRole() == "admin") {
        m_adminPage = new AdminPage();
        m_contentStack->addWidget(m_adminPage);
    }
}

void MainWindow::switchPage(int index) {
    if (index < 0 || index >= m_contentStack->count()) return;

    m_contentStack->setCurrentIndex(index);

    switch (index) {
        case 0:
            if (m_assessmentPage) {
                try {
                    static_cast<AssessmentPage*>(m_assessmentPage)->loadData();
                } catch (...) {
                    qWarning() << "[MainWindow] AssessmentPage::loadData() failed";
                }
            }
            break;
        case 1:
            if (m_historyPage) {
                try {
                    static_cast<HistoryPage*>(m_historyPage)->loadData();
                } catch (...) {
                    qWarning() << "[MainWindow] HistoryPage::loadData() failed";
                }
            }
            break;
        case 2:
            if (m_chatPage) {
                try {
                    static_cast<ChatPage*>(m_chatPage)->loadData();
                } catch (...) {
                    qWarning() << "[MainWindow] ChatPage::loadData() failed";
                }
            }
            break;
        case 3:
            if (m_forumPage) {
                try {
                    static_cast<ForumPage*>(m_forumPage)->loadData();
                } catch (...) {
                    qWarning() << "[MainWindow] ForumPage::loadData() failed";
                }
            }
            break;
        case 4:
            if (m_appointmentPage) {
                try {
                    static_cast<AppointmentPage*>(m_appointmentPage)->loadData();
                } catch (...) {
                    qWarning() << "[MainWindow] AppointmentPage::loadData() failed";
                }
            }
            break;
        case 5:
            if (m_resourcePage) {
                try {
                    static_cast<ResourcePage*>(m_resourcePage)->loadData();
                } catch (...) {
                    qWarning() << "[MainWindow] ResourcePage::loadData() failed";
                }
            }
            break;
        case 6:
            if (m_profilePage) {
                try {
                    static_cast<ProfilePage*>(m_profilePage)->loadData();
                    static_cast<ProfilePage*>(m_profilePage)->loadStats();
                } catch (...) {
                    qWarning() << "[MainWindow] ProfilePage::loadData() failed";
                }
            }
            break;
        case 7:
            if (m_adminPage) {
                try {
                    static_cast<AdminPage*>(m_adminPage)->loadData();
                } catch (...) {
                    qWarning() << "[MainWindow] AdminPage::loadData() failed";
                }
            }
            break;
    }
}

void MainWindow::updateUserInfo() {
    QString username = TcpClient::instance().currentUsername();
    QString nickname = TcpClient::instance().nickname();
    QString role = TcpClient::instance().currentRole();

    QString displayName = nickname.isEmpty() ? username : nickname;
    m_userInfoLabel->setText(displayName);

    QString roleText;
    if (role == "admin") roleText = "管理员";
    else if (role == "counselor") roleText = "咨询师";
    else roleText = "用户";

    m_roleLabel->setText(roleText);
}

void MainWindow::onLogout() {
    auto ret = QMessageBox::question(this, "确认退出",
        "确定要退出登录吗？",
        QMessageBox::Yes | QMessageBox::No);

    if (ret == QMessageBox::Yes) {
        TcpClient::instance().disconnectFromServer();
        TcpClient::instance().setCurrentUserId(-1);
        TcpClient::instance().setCurrentToken("");

        this->close();
        this->deleteLater();

        auto* loginWindow = new LoginWindow();
        loginWindow->show();
    }
}