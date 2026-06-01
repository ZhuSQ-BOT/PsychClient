#include "ui/task_detail_dialog.h"
#include "utils/style_helper.h"

#include <QJsonArray>
#include <QGroupBox>
#include <QFormLayout>
#include <QHeaderView>
#include <QMessageBox>

TaskDetailDialog::TaskDetailDialog(qint64 taskId, QWidget* parent)
    : QDialog(parent), m_taskId(taskId)
{
    setWindowTitle("任务详情");
    setMinimumSize(900, 650);
    setStyleSheet("background-color: #FFF5F5;");

    setupUi();
    loadData();
}

void TaskDetailDialog::setupUi() {
    m_mainLayout = new QVBoxLayout(this);
    m_mainLayout->setContentsMargins(24, 24, 24, 24);
    m_mainLayout->setSpacing(20);

    // 标题栏
    QHBoxLayout* titleLayout = new QHBoxLayout();
    QLabel* dialogTitle = new QLabel("📊 任务详情");
    dialogTitle->setStyleSheet("font-size: 20px; font-weight: 600; color: #5D4E6D;");
    titleLayout->addWidget(dialogTitle);
    titleLayout->addStretch();

    m_refreshBtn = new QPushButton("🔄 刷新");
    m_refreshBtn->setStyleSheet(StyleHelper::primaryButtonStyle());
    connect(m_refreshBtn, &QPushButton::clicked, this, &TaskDetailDialog::loadData);
    titleLayout->addWidget(m_refreshBtn);

    m_mainLayout->addLayout(titleLayout);

    // 信息区域
    setupInfoSection();

    // 图表区域
    setupChartSection();

    // 表格区域
    setupTableSection();
}

void TaskDetailDialog::setupInfoSection() {
    QGroupBox* infoGroup = new QGroupBox("基本信息");
    infoGroup->setStyleSheet(StyleHelper::cardStyle());
    QFormLayout* formLayout = new QFormLayout(infoGroup);
    formLayout->setSpacing(16);
    formLayout->setContentsMargins(20, 20, 20, 20);

    m_titleLabel = new QLabel("-");
    m_titleLabel->setStyleSheet("font-size: 15px; font-weight: 500; color: #5D4E6D;");
    formLayout->addRow("任务标题：", m_titleLabel);

    m_scaleNameLabel = new QLabel("-");
    m_scaleNameLabel->setStyleSheet("font-size: 15px; color: #5D4E6D;");
    formLayout->addRow("量表：", m_scaleNameLabel);

    m_statusLabel = new QLabel("-");
    m_statusLabel->setStyleSheet("font-size: 15px; font-weight: 500;");
    formLayout->addRow("状态：", m_statusLabel);

    m_createdAtLabel = new QLabel("-");
    m_createdAtLabel->setStyleSheet("font-size: 15px; color: #5D4E6D;");
    formLayout->addRow("发布时间：", m_createdAtLabel);

    m_submitCountLabel = new QLabel("-");
    m_submitCountLabel->setStyleSheet("font-size: 15px; color: #5D4E6D;");
    formLayout->addRow("已提交：", m_submitCountLabel);

    m_mainLayout->addWidget(infoGroup);
}

void TaskDetailDialog::setupChartSection() {
    QGroupBox* chartGroup = new QGroupBox("得分分布");
    chartGroup->setStyleSheet(StyleHelper::cardStyle());
    QVBoxLayout* chartLayout = new QVBoxLayout(chartGroup);
    chartLayout->setContentsMargins(20, 20, 20, 20);

    m_chart = new QChart();
    m_chart->setAnimationOptions(QChart::SeriesAnimations);
    m_chart->setBackgroundVisible(false);

    m_chartView = new QChartView(m_chart);
    m_chartView->setRenderHint(QPainter::Antialiasing);
    m_chartView->setMinimumHeight(220);
    chartLayout->addWidget(m_chartView);

    m_mainLayout->addWidget(chartGroup);
}

void TaskDetailDialog::setupTableSection() {
    QGroupBox* tableGroup = new QGroupBox("用户提交记录");
    tableGroup->setStyleSheet(StyleHelper::cardStyle());
    QVBoxLayout* tableLayout = new QVBoxLayout(tableGroup);
    tableLayout->setContentsMargins(20, 20, 20, 20);

    m_recordTable = new QTableWidget();
    m_recordTable->setColumnCount(5);
    m_recordTable->setHorizontalHeaderLabels({"记录ID", "用户", "量表", "总分", "结果等级", "提交时间"});
    m_recordTable->horizontalHeader()->setStretchLastSection(true);
    m_recordTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_recordTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_recordTable->setStyleSheet(
        "QTableWidget { gridline-color: #E8D5E0; border: 1px solid #E8D5E0; "
        "border-radius: 10px; selection-background-color: #F3E8F7; }"
        "QHeaderView::section { background-color: #FFE8F0; padding: 10px; "
        "border: none; font-weight: 500; color: #5D4E6D; }");
    tableLayout->addWidget(m_recordTable);

    m_mainLayout->addWidget(tableGroup, 1);
}

void TaskDetailDialog::loadData() {
    QJsonObject payload;
    payload["taskId"] = m_taskId;

    TcpClient::instance().send(
        Message(Protocol::MessageType::GET_TASK_REPORT_REQUEST, 0, payload),
        [this](const Message& response) {
            onTaskReportResponse(response);
        });
}

void TaskDetailDialog::onRefreshClicked() {
    loadData();
}

void TaskDetailDialog::onTaskReportResponse(const Message& msg) {
    if (msg.payload()["code"].toInt() != 0) {
        QMessageBox::warning(this, "错误", msg.payload()["message"].toString("获取数据失败"));
        return;
    }

    QJsonObject data = msg.payload()["data"].toObject();
    QJsonArray records = data["records"].toArray();

    // 更新信息（这里简化处理，实际需要额外API获取任务详情）
    m_titleLabel->setText("任务 #" + QString::number(m_taskId));
    m_submitCountLabel->setText(QString::number(records.size()) + " 人");

    // 更新表格
    m_recordTable->setRowCount(records.size());
    for (int i = 0; i < records.size(); ++i) {
        QJsonObject r = records[i].toObject();

        m_recordTable->setItem(i, 0, new QTableWidgetItem(QString::number(r["id"].toVariant().toLongLong())));
        m_recordTable->setItem(i, 1, new QTableWidgetItem(r["userName"].toString()));
        m_recordTable->setItem(i, 2, new QTableWidgetItem(r["scaleName"].toString()));
        m_recordTable->setItem(i, 3, new QTableWidgetItem(QString::number(r["totalScore"].toDouble())));

        QString level = r["resultLevel"].toString();
        QTableWidgetItem* levelItem = new QTableWidgetItem(level);
        if (level == "severe") {
            levelItem->setBackground(QColor(255, 200, 200));
            levelItem->setText("严重");
        } else if (level == "moderate") {
            levelItem->setBackground(QColor(255, 230, 200));
            levelItem->setText("中度");
        } else if (level == "mild") {
            levelItem->setBackground(QColor(255, 250, 200));
            levelItem->setText("轻度");
        } else {
            levelItem->setText("正常");
        }
        m_recordTable->setItem(i, 4, levelItem);

        QString timeStr = r["completedAt"].toString();
        m_recordTable->setItem(i, 5, new QTableWidgetItem(timeStr));
    }

    // 更新图表
    updateChart(records);
}

void TaskDetailDialog::updateChart(const QJsonArray& records) {
    m_chart->removeAllSeries();
    const auto oldAxes = m_chart->axes();
    for (auto axis : oldAxes) {
        m_chart->removeAxis(axis);
    }

    // 统计得分分布（简化版）
    QBarSeries* series = new QBarSeries();
    QBarSet* set = new QBarSet("提交人数");

    int lowCount = 0, midCount = 0, highCount = 0;

    for (const auto& r : records) {
        double score = r.toObject()["totalScore"].toDouble();
        if (score < 10) lowCount++;
        else if (score < 20) midCount++;
        else highCount++;
    }

    *set << lowCount << midCount << highCount;
    set->setColor(QColor(255, 182, 193));
    series->append(set);
    m_chart->addSeries(series);

    QStringList categories;
    categories << "0-9" << "10-19" << "20+";

    QBarCategoryAxis* axisX = new QBarCategoryAxis();
    axisX->append(categories);
    axisX->setLabelsColor(QColor(93, 78, 109));
    m_chart->addAxis(axisX, Qt::AlignBottom);
    series->attachAxis(axisX);

    QValueAxis* axisY = new QValueAxis();
    axisY->setTitleText("人数");
    axisY->setLabelsColor(QColor(93, 78, 109));
    axisY->setTickCount(6);
    m_chart->addAxis(axisY, Qt::AlignLeft);
    series->attachAxis(axisY);

    m_chart->legend()->setVisible(true);
    m_chart->legend()->setAlignment(Qt::AlignBottom);
}
