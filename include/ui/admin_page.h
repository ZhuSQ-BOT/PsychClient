#ifndef ADMIN_PAGE_H
#define ADMIN_PAGE_H

#include <QWidget>
#include <QTabWidget>
#include <QTableWidget>
#include <QPushButton>
#include <QLabel>
#include <QComboBox>
#include <QLineEdit>
#include <QTextEdit>
#include <QVector>

struct DashboardStats {
    int totalUsers = 0;
    int activeUsers = 0;
    int totalAssessments = 0;
    int totalAppointments = 0;
    int totalPosts = 0;
    int pendingReports = 0;
};

struct ManagedUser {
    int userId = 0;
    QString username;
    QString role;       // "user", "counselor", "admin"
    QString status;     // "active", "banned", "inactive"
    QString joinDate;
    QString lastLogin;
    int assessmentCount = 0;
    int postCount = 0;
};

struct ContentReport {
    int reportId = 0;
    int targetId = 0;       // post or reply id
    QString type;           // "post", "reply"
    QString reporterName;
    QString reason;
    QString status;         // "pending", "resolved", "dismissed"
    QString reportDate;
};

struct SystemLog {
    int logId = 0;
    QString timestamp;
    QString level;          // "INFO", "WARNING", "ERROR"
    QString module;
    QString message;
};

class AdminPage : public QWidget {
    Q_OBJECT

public:
    explicit AdminPage(QWidget* parent = nullptr);
    ~AdminPage() override = default;

    void loadData();
    void onTabChanged(int index);

    void requestDashboardStats();
    void handleDashboardResponse(const QJsonObject& data);
    void requestUsers(const QString& roleFilter = "全部", const QString& statusFilter = "全部");
    void handleUsersResponse(const QJsonObject& data);
    void requestUserAction(const QString& action, int userId);
    void requestLogs(const QString& levelFilter = "全部");
    void handleLogsResponse(const QJsonObject& data);
    void requestReports();
    void handleReportsResponse(const QJsonObject& data);

    // Widget accessors for testing
    QTabWidget* tabWidget() const { return m_tabWidget; }
    QTableWidget* userTable() const { return m_userTable; }
    QTableWidget* reportTable() const { return m_reportTable; }
    QTableWidget* logTable() const { return m_logTable; }
    QComboBox* userRoleFilter() const { return m_userRoleFilter; }
    QComboBox* userStatusFilter() const { return m_userStatusFilter; }
    QComboBox* logLevelFilter() const { return m_logLevelFilter; }
    QLabel* totalUsersLabel() const { return m_totalUsersLabel; }
    QLabel* activeUsersLabel() const { return m_activeUsersLabel; }
    QLabel* totalAssessmentsLabel() const { return m_totalAssessmentsLabel; }
    QLabel* pendingReportsLabel() const { return m_pendingReportsLabel; }
    QPushButton* banButton() const { return m_banButton; }
    QPushButton* unbanButton() const { return m_unbanButton; }
    QPushButton* resolveButton() const { return m_resolveButton; }
    QPushButton* dismissButton() const { return m_dismissButton; }

    DashboardStats stats() const { return m_stats; }
    int userCount() const;
    ManagedUser getUser(int index) const;
    int reportCount() const;
    ContentReport getReport(int index) const;
    int logCount() const;
    SystemLog getLog(int index) const;

    void banUser(int index);
    void unbanUser(int index);
    void resolveReport(int index);
    void dismissReport(int index);
    void filterUsers(const QString& role, const QString& status);
    void filterLogs(const QString& level);

private slots:
    void onBanClicked();
    void onUnbanClicked();
    void onResolveClicked();
    void onDismissClicked();
    void onUserRoleFilterChanged();
    void onUserStatusFilterChanged();
    void onLogLevelFilterChanged();

private:
    void setupUi();
    void setupDashboardTab();
    void setupUserManagementTab();
    void setupContentModerationTab();
    void setupSystemLogsTab();
    void populateDashboard();
    void populateUsers();
    void populateReports();
    void populateLogs();

    DashboardStats m_stats;
    QVector<ManagedUser> m_users;
    QVector<ContentReport> m_reports;
    QVector<SystemLog> m_logs;

    // Filtered views
    QVector<ManagedUser*> m_filteredUsers;
    QVector<ContentReport*> m_filteredReports;
    QVector<SystemLog*> m_filteredLogs;

    QTabWidget* m_tabWidget = nullptr;

    // Dashboard tab
    QLabel* m_totalUsersLabel = nullptr;
    QLabel* m_activeUsersLabel = nullptr;
    QLabel* m_totalAssessmentsLabel = nullptr;
    QLabel* m_pendingReportsLabel = nullptr;

    // User management tab
    QComboBox* m_userRoleFilter = nullptr;
    QComboBox* m_userStatusFilter = nullptr;
    QTableWidget* m_userTable = nullptr;
    QPushButton* m_banButton = nullptr;
    QPushButton* m_unbanButton = nullptr;

    // Content moderation tab
    QTableWidget* m_reportTable = nullptr;
    QPushButton* m_resolveButton = nullptr;
    QPushButton* m_dismissButton = nullptr;

    // System logs tab
    QComboBox* m_logLevelFilter = nullptr;
    QTableWidget* m_logTable = nullptr;
};

#endif // ADMIN_PAGE_H
