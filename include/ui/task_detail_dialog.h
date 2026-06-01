#ifndef TASK_DETAIL_DIALOG_H
#define TASK_DETAIL_DIALOG_H

#include <QDialog>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QChart>
#include <QChartView>
#include <QBarSeries>
#include <QBarSet>
#include <QBarCategoryAxis>
#include <QValueAxis>

#include "network/tcp_client.h"
#include "protocol.h"

/**
 * @brief 任务详情对话框
 *
 * 显示任务的基本信息，以及所有用户的提交记录
 * 包含数据统计图表
 */
class TaskDetailDialog : public QDialog {
    Q_OBJECT

public:
    explicit TaskDetailDialog(qint64 taskId, QWidget* parent = nullptr);

public slots:
    void loadData();

private slots:
    void onRefreshClicked();
    void onTaskReportResponse(const Message& msg);

private:
    void setupUi();
    void setupInfoSection();
    void setupChartSection();
    void setupTableSection();
    void updateChart(const QJsonArray& records);

    qint64 m_taskId;

    // UI
    QVBoxLayout* m_mainLayout;
    QPushButton* m_refreshBtn;

    // 信息区域
    QLabel* m_titleLabel;
    QLabel* m_scaleNameLabel;
    QLabel* m_statusLabel;
    QLabel* m_createdAtLabel;
    QLabel* m_submitCountLabel;

    // 图表区域
    QChart* m_chart;
    QChartView* m_chartView;

    // 表格区域
    QTableWidget* m_recordTable;
};

#endif // TASK_DETAIL_DIALOG_H
