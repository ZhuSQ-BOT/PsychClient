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
#include "protocol.h"
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QMessageBox>

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle("心理辅助诊疗与社区系统");
    resize(1100, 700);
    setupUi();

    // 注册推送消息处理
    auto& tcp = TcpClient::instance();
    tcp.registerPushHandler(Protocol::MessageType::RECEIVE_MESSAGE, [this](const Message& msg) {
        if (m_chatPage) {
            static_cast<ChatPage*>(m_chatPage)->handleIncomingMessage(msg.payload());
        }
    });
    tcp.registerPushHandler(Protocol::MessageType::ONLINE_STATUS_UPDATE, [this](const Message& msg) {
        if (m_chatPage) {
            static_cast<ChatPage*>(m_chatPage)->handleOnlineStatusUpdate(msg.payload());
        }
    });
}

MainWindow::~MainWindow() = default;

void MainWindow::setupUi() {
    auto* centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);

    auto* mainLayout = new QHBoxLayout(centralWidget);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // Sidebar
    setupSidebar();
    mainLayout->addWidget(m_sidebar);

    // Content area
    m_contentStack = new QStackedWidget();
    m_contentStack->setStyleSheet("background-color: #f5f5f5;");
    setupPages();
    mainLayout->addWidget(m_contentStack, 1);

    // 触发首页数据加载（临时禁用，排查 crash）
    // switchPage(0);
    qWarning() << "[MainWindow] switchPage(0) 已临时禁用，逐页手动测试";
}

void MainWindow::setupSidebar() {
    m_sidebar = new QWidget();
    m_sidebar->setFixedWidth(200);
    m_sidebar->setStyleSheet(
        "QWidget { background-color: #1a237e; }"
        "QLabel { color: white; }"
    );

    auto* layout = new QVBoxLayout(m_sidebar);
    layout->setContentsMargins(10, 20, 10, 20);
    layout->setSpacing(5);

    // App title
    auto* titleLabel = new QLabel("心理辅助系统");
    titleLabel->setAlignment(Qt::AlignCenter);
    titleLabel->setStyleSheet("font-size: 16px; font-weight: bold; padding: 10px;");
    layout->addWidget(titleLabel);

    // User info
    m_userInfoLabel = new QLabel();
    m_userInfoLabel->setAlignment(Qt::AlignCenter);
    m_userInfoLabel->setStyleSheet("font-size: 12px; padding: 5px;");
    layout->addWidget(m_userInfoLabel);
    updateUserInfo();

    layout->addSpacing(20);

    // Navigation buttons
    QStringList navItems = {
        "心理测评",
        "测评历史",
        "即时通信",
        "社区论坛",
        "预约咨询",
        "资源中心",
        "个人中心"
    };

    // Add admin panel if admin
    QString role = TcpClient::instance().currentRole();
    if (role == "admin") {
        navItems << "管理后台";
    }

    QString btnStyle =
        "QPushButton { text-align: left; padding: 12px 15px; color: white; "
        "background-color: transparent; border: none; border-radius: 5px; font-size: 14px; }"
        "QPushButton:hover { background-color: #283593; }"
        "QPushButton:checked { background-color: #3949ab; font-weight: bold; }";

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

    // Select first button
    if (!m_navButtons.isEmpty()) {
        m_navButtons[0]->setChecked(true);
    }

    layout->addStretch();

    // Logout button
    auto* logoutBtn = new QPushButton("退出登录");
    logoutBtn->setStyleSheet(
        "QPushButton { padding: 10px; color: #ffcdd2; background-color: transparent; "
        "border: 1px solid #ffcdd2; border-radius: 5px; }"
        "QPushButton:hover { background-color: #b71c1c; color: white; }");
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

    // Admin page (only for admins)
    if (TcpClient::instance().currentRole() == "admin") {
        m_adminPage = new AdminPage();
        m_contentStack->addWidget(m_adminPage);
    }
}

void MainWindow::switchPage(int index) {
    if (index < 0 || index >= m_contentStack->count()) return;

    m_contentStack->setCurrentIndex(index);

    // 临时禁用所有 loadData()，排查 crash 根因
    Q_UNUSED(index)
    qWarning() << "[MainWindow] switchPage: loadData() 已临时禁用";
    return;

    // 切换页面时调用 loadData() 加载真实数据
    if (index == 0 && m_assessmentPage) {
        static_cast<AssessmentPage*>(m_assessmentPage)->loadData();
    } else if (index == 1 && m_historyPage) {
        static_cast<HistoryPage*>(m_historyPage)->loadData();
    } else if (index == 2 && m_chatPage) {
        static_cast<ChatPage*>(m_chatPage)->loadData();
    } else if (index == 3 && m_forumPage) {
        static_cast<ForumPage*>(m_forumPage)->loadData();
    } else if (index == 4 && m_appointmentPage) {
        static_cast<AppointmentPage*>(m_appointmentPage)->loadData();
    } else if (index == 5 && m_resourcePage) {
        static_cast<ResourcePage*>(m_resourcePage)->loadData();
    } else if (index == 6 && m_profilePage) {
        static_cast<ProfilePage*>(m_profilePage)->loadData();
        static_cast<ProfilePage*>(m_profilePage)->loadStats();
    } else if (index == 7 && m_adminPage) {
        static_cast<AdminPage*>(m_adminPage)->loadData();
    }
}

void MainWindow::updateUserInfo() {
    QString username = TcpClient::instance().currentUsername();
    QString role = TcpClient::instance().currentRole();

    QString roleText;
    if (role == "admin") roleText = "管理员";
    else if (role == "counselor") roleText = "咨询师";
    else roleText = "用户";

    m_userInfoLabel->setText(QString("%1\n[%2]").arg(username, roleText));
}

void MainWindow::onLogout() {
    auto ret = QMessageBox::question(this, "确认退出",
        "确定要退出登录吗？",
        QMessageBox::Yes | QMessageBox::No);

    if (ret == QMessageBox::Yes) {
        TcpClient::instance().disconnectFromServer();
        TcpClient::instance().setCurrentUserId(-1);
        TcpClient::instance().setCurrentToken("");

        // Show login window
        this->close();
        this->deleteLater();

        // Re-create login window
        auto* loginWindow = new LoginWindow();
        loginWindow->show();
    }
}
