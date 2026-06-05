#ifndef COUNSELOR_PAGE_H
#define COUNSELOR_PAGE_H

#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QTabWidget>
#include <QTableWidget>
#include <QHeaderView>
#include <QComboBox>
#include <QTextEdit>
#include <QMessageBox>
#include <QJsonObject>
#include <QJsonArray>
#include <QDateTime>
#include <QDateTimeEdit>
#include <QLineEdit>

#include "network/tcp_client.h"

/**
 * @brief 咨询师工作台页面
 *
 * 仅 counselor 和 admin 角色可见。
 * 功能 Tab：
 *   - 预约管理：查看今日/未来预约，确认/取消
 *   - 发布任务：选择量表，填写标题说明，发布给指定用户组
 *   - 我的任务：查看发布的任务列表和状态
 */
class CounselorPage : public QWidget {
    Q_OBJECT

public:
    explicit CounselorPage(QWidget* parent = nullptr);
    ~CounselorPage() override = default;

    void loadData();

signals:
    void logoutRequested();

private slots:
    void onRefreshAppointments();
    void onConfirmAppointment(qint64 appointmentId);
    void onCancelAppointment(qint64 appointmentId);

    void onPublishTask();
    void onRefreshTasks();
    void onViewTaskDetail(qint64 taskId);
    void onTargetChanged(int index);
    void showUserPicker();

    void onAppointmentResponse(const Message& msg);
    void onPublishTaskResponse(const Message& msg);
    void onMyTasksResponse(const Message& msg);

private:
    void setupUi();
    void loadAppointments();
    void loadMyTasks();

    // UI
    QVBoxLayout* m_mainLayout = nullptr;
    QLabel* m_titleLabel = nullptr;
    QTabWidget* m_tabWidget = nullptr;

    // Tab 1: 预约管理
    QWidget* m_appointmentTab = nullptr;
    QTableWidget* m_appointmentTable = nullptr;
    QPushButton* m_refreshApptBtn = nullptr;

    // Tab 2: 发布任务
    QWidget* m_publishTab = nullptr;
    QComboBox* m_scaleCombo = nullptr;
    QLineEdit* m_taskTitleEdit = nullptr;
    QTextEdit* m_taskDescEdit = nullptr;
    QComboBox* m_targetCombo = nullptr;
    QDateTimeEdit* m_dueDateEdit = nullptr;
    QPushButton* m_publishBtn = nullptr;
    QList<qint64> m_selectedUserIds;

    // Tab 3: 我的任务
    QWidget* m_myTasksTab = nullptr;
    QTableWidget* m_taskTable = nullptr;
    QPushButton* m_refreshTasksBtn = nullptr;
};

#endif // COUNSELOR_PAGE_H
