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
#include <QPushButton>
#include <QJsonArray>
#include <QJsonObject>
#include <QDateTime>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPainter>
#include <QtCharts/QChartView>
#include <QtCharts/QBarSeries>
#include <QtCharts/QBarSet>
#include <QtCharts/QBarCategoryAxis>
#include <QtCharts/QValueAxis>
#include <algorithm>

// ===================== 单次测试详情弹窗 =====================
AssessmentDetailDialog::AssessmentDetailDialog(const AssessmentRecord& record, QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle("测评详情 - " + record.scaleName);
    setMinimumSize(480, 420);
    setStyleSheet("QDialog { background: #FAFAFA; }");

    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(28, 24, 28, 24);
    mainLayout->setSpacing(18);

    // 标题
    auto* title = new QLabel(record.scaleName);
    title->setStyleSheet("font-size: 20px; font-weight: bold; color: #333;");
    mainLayout->addWidget(title);

    // 日期
    auto* dateLabel = new QLabel("测评日期：" + record.date);
    dateLabel->setStyleSheet("font-size: 13px; color: #888;");
    mainLayout->addWidget(dateLabel);

    // 分隔线
    auto* line = new QFrame();
    line->setFrameShape(QFrame::HLine);
    line->setStyleSheet("color: #E0E0E0;");
    mainLayout->addWidget(line);

    // 得分信息
    auto* infoGroup = new QGroupBox("测评结果");
    infoGroup->setStyleSheet(
        "QGroupBox { font-size: 14px; font-weight: bold; color: #5D4E6D;"
        "border: 1px solid #E0E0E0; border-radius: 10px; margin-top: 10px; padding-top: 12px; }"
    );
    auto* infoLayout = new QFormLayout(infoGroup);
    infoLayout->setContentsMargins(18, 18, 18, 18);
    infoLayout->setSpacing(12);

    auto* scoreLabel = new QLabel(QString::number(record.totalScore));
    scoreLabel->setStyleSheet("font-size: 22px; font-weight: bold; color: #5D4E6D;");
    infoLayout->addRow("总得分：", scoreLabel);

        auto* sevLabel = new QLabel(record.severity);
        QColor sevColor = HistoryPage::getSeverityColor(record.severity);
        sevLabel->setStyleSheet(QString(
            "font-size: 15px; font-weight: 600; color: %1;"
        ).arg(sevColor.name()));
    infoLayout->addRow("严重程度：", sevLabel);

    mainLayout->addWidget(infoGroup);

    // 多维度得分（如有）
    if (!record.factorScores.isEmpty()) {
        auto* factorGroup = new QGroupBox("多维度得分");
        factorGroup->setStyleSheet(infoGroup->styleSheet());
        auto* factorLayout = new QVBoxLayout(factorGroup);
        factorLayout->setContentsMargins(18, 18, 18, 18);
        factorLayout->setSpacing(8);

        // 用分组柱状图展示
        auto* factorChart = new QChart();
        factorChart->setAnimationOptions(QChart::SeriesAnimations);
        factorChart->legend()->setVisible(false);

        auto* barSet = new QBarSet("得分");
        QStringList categories;

        // 颜色列表
        QList<QColor> colors = {
            QColor("#4285F4"), QColor("#EA4335"), QColor("#FBBC04"),
            QColor("#34A853"), QColor("#9C27B0"), QColor("#FF7043")
        };
        int ci = 0;

        for (auto it = record.factorScores.constBegin(); it != record.factorScores.constEnd(); ++it) {
            QString label = it.key();
            // 尝试转为中文标签
            static QMap<QString, QString> labelMap;
            if (labelMap.isEmpty()) {
                labelMap = {
                    {"depression", "抑郁情绪"}, {"anxiety", "焦虑情绪"},
                    {"somatic", "躯体症状"}, {"positive", "积极情绪"},
                    {"negative", "消极情绪"}, {"stress", "压力感知"},
                    {"self_esteem", "自尊水平"}, {"sleep", "睡眠质量"},
                    {"fatigue", "疲劳程度"}, {"appetite", "食欲变化"},
                    {"anhedonia", "兴趣缺乏"}, {"mood", "情绪状态"},
                    {"sleep_issue", "睡眠问题"}, {"energy", "精力水平"},
                    {"eating", "饮食变化"}, {"self_worth", "自我价值"},
                    {"concentration", "注意力"}, {"movement", "运动/行为"},
                    {"suicide", "自杀意念"}, {"nervousness", "紧张感"},
                    {"worry", "担忧程度"}, {"relaxation", "放松能力"},
                    {"restlessness", "不安程度"}, {"irritability", "易激惹"},
                };
            }
            QString displayLabel = labelMap.value(label, label);
            categories << displayLabel;
            *barSet << it.value().toDouble();

            QColor c = colors.value(ci % colors.size());
            barSet->setBrush(QBrush(c));
            ci++;
        }

        auto* barSeries = new QBarSeries();
        barSeries->append(barSet);
        barSeries->setLabelsVisible(true);
        barSeries->setLabelsFormat("@v");
        factorChart->addSeries(barSeries);

        auto* axisX = new QBarCategoryAxis();
        axisX->append(categories);
        axisX->setLabelsAngle(-30);
        factorChart->addAxis(axisX, Qt::AlignBottom);
        barSeries->attachAxis(axisX);

        qreal maxV = 0;
        for (auto it = record.factorScores.constBegin(); it != record.factorScores.constEnd(); ++it) {
            if (it.value().toDouble() > maxV) maxV = it.value().toDouble();
        }
        auto* axisY = new QValueAxis();
        axisY->setRange(0, qMax(maxV * 1.3, 1.0));
        axisY->setTitleText("得分");
        factorChart->addAxis(axisY, Qt::AlignLeft);
        barSeries->attachAxis(axisY);

        auto* chartView = new QChartView(factorChart);
        chartView->setRenderHint(QPainter::Antialiasing);
        chartView->setMinimumHeight(200);
        factorLayout->addWidget(chartView);

        mainLayout->addWidget(factorGroup);
    }

    // 建议
    if (!record.suggestion.isEmpty()) {
        auto* suggGroup = new QGroupBox("结果解读");
        suggGroup->setStyleSheet(infoGroup->styleSheet());
        auto* suggLayout = new QVBoxLayout(suggGroup);
        suggLayout->setContentsMargins(18, 18, 18, 18);

        auto* suggLabel = new QLabel(record.suggestion);
        suggLabel->setWordWrap(true);
        suggLabel->setStyleSheet("font-size: 13px; color: #555; line-height: 1.6;");
        suggLayout->addWidget(suggLabel);

        mainLayout->addWidget(suggGroup);
    }

    mainLayout->addStretch();

    // 关闭按钮
    auto* closeBtn = new QPushButton("关闭");
    closeBtn->setStyleSheet(
        "QPushButton { background: #5D4E6D; color: white; padding: 8px 28px;"
        "border: none; border-radius: 6px; font-size: 14px; }"
        "QPushButton:hover { background: #4a3d5a; }"
    );
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::accept);
    auto* btnLayout = new QHBoxLayout();
    btnLayout->addStretch();
    btnLayout->addWidget(closeBtn);
    mainLayout->addLayout(btnLayout);
}

// ===================== HistoryPage =====================
HistoryPage::HistoryPage(QWidget* parent) : QWidget(parent), m_currentCategory("") {
    setupUi();
}

void HistoryPage::setupUi() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(40, 30, 40, 30);
    mainLayout->setSpacing(16);

    // 标题
    m_titleLabel = new QLabel("测评历史与数据趋势");
    m_titleLabel->setStyleSheet("font-size: 22px; font-weight: bold; color: #333;");
    mainLayout->addWidget(m_titleLabel);

    // 统计摘要
    m_statsLabel = new QLabel();
    m_statsLabel->setWordWrap(true);
    m_statsLabel->setStyleSheet(
        "font-size: 13px; color: #555; padding: 12px 16px;"
        "background: #F3E5F5; border-radius: 8px; border: 1px solid #E1BEE7;"
    );
    mainLayout->addWidget(m_statsLabel);

    // 分类标签栏
    m_categoryTabWidget = new QWidget(this);
    m_categoryTabLayout = new QHBoxLayout(m_categoryTabWidget);
    m_categoryTabLayout->setContentsMargins(0, 0, 0, 0);
    m_categoryTabLayout->setSpacing(10);
    mainLayout->addWidget(m_categoryTabWidget);
    updateCategoryTabs();

    // 趋势图 + 表格区域
    m_trendWidget = new QWidget(this);
    auto* trendLayout = new QVBoxLayout(m_trendWidget);
    trendLayout->setContentsMargins(0, 0, 0, 0);
    trendLayout->setSpacing(14);

    // 表格组
    auto* tableGroup = new QGroupBox("历次测评记录");
    tableGroup->setStyleSheet(
        "QGroupBox { font-size: 14px; font-weight: bold; color: #5D4E6D;"
        "border: 1px solid #E0E0E0; border-radius: 10px; margin-top: 10px; padding-top: 14px; }"
    );
    auto* tableLayout = new QVBoxLayout(tableGroup);
    tableLayout->setContentsMargins(14, 14, 14, 14);

    m_recordTable = new QTableWidget();
    m_recordTable->setColumnCount(6);
    m_recordTable->setHorizontalHeaderLabels({"日期", "量表", "分类", "得分", "严重程度", "操作"});
    m_recordTable->horizontalHeader()->setStretchLastSection(true);
    m_recordTable->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_recordTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_recordTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_recordTable->setAlternatingRowColors(true);
    m_recordTable->verticalHeader()->setVisible(false);
    m_recordTable->setStyleSheet(
        "QTableWidget { background: white; border: none; gridline-color: #F0F0F0; }"
        "QTableWidget::item { padding: 8px 6px; }"
        "QTableWidget::item:selected { background: #F3E5F5; color: black; }"
        "QHeaderView::section { background: #FAFAFA; padding: 8px; font-weight: 600;"
        "border: none; border-bottom: 2px solid #E0E0E0; }"
    );
    tableLayout->addWidget(m_recordTable);
    trendLayout->addWidget(tableGroup, 1);

    // 趋势图组
    auto* chartGroup = new QGroupBox("得分趋势");
    chartGroup->setStyleSheet(tableGroup->styleSheet());
    auto* chartLayout = new QVBoxLayout(chartGroup);
    chartLayout->setContentsMargins(14, 14, 14, 14);

    m_chart = new QChart();
    m_chart->setAnimationOptions(QChart::SeriesAnimations);
    m_chart->legend()->setVisible(true);
    m_chart->legend()->setAlignment(Qt::AlignBottom);
    m_chart->setTitle("得分变化趋势");

    m_chartView = new QChartView(m_chart);
    m_chartView->setRenderHint(QPainter::Antialiasing);
    m_chartView->setMinimumHeight(260);
    chartLayout->addWidget(m_chartView);
    trendLayout->addWidget(chartGroup, 1);

    mainLayout->addWidget(m_trendWidget, 1);
}

// 旧分类 → 功能类型映射
static QString mapCategory(const QString& raw) {
    static QMap<QString, QString> m;
    if (m.isEmpty()) {
        m = {
            {"personality", "人格测量"}, {"personality", "人格测量"},
            {"stress", "症状筛查"}, {"情绪", "症状筛查"},
            {"人格", "人格测量"}, {"压力", "症状筛查"},
            {"depression", "症状筛查"}, {"anxiety", "症状筛查"},
            {"sleep", "症状筛查"}, {"trauma", "诊断辅助"},
            {"social", "症状筛查"}, {"addiction", "诊断辅助"},
            {"eating", "症状筛查"}, {"development", "发展评估"},
            {"career", "职业测评"}, {"personality_test", "人格测量"},
            {"mbti", "职业测评"}, {"holland", "职业测评"},
            {"occupation", "职业测评"}, {"job", "职业测评"},
        };
    }
    QString result = m.value(raw.toLower(), raw);
    // 若映射后不在5个分类中，归为症状筛查
    static QStringList valid = {"症状筛查","诊断辅助","人格测量","发展评估","职业测评"};
    return valid.contains(result) ? result : "症状筛查";
}

void HistoryPage::loadData() {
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
                        record.category = mapCategory(rObj["category"].toString("症状筛查"));
                        record.severity = self->calculateSeverity(record.scaleName, record.totalScore);
                        record.suggestion = rObj["interpretation"].toString();
                        record.factorScores = rObj["factorScores"].toObject();
                        self->m_records.append(record);
                    }
                    // 按日期降序
                    std::sort(self->m_records.begin(), self->m_records.end(),
                              [](const AssessmentRecord& a, const AssessmentRecord& b) {
                                  return a.date > b.date;
                              });
                    self->filterByCategory(self->m_currentCategory);
                }
            }, Qt::QueuedConnection);
        }
    );
    loadStats();
}

void HistoryPage::filterByCategory(const QString& category) {
    m_currentCategory = category;
    m_filteredRecords.clear();

    if (category.isEmpty() || category == "全部") {
        m_filteredRecords = m_records;
    } else {
        for (const auto& r : m_records) {
            if (r.category == category) m_filteredRecords.append(r);
        }
    }
    populateTable();
    createChart();
    updateStats();
    updateCategoryTabs();  // 刷新标签选中状态
}

void HistoryPage::populateTable() {
    m_recordTable->clearContents();
    m_recordTable->setRowCount(m_filteredRecords.size());

    for (int i = 0; i < m_filteredRecords.size(); ++i) {
        const auto& rec = m_filteredRecords[i];

        m_recordTable->setItem(i, 0, new QTableWidgetItem(rec.date));
        m_recordTable->setItem(i, 1, new QTableWidgetItem(rec.scaleName));
        m_recordTable->setItem(i, 2, new QTableWidgetItem(rec.category));

        auto* scoreItem = new QTableWidgetItem(QString::number(rec.totalScore));
        scoreItem->setTextAlignment(Qt::AlignCenter);
        m_recordTable->setItem(i, 3, scoreItem);

        auto* sevItem = new QTableWidgetItem(rec.severity);
        sevItem->setForeground(getSeverityColor(rec.severity));
        sevItem->setFont(QFont("", -1, QFont::Bold));
        m_recordTable->setItem(i, 4, sevItem);

        // 操作按钮
        auto* btnLayout = new QHBoxLayout();
        btnLayout->setContentsMargins(4, 2, 4, 2);
        btnLayout->setSpacing(6);

        auto* detailBtn = new QPushButton("📋 详情");
        detailBtn->setStyleSheet(
            "QPushButton { padding: 4px 10px; font-size: 12px; border-radius: 4px;"
            "background: #F3E5F5; color: #5D4E6D; border: 1px solid #E1BEE7; }"
            "QPushButton:hover { background: #E1BEE7; }"
        );
        detailBtn->setProperty("recordIndex", QVariant::fromValue(i));
        connect(detailBtn, &QPushButton::clicked, this, [this, i]() {
            showRecordDetail(i);
        });
        btnLayout->addWidget(detailBtn);

        // "和AI聊聊"按钮
        auto* aiBtn = new QPushButton("🤖 AI");
        aiBtn->setStyleSheet(
            "QPushButton { padding: 4px 10px; font-size: 12px; border-radius: 4px;"
            "background: #E8F5E9; color: #2E7D32; border: 1px solid #C8E6C9; }"
            "QPushButton:hover { background: #C8E6C9; }"
        );
        connect(aiBtn, &QPushButton::clicked, this, [this, i]() {
            // 将测评结果发送给AI助手（通过信号或直接调用ChatPage）
            const auto& rec = m_filteredRecords[i];
            emit requestAiChat(rec.scaleName, rec.totalScore, rec.severity, rec.suggestion);
        });
        btnLayout->addWidget(aiBtn);

        btnLayout->addStretch();

        auto* btnWidget = new QWidget();
        btnWidget->setLayout(btnLayout);
        m_recordTable->setCellWidget(i, 5, btnWidget);
    }
    m_recordTable->resizeColumnsToContents();
}

void HistoryPage::createChart() {
    m_chart->removeAllSeries();
    const auto oldAxes = m_chart->axes();
    for (auto* axis : oldAxes) { m_chart->removeAxis(axis); delete axis; }

    if (m_filteredRecords.isEmpty()) {
        m_chart->setTitle("暂无数据");
        return;
    }

    // 按量表名称分组画折线
    QMap<QString, QLineSeries*> seriesMap;
    int idx = 0;
    for (const auto& rec : m_filteredRecords) {
        if (!seriesMap.contains(rec.scaleName)) {
            auto* series = new QLineSeries();
            series->setName(rec.scaleName);
            series->setPointsVisible(true);
            series->setPointLabelsVisible(true);
            series->setPointLabelsFormat("@yPoint");
            seriesMap[rec.scaleName] = series;
        }
        seriesMap[rec.scaleName]->append(idx, rec.totalScore);
        idx++;
    }

    for (auto* s : seriesMap) m_chart->addSeries(s);

    // 坐标轴
    auto* axisX = new QValueAxis();
    axisX->setTitleText("测评次序（从旧到新）");
    axisX->setRange(0, qMax(idx - 1, 1));
    axisX->setTickCount(qMin(idx + 1, 10));
    m_chart->addAxis(axisX, Qt::AlignBottom);
    for (auto* s : seriesMap) s->attachAxis(axisX);

    // Y轴：根据分类取合适范围
    int maxScore = 30;
    for (const auto& rec : m_filteredRecords) {
        if (rec.totalScore > maxScore) maxScore = rec.totalScore;
    }
    auto* axisY = new QValueAxis();
    axisY->setTitleText("得分");
    axisY->setRange(0, maxScore * 1.2 + 5);
    axisY->setTickCount(8);
    m_chart->addAxis(axisY, Qt::AlignLeft);
    for (auto* s : seriesMap) s->attachAxis(axisY);

    m_chart->setTitle(m_currentCategory.isEmpty() || m_currentCategory == "全部"
                      ? "全部量表得分趋势" : m_currentCategory + "得分趋势");
}

void HistoryPage::updateStats() {
    if (m_filteredRecords.isEmpty()) {
        m_statsLabel->setText("暂无该分类的测评记录");
        return;
    }
    int total = 0;
    int maxScore = 0, minScore = 999;
    QString lastDate = m_filteredRecords.first().date;
    for (const auto& r : m_filteredRecords) {
        total += r.totalScore;
        if (r.totalScore > maxScore) maxScore = r.totalScore;
        if (r.totalScore < minScore) minScore = r.totalScore;
    }
    double avg = double(total) / m_filteredRecords.size();
    m_statsLabel->setText(QString(
        "📊 共 %1 次测评  |  "
        "平均得分：%2  |  "
        "最高：%3  |  "
        "最低：%4  |  "
        "最近测评：%5"
    ).arg(m_filteredRecords.size())
     .arg(avg, 0, 'f', 1)
     .arg(maxScore).arg(minScore).arg(lastDate));
}

void HistoryPage::updateCategoryTabs() {
    // 清空
    QLayoutItem* child;
    while ((child = m_categoryTabLayout->takeAt(0)) != nullptr) {
        delete child->widget(); delete child;
    }

    QStringList tabs;
    tabs << "全部" << "症状筛查" << "诊断辅助" << "人格测量" << "发展评估" << "职业测评";

    for (const QString& tab : tabs) {
        auto* btn = new QPushButton(tab);
        btn->setCheckable(true);
        btn->setChecked((m_currentCategory.isEmpty() && tab == "全部") ||
                        m_currentCategory == tab);
        btn->setStyleSheet(
            "QPushButton {"
            "  background: #ffffff; color: #666; border: 1px solid #e0e0e0;"
            "  border-radius: 18px; padding: 7px 18px; font-size: 13px; font-weight: 500;"
            "}"
            "QPushButton:checked {"
            "  background: #5D4E6D; color: white; border: 1px solid #5D4E6D;"
            "}"
            "QPushButton:hover { background: #f5f5f5; }"
            "QPushButton:checked:hover { background: #4a3d5a; }"
        );
        QString cat = (tab == "全部") ? "" : tab;
        connect(btn, &QPushButton::clicked, this, [this, cat]() {
            filterByCategory(cat);
        });
        m_categoryTabLayout->addWidget(btn);
    }
    m_categoryTabLayout->addStretch();
}

void HistoryPage::showRecordDetail(int recordIndex) {
    if (recordIndex < 0 || recordIndex >= m_filteredRecords.size()) return;
    AssessmentDetailDialog dlg(m_filteredRecords[recordIndex], this);
    dlg.exec();
}

QString HistoryPage::calculateSeverity(const QString& scaleName, int score) {
    if (scaleName.contains("PHQ", Qt::CaseInsensitive)) {
        if (score <= 4) return "正常";
        if (score <= 9) return "轻度抑郁";
        if (score <= 14) return "中度抑郁";
        if (score <= 19) return "中重度抑郁";
        return "重度抑郁";
    }
    if (scaleName.contains("GAD", Qt::CaseInsensitive)) {
        if (score <= 4) return "正常";
        if (score <= 9) return "轻度焦虑";
        if (score <= 14) return "中度焦虑";
        return "重度焦虑";
    }
    if (scaleName.contains("SAS", Qt::CaseInsensitive)) {
        if (score < 50) return "正常";
        if (score <= 59) return "轻度焦虑";
        if (score <= 69) return "中度焦虑";
        return "重度焦虑";
    }
    if (scaleName.contains("PSS", Qt::CaseInsensitive) || scaleName.contains("压力", Qt::CaseInsensitive)) {
        if (score <= 13) return "低压力";
        if (score <= 26) return "中等压力";
        return "高压力";
    }
    if (scaleName.contains("自尊", Qt::CaseInsensitive) || scaleName.contains("RSES", Qt::CaseInsensitive)) {
        if (score >= 35) return "高自尊";
        if (score >= 25) return "中等自尊";
        return "低自尊";
    }
    if (scaleName.contains("睡眠", Qt::CaseInsensitive) || scaleName.contains("PSQI", Qt::CaseInsensitive)) {
        if (score <= 5) return "睡眠良好";
        if (score <= 10) return "轻度障碍";
        return "明显障碍";
    }
    return "已完成";
}

QColor HistoryPage::getSeverityColor(const QString& severity) {
    static const QMap<QString, QColor> m = {
        {"正常", QColor(76, 175, 80)},
        {"低压力", QColor(76, 175, 80)},
        {"睡眠良好", QColor(76, 175, 80)},
        {"高自尊", QColor(76, 175, 80)},
        {"轻度抑郁", QColor(139, 195, 74)},
        {"轻度焦虑", QColor(139, 195, 74)},
        {"中等压力", QColor(139, 195, 74)},
        {"中等自尊", QColor(139, 195, 74)},
        {"中度抑郁", QColor(255, 152, 0)},
        {"中度焦虑", QColor(255, 152, 0)},
        {"高压力", QColor(255, 152, 0)},
        {"明显障碍", QColor(255, 152, 0)},
        {"中重度抑郁", QColor(244, 67, 54)},
        {"重度抑郁", QColor(183, 28, 28)},
        {"重度焦虑", QColor(183, 28, 28)},
    };
    return m.value(severity, QColor(120, 120, 120));
}

// loadStats() - 从服务器获取统计数据（当前已在 updateStats() 中本地计算，此函数保留接口）
void HistoryPage::loadStats() {
    // 当前统计数据已在 updateStats() 中本地计算
    // 此函数保留以供未来扩展（如需要服务端聚合数据）
    Q_UNUSED(updateStats());
}
