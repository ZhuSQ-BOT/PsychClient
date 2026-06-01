#include "ui/admin_page.h"
#include "network/tcp_client.h"
#include "protocol.h"
#include "message.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QHeaderView>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonDocument>
#include <QMessageBox>
#include <QMetaObject>

AdminPage::AdminPage(QWidget* parent) : QWidget(parent) {
    setupUi();
}

void AdminPage::setupUi() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->setSpacing(10);

    auto* titleLabel = new QLabel("管理后台");
    titleLabel->setStyleSheet("font-size: 18px; font-weight: bold; color: #1a237e;");
    mainLayout->addWidget(titleLabel);

    m_tabWidget = new QTabWidget();
    m_tabWidget->setStyleSheet(
        "QTabWidget::pane { border: 1px solid #ddd; border-radius: 4px; }"
        "QTabBar::tab { padding: 8px 16px; }"
        "QTabBar::tab:selected { background-color: #e3f2fd; font-weight: bold; }"
    );

    setupDashboardTab();
    setupUserManagementTab();
    setupContentModerationTab();
    setupSystemLogsTab();

    connect(m_tabWidget, &QTabWidget::currentChanged, this, &AdminPage::onTabChanged);

    mainLayout->addWidget(m_tabWidget, 1);
}

void AdminPage::onTabChanged(int index) {
    if (index == 0) requestDashboardStats();
    else if (index == 1) requestUsers();
    else if (index == 2) requestReports();
    else if (index == 3) requestLogs();
}

void AdminPage::loadData() {
    m_users.clear();
    m_reports.clear();
    m_logs.clear();
    m_filteredUsers.clear();
    m_filteredReports.clear();
    m_filteredLogs.clear();
    requestDashboardStats();
}

// ---------------- Dashboard ----------------

void AdminPage::setupDashboardTab() {
    auto* dashboardWidget = new QWidget();
    auto* layout = new QVBoxLayout(dashboardWidget);
    layout->setContentsMargins(10, 10, 10, 10);
    layout->setSpacing(10);

    auto* statsLayout = new QHBoxLayout();

    auto createStatCard = [](const QString& title, QLabel*& label) -> QGroupBox* {
        auto* group = new QGroupBox(title);
        group->setStyleSheet(
            "QGroupBox { font-weight: bold; border: 1px solid #ddd; border-radius: 4px; "
            "margin-top: 10px; padding-top: 15px; }"
            "QGroupBox::title { subcontrol-origin: margin; left: 10px; padding: 0 5px; }"
        );
        auto* gLayout = new QVBoxLayout(group);
        label = new QLabel("0");
        label->setStyleSheet("font-size: 24px; font-weight: bold; color: #1a237e;");
        label->setAlignment(Qt::AlignCenter);
        gLayout->addWidget(label);
        return group;
    };

    m_totalUsersLabel = nullptr;
    m_activeUsersLabel = nullptr;
    m_totalAssessmentsLabel = nullptr;
    m_pendingReportsLabel = nullptr;

    statsLayout->addWidget(createStatCard("总用户数", m_totalUsersLabel));
    statsLayout->addWidget(createStatCard("活跃用户", m_activeUsersLabel));
    statsLayout->addWidget(createStatCard("测评总数", m_totalAssessmentsLabel));
    statsLayout->addWidget(createStatCard("待处理举报", m_pendingReportsLabel));

    layout->addLayout(statsLayout);
    layout->addStretch();

    m_tabWidget->addTab(dashboardWidget, "仪表盘");
}

void AdminPage::requestDashboardStats() {
    TcpClient::instance().send(
        Message(Protocol::MessageType::GET_DASHBOARD_STATS_REQUEST, 0, QJsonObject{}),
        [this](const Message& response) {
            QJsonObject resp = response.payload();
            if (resp["code"].toInt() == 0) {
                handleDashboardResponse(resp["data"].toObject());
            }
        }
    );
}

void AdminPage::handleDashboardResponse(const QJsonObject& data) {
    m_stats.totalUsers = data["totalUsers"].toInt();
    m_stats.activeUsers = data["activeUsers"].toInt();
    m_stats.totalAssessments = data["totalAssessments"].toInt();
    m_stats.totalAppointments = data["totalAppointments"].toInt();
    m_stats.totalPosts = data["totalPosts"].toInt();
    m_stats.pendingReports = data["pendingReports"].toInt();
    populateDashboard();
}

void AdminPage::populateDashboard() {
    m_totalUsersLabel->setText(QString::number(m_stats.totalUsers));
    m_activeUsersLabel->setText(QString::number(m_stats.activeUsers));
    m_totalAssessmentsLabel->setText(QString::number(m_stats.totalAssessments));
    m_pendingReportsLabel->setText(QString::number(m_stats.pendingReports));
}

// ---------------- User Management ----------------

void AdminPage::setupUserManagementTab() {
    auto* userWidget = new QWidget();
    auto* layout = new QVBoxLayout(userWidget);
    layout->setContentsMargins(10, 10, 10, 10);
    layout->setSpacing(8);

    auto* filterLayout = new QHBoxLayout();
    filterLayout->addWidget(new QLabel("角色:"));
    m_userRoleFilter = new QComboBox();
    m_userRoleFilter->addItems({"全部", "user", "counselor", "admin"});
    filterLayout->addWidget(m_userRoleFilter);

    filterLayout->addWidget(new QLabel("状态:"));
    m_userStatusFilter = new QComboBox();
    m_userStatusFilter->addItems({"全部", "active", "banned", "inactive"});
    filterLayout->addWidget(m_userStatusFilter);
    filterLayout->addStretch();
    layout->addLayout(filterLayout);

    m_userTable = new QTableWidget();
    m_userTable->setColumnCount(7);
    m_userTable->setHorizontalHeaderLabels(
        {"ID", "用户名", "角色", "状态", "加入时间", "最后登录", "测评数"});
    m_userTable->horizontalHeader()->setStretchLastSection(true);
    m_userTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_userTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_userTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_userTable->setStyleSheet(
        "QTableWidget { border: 1px solid #ddd; border-radius: 4px; }"
        "QTableWidget::item:selected { background-color: #e3f2fd; }"
    );
    layout->addWidget(m_userTable, 1);

    auto* buttonLayout = new QHBoxLayout();
    m_banButton = new QPushButton("封禁用户");
    m_banButton->setStyleSheet(
        "QPushButton { background-color: #d32f2f; color: white; padding: 8px 16px; "
        "border-radius: 4px; font-weight: bold; }"
        "QPushButton:hover { background-color: #b71c1c; }"
        "QPushButton:disabled { background-color: #ccc; }"
    );
    m_banButton->setEnabled(false);
    buttonLayout->addWidget(m_banButton);

    m_unbanButton = new QPushButton("解封用户");
    m_unbanButton->setStyleSheet(
        "QPushButton { background-color: #388e3c; color: white; padding: 8px 16px; "
        "border-radius: 4px; font-weight: bold; }"
        "QPushButton:hover { background-color: #2e7d32; }"
        "QPushButton:disabled { background-color: #ccc; }"
    );
    m_unbanButton->setEnabled(false);
    buttonLayout->addWidget(m_unbanButton);
    buttonLayout->addStretch();
    layout->addLayout(buttonLayout);

    connect(m_userTable, &QTableWidget::currentCellChanged,
            this, [this](int row, int, int, int) {
        bool hasSelection = row >= 0;
        m_banButton->setEnabled(hasSelection);
        m_unbanButton->setEnabled(hasSelection);
    });
    connect(m_banButton, &QPushButton::clicked, this, &AdminPage::onBanClicked);
    connect(m_unbanButton, &QPushButton::clicked, this, &AdminPage::onUnbanClicked);
    connect(m_userRoleFilter, &QComboBox::currentTextChanged,
            this, &AdminPage::onUserRoleFilterChanged);
    connect(m_userStatusFilter, &QComboBox::currentTextChanged,
            this, &AdminPage::onUserStatusFilterChanged);

    m_tabWidget->addTab(userWidget, "用户管理");
}

void AdminPage::requestUsers(const QString& roleFilter, const QString& statusFilter) {
    QJsonObject payload;
    payload["action"] = "list";
    if (roleFilter != "全部") payload["role"] = roleFilter;
    if (statusFilter != "全部") payload["status"] = statusFilter;

    TcpClient::instance().send(
        Message(Protocol::MessageType::MANAGE_USER_REQUEST, 0, payload),
        [this](const Message& response) {
            QJsonObject resp = response.payload();
            if (resp["code"].toInt() == 0) {
                handleUsersResponse(resp["data"].toObject());
            }
        }
    );
}

void AdminPage::handleUsersResponse(const QJsonObject& data) {
    m_users.clear();
    QJsonArray users = data["users"].toArray();
    for (const auto& v : users) {
        QJsonObject u = v.toObject();
        ManagedUser user;
        user.userId = u["id"].toInt();
        user.username = u["username"].toString();
        user.role = u["role"].toString();
        user.status = u["status"].toString();
        user.joinDate = u["createdAt"].toString();
        user.lastLogin = u["lastLogin"].toString();
        user.assessmentCount = 0;
        user.postCount = 0;
        m_users.append(user);
    }
    populateUsers();
}

void AdminPage::populateUsers() {
    m_userTable->blockSignals(true);
    m_userTable->setRowCount(0);
    m_filteredUsers.clear();

    QString roleFilter = m_userRoleFilter->currentText();
    QString statusFilter = m_userStatusFilter->currentText();

    for (auto& u : m_users) {
        bool roleMatch = (roleFilter == "全部" || u.role == roleFilter);
        bool statusMatch = (statusFilter == "全部" || u.status == statusFilter);
        if (roleMatch && statusMatch) {
            m_filteredUsers.append(&u);
            int row = m_userTable->rowCount();
            m_userTable->insertRow(row);
            m_userTable->setItem(row, 0, new QTableWidgetItem(QString::number(u.userId)));
            m_userTable->setItem(row, 1, new QTableWidgetItem(u.username));
            m_userTable->setItem(row, 2, new QTableWidgetItem(u.role));

            auto* statusItem = new QTableWidgetItem(u.status);
            if (u.status == "banned") statusItem->setForeground(Qt::red);
            else if (u.status == "active") statusItem->setForeground(Qt::darkGreen);
            m_userTable->setItem(row, 3, statusItem);

            m_userTable->setItem(row, 4, new QTableWidgetItem(u.joinDate));
            m_userTable->setItem(row, 5, new QTableWidgetItem(u.lastLogin));
            m_userTable->setItem(row, 6, new QTableWidgetItem(QString::number(u.assessmentCount)));
        }
    }
    m_userTable->blockSignals(false);
}

void AdminPage::banUser(int index) {
    if (index < 0 || index >= m_users.size()) return;
    requestUserAction("ban", m_users[index].userId);
}

void AdminPage::unbanUser(int index) {
    if (index < 0 || index >= m_users.size()) return;
    requestUserAction("unban", m_users[index].userId);
}

void AdminPage::requestUserAction(const QString& action, int userId) {
    QJsonObject payload;
    payload["action"] = action;
    payload["userId"] = userId;

    TcpClient::instance().send(
        Message(Protocol::MessageType::MANAGE_USER_REQUEST, 0, payload),
        [this, action, userId](const Message& response) {
            QJsonObject resp = response.payload();
            if (resp["code"].toInt() == 0) {
                // Refresh user list
                requestUsers(m_userRoleFilter->currentText(), m_userStatusFilter->currentText());
                // Refresh dashboard stats
                requestDashboardStats();
            } else {
                QMessageBox::warning(this, "操作失败", resp["message"].toString());
            }
        }
    );
}

// ---------------- Content Moderation ----------------

void AdminPage::setupContentModerationTab() {
    auto* reportWidget = new QWidget();
    auto* layout = new QVBoxLayout(reportWidget);
    layout->setContentsMargins(10, 10, 10, 10);
    layout->setSpacing(8);

    m_reportTable = new QTableWidget();
    m_reportTable->setColumnCount(7);
    m_reportTable->setHorizontalHeaderLabels({"ID", "类型", "目标ID", "举报人", "原因", "状态", "日期"});
    m_reportTable->horizontalHeader()->setStretchLastSection(true);
    m_reportTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_reportTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_reportTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_reportTable->setStyleSheet(
        "QTableWidget { border: 1px solid #ddd; border-radius: 4px; }"
        "QTableWidget::item:selected { background-color: #e3f2fd; }"
    );
    layout->addWidget(m_reportTable, 1);

    auto* buttonLayout = new QHBoxLayout();
    m_resolveButton = new QPushButton("处理举报");
    m_resolveButton->setStyleSheet(
        "QPushButton { background-color: #1a237e; color: white; padding: 8px 16px; "
        "border-radius: 4px; font-weight: bold; }"
        "QPushButton:hover { background-color: #283593; }"
        "QPushButton:disabled { background-color: #ccc; }"
    );
    m_resolveButton->setEnabled(false);
    buttonLayout->addWidget(m_resolveButton);

    m_dismissButton = new QPushButton("驳回举报");
    m_dismissButton->setStyleSheet(
        "QPushButton { background-color: #757575; color: white; padding: 8px 16px; "
        "border-radius: 4px; font-weight: bold; }"
        "QPushButton:hover { background-color: #616161; }"
        "QPushButton:disabled { background-color: #ccc; }"
    );
    m_dismissButton->setEnabled(false);
    buttonLayout->addWidget(m_dismissButton);
    buttonLayout->addStretch();
    layout->addLayout(buttonLayout);

    connect(m_reportTable, &QTableWidget::currentCellChanged,
            this, [this](int row, int, int, int) {
        m_resolveButton->setEnabled(row >= 0);
        m_dismissButton->setEnabled(row >= 0);
    });
    connect(m_resolveButton, &QPushButton::clicked, this, &AdminPage::onResolveClicked);
    connect(m_dismissButton, &QPushButton::clicked, this, &AdminPage::onDismissClicked);

    m_tabWidget->addTab(reportWidget, "内容审核");
}

// ---------------- System Logs ----------------

void AdminPage::setupSystemLogsTab() {
    auto* logWidget = new QWidget();
    auto* layout = new QVBoxLayout(logWidget);
    layout->setContentsMargins(10, 10, 10, 10);
    layout->setSpacing(8);

    auto* filterLayout = new QHBoxLayout();
    filterLayout->addWidget(new QLabel("日志级别:"));
    m_logLevelFilter = new QComboBox();
    m_logLevelFilter->addItems({"全部", "INFO", "WARNING", "ERROR"});
    filterLayout->addWidget(m_logLevelFilter);
    filterLayout->addStretch();
    layout->addLayout(filterLayout);

    m_logTable = new QTableWidget();
    m_logTable->setColumnCount(5);
    m_logTable->setHorizontalHeaderLabels({"ID", "级别", "时间", "模块", "消息"});
    m_logTable->horizontalHeader()->setStretchLastSection(true);
    m_logTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_logTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_logTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_logTable->setStyleSheet(
        "QTableWidget { border: 1px solid #ddd; border-radius: 4px; }"
        "QTableWidget::item:selected { background-color: #e3f2fd; }"
    );
    layout->addWidget(m_logTable, 1);

    connect(m_logLevelFilter, &QComboBox::currentTextChanged,
            this, &AdminPage::onLogLevelFilterChanged);

    m_tabWidget->addTab(logWidget, "系统日志");
}

void AdminPage::requestLogs(const QString& levelFilter) {
    QJsonObject payload;
    if (levelFilter != "全部") payload["level"] = levelFilter;

    TcpClient::instance().send(
        Message(Protocol::MessageType::GET_SYSTEM_LOGS_REQUEST, 0, payload),
        [this](const Message& response) {
            QJsonObject resp = response.payload();
            if (resp["code"].toInt() == 0) {
                handleLogsResponse(resp["data"].toObject());
            }
        }
    );
}

void AdminPage::handleLogsResponse(const QJsonObject& data) {
    m_logs.clear();
    QJsonArray logs = data["logs"].toArray();
    for (const auto& v : logs) {
        QJsonObject l = v.toObject();
        SystemLog log;
        log.logId = l["id"].toInt();
        log.timestamp = l["timestamp"].toString();
        log.level = l["level"].toString();
        log.module = l["module"].toString();
        log.message = l["message"].toString();
        m_logs.append(log);
    }
    populateLogs();
}

void AdminPage::populateLogs() {
    m_logTable->blockSignals(true);
    m_logTable->setRowCount(0);
    m_filteredLogs.clear();

    QString levelFilter = m_logLevelFilter->currentText();

    for (auto& l : m_logs) {
        bool levelMatch = (levelFilter == "全部" || l.level == levelFilter);
        if (levelMatch) {
            m_filteredLogs.append(&l);
            int row = m_logTable->rowCount();
            m_logTable->insertRow(row);
            m_logTable->setItem(row, 0, new QTableWidgetItem(QString::number(l.logId)));

            auto* levelItem = new QTableWidgetItem(l.level);
            if (l.level == "ERROR") levelItem->setForeground(Qt::red);
            else if (l.level == "WARNING") levelItem->setForeground(Qt::darkYellow);
            m_logTable->setItem(row, 1, levelItem);

            m_logTable->setItem(row, 2, new QTableWidgetItem(l.timestamp));
            m_logTable->setItem(row, 3, new QTableWidgetItem(l.module));
            m_logTable->setItem(row, 4, new QTableWidgetItem(l.message));
        }
    }
    m_logTable->blockSignals(false);
}

// ---------------- Slots ----------------

int AdminPage::userCount() const { return m_users.size(); }

ManagedUser AdminPage::getUser(int index) const {
    if (index < 0 || index >= m_users.size()) return {};
    return m_users[index];
}

int AdminPage::reportCount() const { return m_reports.size(); }

ContentReport AdminPage::getReport(int index) const {
    if (index < 0 || index >= m_reports.size()) return {};
    return m_reports[index];
}

int AdminPage::logCount() const { return m_logs.size(); }

SystemLog AdminPage::getLog(int index) const {
    if (index < 0 || index >= m_logs.size()) return {};
    return m_logs[index];
}

void AdminPage::filterUsers(const QString& role, const QString& status) {
    requestUsers(role.isEmpty() ? "全部" : role, status.isEmpty() ? "全部" : status);
}

void AdminPage::filterLogs(const QString& level) {
    requestLogs(level.isEmpty() ? "全部" : level);
}

void AdminPage::onBanClicked() {
    int row = m_userTable->currentRow();
    if (row >= 0 && row < m_filteredUsers.size()) {
        auto* ptr = m_filteredUsers[row];
        int origIndex = static_cast<int>(ptr - m_users.data());
        banUser(origIndex);
    }
}

void AdminPage::onUnbanClicked() {
    int row = m_userTable->currentRow();
    if (row >= 0 && row < m_filteredUsers.size()) {
        auto* ptr = m_filteredUsers[row];
        int origIndex = static_cast<int>(ptr - m_users.data());
        unbanUser(origIndex);
    }
}

void AdminPage::onResolveClicked() {
    int row = m_reportTable->currentRow();
    if (row >= 0 && row < m_filteredReports.size()) {
        qint64 reportId = m_filteredReports[row]->reportId;
        QJsonObject payload;
        payload["reportId"] = reportId;
        TcpClient::instance().send(
            Message(Protocol::MessageType::RESOLVE_REPORT_REQUEST, 0, payload),
            [this](const Message& response) {
                QJsonObject resp = response.payload();
                if (resp["code"].toInt() == 0) {
                    requestReports();
                }
            }
        );
    }
}

void AdminPage::onDismissClicked() {
    int row = m_reportTable->currentRow();
    if (row >= 0 && row < m_filteredReports.size()) {
        qint64 reportId = m_filteredReports[row]->reportId;
        QJsonObject payload;
        payload["reportId"] = reportId;
        TcpClient::instance().send(
            Message(Protocol::MessageType::DISMISS_REPORT_REQUEST, 0, payload),
            [this](const Message& response) {
                QJsonObject resp = response.payload();
                if (resp["code"].toInt() == 0) {
                    requestReports();
                }
            }
        );
    }
}

void AdminPage::requestReports() {
    TcpClient::instance().send(
        Message(Protocol::MessageType::GET_REPORTS_REQUEST, 0, QJsonObject{}),
        [this](const Message& response) {
            QJsonObject resp = response.payload();
            if (resp["code"].toInt() == 0) {
                handleReportsResponse(resp["data"].toObject());
            }
        }
    );
}

void AdminPage::handleReportsResponse(const QJsonObject& data) {
    m_reports.clear();
    m_filteredReports.clear();

    QJsonArray reportsArray = data["reports"].toArray();
    for (const auto& val : reportsArray) {
        QJsonObject obj = val.toObject();
        ContentReport report;
        report.reportId = obj["reportId"].toInt();
        report.targetId = obj["targetId"].toInt();
        report.type = obj["targetType"].toString();
        report.reporterName = obj["reporterName"].toString();
        report.reason = obj["reason"].toString();
        report.status = obj["status"].toString();
        report.reportDate = obj["createdAt"].toString();
        m_reports.append(report);
    }

    int pendingCount = data["pendingCount"].toInt();
    if (m_stats.pendingReports != pendingCount) {
        m_stats.pendingReports = pendingCount;
        populateDashboard();
    }

    populateReports();
}

void AdminPage::populateReports() {
    m_reportTable->blockSignals(true);
    m_reportTable->setRowCount(0);
    m_filteredReports.clear();

    for (auto& r : m_reports) {
        m_filteredReports.append(&r);
        int row = m_reportTable->rowCount();
        m_reportTable->insertRow(row);
        m_reportTable->setItem(row, 0, new QTableWidgetItem(QString::number(r.reportId)));
        m_reportTable->setItem(row, 1, new QTableWidgetItem(r.type));
        m_reportTable->setItem(row, 2, new QTableWidgetItem(QString::number(r.targetId)));
        m_reportTable->setItem(row, 3, new QTableWidgetItem(r.reporterName));
        m_reportTable->setItem(row, 4, new QTableWidgetItem(r.reason));

        auto* statusItem = new QTableWidgetItem(r.status);
        if (r.status == "pending") statusItem->setForeground(Qt::blue);
        else if (r.status == "resolved") statusItem->setForeground(Qt::darkGreen);
        else if (r.status == "dismissed") statusItem->setForeground(Qt::gray);
        m_reportTable->setItem(row, 5, statusItem);

        m_reportTable->setItem(row, 6, new QTableWidgetItem(r.reportDate));
    }

    m_reportTable->blockSignals(false);
}

void AdminPage::onUserRoleFilterChanged() {
    requestUsers(m_userRoleFilter->currentText(), m_userStatusFilter->currentText());
}

void AdminPage::onUserStatusFilterChanged() {
    requestUsers(m_userRoleFilter->currentText(), m_userStatusFilter->currentText());
}

void AdminPage::onLogLevelFilterChanged() {
    requestLogs(m_logLevelFilter->currentText());
}
