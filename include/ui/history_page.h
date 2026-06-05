#ifndef HISTORY_PAGE_H
#define HISTORY_PAGE_H

#include <QWidget>
#include <QLabel>
#include <QTableWidget>
#include <QVBoxLayout>
#include <QVector>
#include <QColor>

QT_FORWARD_DECLARE_CLASS(QChartView)
QT_FORWARD_DECLARE_CLASS(QChart)
QT_FORWARD_DECLARE_CLASS(QLineSeries)

struct AssessmentRecord {
    int id;
    QString date;
    QString scaleName;
    int totalScore;
    QString severity;
    QString suggestion;
};

class HistoryPage : public QWidget {
    Q_OBJECT

public:
    explicit HistoryPage(QWidget* parent = nullptr);
    ~HistoryPage() override = default;

    void loadData();
    void loadStats();
    int recordCount() const { return m_records.size(); }

    QTableWidget* recordTable() const { return m_recordTable; }
    QChartView* chartView() const { return m_chartView; }
    QLabel* statsLabel() const { return m_statsLabel; }

    QString calculateSeverity(const QString& scaleName, int score) const;
    QColor getSeverityColor(const QString& severity) const;

private:
    void setupUi();
    void populateTable();
    void createChart();
    void updateStats();

    QVector<AssessmentRecord> m_records;

    QLabel* m_titleLabel = nullptr;
    QLabel* m_statsLabel = nullptr;
    QTableWidget* m_recordTable = nullptr;
    QChartView* m_chartView = nullptr;
    QChart* m_chart = nullptr;
};

#endif // HISTORY_PAGE_H
