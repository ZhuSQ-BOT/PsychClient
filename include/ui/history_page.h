#ifndef HISTORY_PAGE_H
#define HISTORY_PAGE_H

#include <QWidget>
#include <QLabel>
#include <QTableWidget>
#include <QVBoxLayout>
#include <QVector>
#include <QColor>
#include <QJsonObject>
#include <QDialog>

QT_FORWARD_DECLARE_CLASS(QChartView)
QT_FORWARD_DECLARE_CLASS(QChart)
QT_FORWARD_DECLARE_CLASS(QLineSeries)

struct AssessmentRecord {
    int id;
    QString date;
    QString scaleName;
    QString category;   // 新增：功能类型分类
    int totalScore;
    QString severity;
    QString suggestion;
    QJsonObject factorScores;
};

// 单次测试详情弹窗
class AssessmentDetailDialog : public QDialog {
    Q_OBJECT
public:
    explicit AssessmentDetailDialog(const AssessmentRecord& record, QWidget* parent = nullptr);
};

class HistoryPage : public QWidget {
    Q_OBJECT

signals:
    // 请求跳转到AI聊天，并附带测评结果信息
    void requestAiChat(const QString& scaleName, int score,
                      const QString& severity, const QString& suggestion);

public:
    explicit HistoryPage(QWidget* parent = nullptr);
    ~HistoryPage() override = default;

    void loadData();
    void loadStats();
    int recordCount() const { return m_records.size(); }

    // 静态工具函数
    static QString calculateSeverity(const QString& scaleName, int score);
    static QColor getSeverityColor(const QString& severity);

private:
    void setupUi();
    void populateTable();
    void createChart();
    void updateStats();
    void updateCategoryTabs();
    void filterByCategory(const QString& category);
    void showRecordDetail(int recordIndex);
    QString getCategoryDisplayName(const QString& category) const;
    QString getFactorLabel(const QString& factorKey, const QString& scaleName) const;

    QVector<AssessmentRecord> m_records;
    QVector<AssessmentRecord> m_filteredRecords;  // 当前筛选后的记录
    QString m_currentCategory;

    // UI
    QLabel* m_titleLabel = nullptr;
    QLabel* m_statsLabel = nullptr;
    QTableWidget* m_recordTable = nullptr;
    QChartView* m_chartView = nullptr;
    QChart* m_chart = nullptr;

    // 分类标签栏
    QWidget* m_categoryTabWidget = nullptr;
    QHBoxLayout* m_categoryTabLayout = nullptr;

    // 趋势图区域
    QWidget* m_trendWidget = nullptr;
};

#endif // HISTORY_PAGE_H
