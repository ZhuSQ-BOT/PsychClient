#include "ui/admin_page.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QHeaderView>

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

    mainLayout->addWidget(m_tabWidget, 1);
}

void AdminPage::setupDashboardTab() {
    auto* dashboardWidget = new QWidget();
    auto* layout = new QVBoxLayout(dashboardWidget);
    layout->setContentsMargins(10, 10, 10, 10);
    layout->setSpacing(10);

    // Stats cards row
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
        m_banButton->setEnabled(row >= 0);
        m_unbanButton->setEnabled(row >= 0);
    });
    connect(m_banButton, &QPushButton::clicked, this, &AdminPage::onBanClicked);
    connect(m_unbanButton, &QPushButton::clicked, this, &AdminPage::onUnbanClicked);
    connect(m_userRoleFilter, &QComboBox::currentTextChanged,
            this, &AdminPage::onUserRoleFilterChanged);
    connect(m_userStatusFilter, &QComboBox::currentTextChanged,
            this, &AdminPage::onUserRoleFilterChanged);

    m_tabWidget->addTab(userWidget, "用户管理");
}

void AdminPage::setupContentModerationTab() {
    auto* reportWidget = new QWidget();
    auto* layout = new QVBoxLayout(reportWidget);
    layout->setContentsMargins(10, 10, 10, 10);
    layout->setSpacing(8);

    m_reportTable = new QTableWidget();
    m_reportTable->setColumnCount(7);
    m_reportTable->setHorizontalHeaderLabels(
        {"ID", "类型", "目标ID", "举报人", "原因", "状态", "日期"});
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

void AdminPage::loadMockData() {
    m_users.clear();
    m_reports.clear();
    m_logs.clear();
    m_filteredUsers.clear();
    m_filteredReports.clear();
    m_filteredLogs.clear();

    m_stats = {150, 42, 320, 85, 210, 3};

    m_users = {
        {1, "zhangsan", "user", "active", "2026-01-15", "2026-05-27", 5, 3},
        {2, "lisi", "user", "active", "2026-02-20", "2026-05-26", 8, 12},
        {3, "wangwu", "counselor", "active", "2026-01-10", "2026-05-28", 0, 5},
        {4, "zhaoliu", "user", "banned", "2026-03-01", "2026-04-15", 2, 0},
        {5, "admin01", "admin", "active", "2025-12-01", "2026-05-28", 0, 0},
        {6, "sunqi", "counselor", "active", "2026-02-10", "2026-05-25", 0, 8}
    };

    m_reports = {
        {1, 101, "post", "zhangsan", "不当言论", "pending", "2026-05-27"},
        {2, 55, "reply", "lisi", "广告推广", "pending", "2026-05-26"},
        {3, 88, "post", "wangwu", "虚假信息", "pending", "2026-05-25"},
        {4, 42, "reply", "zhangsan", "人身攻击", "resolved", "2026-05-20"}
    };

    m_logs = {
        {1, "2026-05-28 10:30:00", "INFO", "Auth", "用户 zhangsan 登录成功"},
        {2, "2026-05-28 10:25:00", "INFO", "Assessment", "用户 lisi 完成测评 #12"},
        {3, "2026-05-28 09:00:00", "WARNING", "System", "数据库连接池使用率达到 80%"},
        {4, "2026-05-27 23:00:00", "ERROR", "Network", "TCP 连接超时: 192.168.1.100:8080"},
        {5, "2026-05-27 20:15:00", "INFO", "Forum", "新帖子创建: 用户 sunqi"},
        {6, "2026-05-27 18:00:00", "WARNING", "Auth", "用户 zhaoliu 登录失败 3 次"}
    };

    populateDashboard();
    populateUsers();
    populateReports();
    populateLogs();
}

void AdminPage::populateDashboard() {
    m_totalUsersLabel->setText(QString::number(m_stats.totalUsers));
    m_activeUsersLabel->setText(QString::number(m_stats.activeUsers));
    m_totalAssessmentsLabel->setText(QString::number(m_stats.totalAssessments));
    m_pendingReportsLabel->setText(QString::number(m_stats.pendingReports));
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

void AdminPage::banUser(int index) {
    if (index < 0 || index >= m_users.size()) return;
    if (m_users[index].status == "banned") return;

    m_users[index].status = "banned";
    populateUsers();
}

void AdminPage::unbanUser(int index) {
    if (index < 0 || index >= m_users.size()) return;
    if (m_users[index].status != "banned") return;

    m_users[index].status = "active";
    populateUsers();
}

void AdminPage::resolveReport(int index) {
    if (index < 0 || index >= m_reports.size()) return;
    if (m_reports[index].status != "pending") return;

    m_reports[index].status = "resolved";

    // Update pending count
    m_stats.pendingReports = 0;
    for (const auto& r : m_reports) {
        if (r.status == "pending") m_stats.pendingReports++;
    }
    populateDashboard();
    populateReports();
}

void AdminPage::dismissReport(int index) {
    if (index < 0 || index >= m_reports.size()) return;
    if (m_reports[index].status != "pending") return;

    m_reports[index].status = "dismissed";

    m_stats.pendingReports = 0;
    for (const auto& r : m_reports) {
        if (r.status == "pending") m_stats.pendingReports++;
    }
    populateDashboard();
    populateReports();
}

void AdminPage::filterUsers(const QString& role, const QString& status) {
    int roleIdx = m_userRoleFilter->findText(role.isEmpty() ? "全部" : role);
    if (roleIdx >= 0) m_userRoleFilter->setCurrentIndex(roleIdx);

    int statusIdx = m_userStatusFilter->findText(status.isEmpty() ? "全部" : status);
    if (statusIdx >= 0) m_userStatusFilter->setCurrentIndex(statusIdx);

    populateUsers();
}

void AdminPage::filterLogs(const QString& level) {
    int idx = m_logLevelFilter->findText(level.isEmpty() ? "全部" : level);
    if (idx >= 0) m_logLevelFilter->setCurrentIndex(idx);
    populateLogs();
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
        auto* ptr = m_filteredReports[row];
        int origIndex = static_cast<int>(ptr - m_reports.data());
        resolveReport(origIndex);
    }
}

void AdminPage::onDismissClicked() {
    int row = m_reportTable->currentRow();
    if (row >= 0 && row < m_filteredReports.size()) {
        auto* ptr = m_filteredReports[row];
        int origIndex = static_cast<int>(ptr - m_reports.data());
        dismissReport(origIndex);
    }
}

void AdminPage::onUserRoleFilterChanged() {
    populateUsers();
}

void AdminPage::onLogLevelFilterChanged() {
    populateLogs();
}
