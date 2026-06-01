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

#include "network/tcp_client.h"

/**
 * @brief 咨询师工作台页面
 *
 * 仅 counselor 和 admin 角色可见。
 * 功能 Tab：
 *   - 预约管理：查看今日/未来预约，确认/取消
 *   - 报表发布：选择量表，填写标题描述，发布给指定用户组
 *   - 历史报表：查看已发布的报表列表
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

    void onPublishReport();
    void onRefreshReports();

    void onAppointmentResponse(const Message& msg);
    void onPublishReportResponse(const Message& msg);
    void onMyReportsResponse(const Message& msg);

private:
    void setupUi();
    void loadAppointments();
    void loadMyReports();

    // UI
    QVBoxLayout* m_mainLayout{ nullptr };
    QLabel*       m_titleLabel{ nullptr };
    QTabWidget*   m_tabWidget{ nullptr };

    // Tab 1: 预约管理
    QWidget*      m_appointmentTab{ nullptr };
    QTableWidget* m_appointmentTable{ nullptr };
    QPushButton*  m_refreshApptBtn{ nullptr };

    // Tab 2: 报表发布
    QWidget*     m_publishTab{ nullptr };
    QComboBox*   m_scaleCombo{ nullptr };
    QLineEdit*   m_reportTitleEdit{ nullptr };
    QTextEdit*   m_reportDescEdit{ nullptr };
    QComboBox*   m_targetCombo{ nullptr };  // 发布对象：全部用户 / 指定用户
    QPushButton*  m_publishBtn{ nullptr };

    // Tab 3: 历史报表
    QWidget*      m_historyTab{ nullptr };
    QTableWidget* m_reportTable{ nullptr };
    QPushButton*   m_refreshReportsBtn{ nullptr };
};

#endif // COUNSELOR_PAGE_H
