#include "ui/history_page.h"
#include "network/tcp_client.h"
#include "protocol.h"
#include <QtCharts/QChartView>
#include <QtCharts/QChart>
#include <QtCharts/QLineSeries>
#include <QtCharts/QValueAxis>
#include <QtCharts/QBarSeries>
#include <QtCharts/QBarSet>
#include <QtCharts/QBarCategoryAxis>
#include <QHeaderView>
#include <QGroupBox>
#include <QSplitter>
#include <QJsonArray>
#include <QJsonObject>
#include <QDateTime>
#include <algorithm>

HistoryPage::HistoryPage(QWidget* parent) : QWidget(parent) {
    setupUi();
    // Don't load data in constructor - will be called by MainWindow
}

void HistoryPage::setupUi() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(40, 30, 40, 30);
    mainLayout->setSpacing(20);

    // Title
    m_titleLabel = new QLabel("测评历史与数据趋势");
    m_titleLabel->setStyleSheet("font-size: 22px; font-weight: bold; color: #1a237e;");
    mainLayout->addWidget(m_titleLabel);

    // Stats summary
    m_statsLabel = new QLabel();
    m_statsLabel->setWordWrap(true);
    m_statsLabel->setStyleSheet(
        "font-size: 13px; color: #555; padding: 15px; "
        "background: #e3f2fd; border-radius: 6px;"
    );
    mainLayout->addWidget(m_statsLabel);

    // Splitter for table and chart
    auto* splitter = new QSplitter(Qt::Vertical);

    // Record table
    auto* tableGroup = new QGroupBox("历次测评记录");
    tableGroup->setStyleSheet(
        "QGroupBox { font-size: 14px; font-weight: bold; color: #1a237e; "
        "border: 1px solid #ccc; border-radius: 6px; margin-top: 10px; padding-top: 15px; } "
        "QGroupBox::title { subcontrol-origin: margin; left: 10px; padding: 0 5px; }"
    );
    auto* tableLayout = new QVBoxLayout(tableGroup);

    m_recordTable = new QTableWidget();
    m_recordTable->setColumnCount(5);
    m_recordTable->setHorizontalHeaderLabels({"日期", "量表", "得分", "严重程度", "建议"});
    m_recordTable->horizontalHeader()->setStretchLastSection(true);
    m_recordTable->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_recordTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_recordTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_recordTable->setAlternatingRowColors(true);
    m_recordTable->verticalHeader()->setVisible(false);
    tableLayout->addWidget(m_recordTable);

    splitter->addWidget(tableGroup);

    // Chart
    auto* chartGroup = new QGroupBox("得分趋势图");
    chartGroup->setStyleSheet(tableGroup->styleSheet());
    auto* chartLayout = new QVBoxLayout(chartGroup);

    m_chart = new QChart();
    m_chart->setAnimationOptions(QChart::SeriesAnimations);
    m_chart->legend()->setVisible(true);
    m_chart->legend()->setAlignment(Qt::AlignBottom);

    m_chartView = new QChartView(m_chart);
    m_chartView->setRenderHint(QPainter::Antialiasing);
    m_chartView->setMinimumHeight(250);
    chartLayout->addWidget(m_chartView);

    splitter->addWidget(chartGroup);
    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 1);

    mainLayout->addWidget(splitter, 1);
}

// loadMockData() removed - use loadData() to load from server
// (loadMockData body was moved to loadData() which calls the API)

void HistoryPage::populateTable() {
    m_recordTable->clearContents();
    m_recordTable->setRowCount(0);
    m_recordTable->setRowCount(m_records.size());

    for (int i = 0; i < m_records.size(); ++i) {
        const auto& rec = m_records[i];

        m_recordTable->setItem(i, 0, new QTableWidgetItem(rec.date));
        m_recordTable->setItem(i, 1, new QTableWidgetItem(rec.scaleName));
        m_recordTable->setItem(i, 2, new QTableWidgetItem(QString::number(rec.totalScore)));

        auto* severityItem = new QTableWidgetItem(rec.severity);
        severityItem->setForeground(getSeverityColor(rec.severity));
        severityItem->setFont(QFont("", -1, QFont::Bold));
        m_recordTable->setItem(i, 3, severityItem);

        m_recordTable->setItem(i, 4, new QTableWidgetItem(rec.suggestion));
    }

    m_recordTable->resizeColumnsToContents();
}

void HistoryPage::createChart() {
    m_chart->removeAllSeries();
    const auto oldAxes = m_chart->axes();
    for (auto* axis : oldAxes) {
        m_chart->removeAxis(axis);
        delete axis;
    }

    // Separate series by scale type
    QMap<QString, QLineSeries*> seriesMap;

    for (int i = m_records.size() - 1; i >= 0; --i) {
        const auto& rec = m_records[i];
        if (!seriesMap.contains(rec.scaleName)) {
            auto* series = new QLineSeries();
            series->setName(rec.scaleName);
            series->setPointsVisible(true);
            series->setPointLabelsVisible(true);
            series->setPointLabelsFormat("@yPoint");
            seriesMap[rec.scaleName] = series;
        }
        qreal x = static_cast<qreal>(m_records.size() - 1 - i);
        seriesMap[rec.scaleName]->append(x, rec.totalScore);
    }

    for (auto* series : seriesMap) {
        m_chart->addSeries(series);
    }

    m_chart->createDefaultAxes();

    auto axesX = m_chart->axes(Qt::Horizontal);
    if (!axesX.isEmpty()) {
        auto* axisX = axesX.first();
        axisX->setTitleText("测评次序");
    }

    auto axesY = m_chart->axes(Qt::Vertical);
    if (!axesY.isEmpty()) {
        auto* axisY = qobject_cast<QValueAxis*>(axesY.first());
        if (axisY) {
            axisY->setTitleText("得分");
            axisY->setRange(0, 27);
            axisY->setTickCount(10);
        }
    }
}

void HistoryPage::updateStats() {
    if (m_records.isEmpty()) {
        m_statsLabel->setText("暂无测评记录");
        return;
    }

    int totalScore = 0;
    int phqCount = 0;
    int gadCount = 0;
    for (const auto& rec : m_records) {
        totalScore += rec.totalScore;
        if (rec.scaleName == "PHQ-9") phqCount++;
        if (rec.scaleName == "GAD-7") gadCount++;
    }
    double avg = static_cast<double>(totalScore) / m_records.size();

    m_statsLabel->setText(
        QString("总测评次数: %1 次  |  PHQ-9: %2 次  |  GAD-7: %3 次  |  "
                "平均得分: %4  |  最近测评: %5")
            .arg(m_records.size())
            .arg(phqCount)
            .arg(gadCount)
            .arg(avg, 0, 'f', 1)
            .arg(m_records.first().date)
    );
}

void HistoryPage::loadData() {
    // Load assessment history from server
    QJsonObject payload;
    auto* self = this;
    TcpClient::instance().send(
        Message(Protocol::MessageType::GET_ASSESSMENT_HISTORY_REQUEST, 0, payload),
        [self](const Message& response) {
            QMetaObject::invokeMethod(self, [self, response]() {
                if (!self->isVisible()) return;
                
                QJsonObject resp = response.payload();
                if (resp["code"].toInt() == 0) {
                    self->m_records.clear();
                    QJsonObject data = resp["data"].toObject();
                    QJsonArray records = data["records"].toArray();
                    for (const auto& r : records) {
                        QJsonObject rObj = r.toObject();
                        AssessmentRecord record;
                        record.id = rObj["id"].toInt();
                        record.date = rObj["completedAt"].toString();
                        record.scaleName = rObj["scaleName"].toString();
                        record.totalScore = rObj["totalScore"].toInt();
                        record.severity = self->calculateSeverity(record.scaleName, record.totalScore);
                        record.suggestion = rObj["interpretation"].toString();
                        self->m_records.append(record);
                    }

                    // Sort by date descending
                    std::sort(self->m_records.begin(), self->m_records.end(),
                              [](const AssessmentRecord& a, const AssessmentRecord& b) {
                                  return a.date > b.date;
                              });

                    self->populateTable();
                    self->createChart();
                    self->updateStats();
                }
            }, Qt::QueuedConnection);
        }
    );

    // Also load stats
    loadStats();
}

void HistoryPage::loadStats() {
    QJsonObject payload;
    auto* self = this;
    TcpClient::instance().send(
        Message(Protocol::MessageType::GET_ASSESSMENT_STATS_REQUEST, 0, payload),
        [self](const Message& response) {
            QMetaObject::invokeMethod(self, [self, response]() {
                if (!self->isVisible()) return;
                
                QJsonObject resp = response.payload();
                if (resp["code"].toInt() == 0) {
                    // Stats are already displayed in updateStats()
                    // This API can be used for more detailed statistics if required
                }
            }, Qt::QueuedConnection);
        }
    );
}

QString HistoryPage::calculateSeverity(const QString& scaleName, int score) const {
    if (scaleName.contains("PHQ-9") || scaleName == "PHQ-9") {
        if (score <= 4) return "正常";
        if (score <= 9) return "轻度抑郁";
        if (score <= 14) return "中度抑郁";
        if (score <= 19) return "中重度抑郁";
        return "重度抑郁";
    }
    if (scaleName.contains("GAD-7") || scaleName == "GAD-7") {
        if (score <= 4) return "正常";
        if (score <= 9) return "轻度焦虑";
        if (score <= 14) return "中度焦虑";
        return "重度焦虑";
    }
    if (scaleName.contains("SAS")) {
        if (score < 50) return "正常";
        if (score <= 59) return "轻度焦虑";
        if (score <= 69) return "中度焦虑";
        return "重度焦虑";
    }
    if (scaleName.contains("PSS")) {
        if (score <= 13) return "低压力";
        if (score <= 26) return "中等压力";
        return "高压力";
    }
    if (scaleName.contains("RSES") || scaleName.contains("自尊")) {
        if (score >= 35) return "高自尊";
        if (score >= 25) return "中等自尊";
        return "低自尊";
    }
    if (scaleName.contains("PSQI") || scaleName.contains("睡眠")) {
        if (score <= 5) return "睡眠良好";
        if (score <= 10) return "轻度障碍";
        return "明显障碍";
    }
    // Generic fallback using server result level
    return "已完成";
}

QColor HistoryPage::getSeverityColor(const QString& severity) const {
    static const QMap<QString, QColor> colorMap = {
        {"无抑郁症状", QColor(76, 175, 80)},
        {"轻度抑郁",   QColor(139, 195, 74)},
        {"中度抑郁",   QColor(255, 152, 0)},
        {"中重度抑郁", QColor(244, 67, 54)},
        {"重度抑郁",   QColor(183, 28, 28)},
        {"无焦虑症状", QColor(76, 175, 80)},
        {"轻度焦虑",   QColor(139, 195, 74)},
        {"中度焦虑",   QColor(255, 152, 0)},
        {"重度焦虑",   QColor(183, 28, 28)},
    };
    return colorMap.value(severity, QColor(128, 128, 128));
}
