#include "ui/counselor_page.h"
#include "network/tcp_client.h"
#include "protocol.h"
#include <QGroupBox>
#include <QFormLayout>
#include <QMessageBox>
#include <QHeaderView>
#include <QTextEdit>
#include <QComboBox>
#include <QLineEdit>

CounselorPage::CounselorPage(QWidget* parent)
    : QWidget(parent)
{
    setupUi();
}

void CounselorPage::setupUi() {
    m_mainLayout = new QVBoxLayout(this);
    m_mainLayout->setContentsMargins(30, 30, 30, 30);
    m_mainLayout->setSpacing(20);

    // Title
    m_titleLabel = new QLabel("咨询师工作台");
    m_titleLabel->setStyleSheet(
        "font-size: 22px; font-weight: 600; color: #5D4E6D;"
    );
    m_mainLayout->addWidget(m_titleLabel);

    // Tab widget
    m_tabWidget = new QTabWidget();
    m_tabWidget->setStyleSheet(
        "QTabWidget::pane { border: 1px solid #E8D5E0; border-radius: 12px; }"
        "QTabBar::tab { padding: 10px 20px; font-size: 14px; }"
        "QTabBar::tab:selected { color: #9B59B6; font-weight: 600; }"
    );

    // ========== Tab 1: 预约管理 ==========
    m_appointmentTab = new QWidget();
    auto* aptLayout = new QVBoxLayout(m_appointmentTab);
    aptLayout->setContentsMargins(15, 15, 15, 15);
    aptLayout->setSpacing(12);

    m_refreshApptBtn = new QPushButton("刷新预约");
    m_refreshApptBtn->setStyleSheet(
        "QPushButton { padding: 8px 16px; background-color: #9B59B6; color: white;"
        "  border-radius: 8px; font-size: 13px; }"
        "QPushButton:hover { background-color: #8E44AD; }"
    );
    connect(m_refreshApptBtn, &QPushButton::clicked, this, &CounselorPage::onRefreshAppointments);
    aptLayout->addWidget(m_refreshApptBtn, 0, Qt::AlignLeft);

    m_appointmentTable = new QTableWidget();
    m_appointmentTable->setColumnCount(6);
    m_appointmentTable->setHorizontalHeaderLabels({"ID", "用户", "时间", "时长", "状态", "操作"});
    m_appointmentTable->horizontalHeader()->setStretchLastSection(true);
    m_appointmentTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_appointmentTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_appointmentTable->setStyleSheet(
        "QTableWidget { gridline-color: #E8D5E0; border: 1px solid #E8D5E0;"
        "  border-radius: 8px; selection-background-color: #F3E8F7; }"
    );
    aptLayout->addWidget(m_appointmentTable);

    m_tabWidget->addTab(m_appointmentTab, "预约管理");

    // ========== Tab 2: 发布测评任务 ==========
    m_publishTab = new QWidget();
    auto* pubLayout = new QVBoxLayout(m_publishTab);
    pubLayout->setContentsMargins(15, 15, 15, 15);
    pubLayout->setSpacing(12);

    auto* pubForm = new QFormLayout();
    pubForm->setLabelAlignment(Qt::AlignRight);
    pubForm->setHorizontalSpacing(15);
    pubForm->setVerticalSpacing(12);

    m_scaleCombo = new QComboBox();
    m_scaleCombo->setStyleSheet("padding: 6px 10px; border: 1px solid #E8D5E0; border-radius: 8px;");
    pubForm->addRow("选择量表：", m_scaleCombo);

    m_reportTitleEdit = new QLineEdit();
    m_reportTitleEdit->setPlaceholderText("请输入任务标题");
    m_reportTitleEdit->setStyleSheet("padding: 6px 10px; border: 1px solid #E8D5E0; border-radius: 8px;");
    pubForm->addRow("任务标题：", m_reportTitleEdit);

    m_reportDescEdit = new QTextEdit();
    m_reportDescEdit->setMaximumHeight(80);
    m_reportDescEdit->setPlaceholderText("任务说明（可选）");
    m_reportDescEdit->setStyleSheet("padding: 6px 10px; border: 1px solid #E8D5E0; border-radius: 8px;");
    pubForm->addRow("任务说明：", m_reportDescEdit);

    m_targetCombo = new QComboBox();
    m_targetCombo->addItem("全部用户", "all");
    m_targetCombo->addItem("指定用户", "specific");
    m_targetCombo->setStyleSheet("padding: 6px 10px; border: 1px solid #E8D5E0; border-radius: 8px;");
    pubForm->addRow("发布对象：", m_targetCombo);

    pubLayout->addLayout(pubForm);

    m_publishBtn = new QPushButton("发布任务");
    m_publishBtn->setStyleSheet(
        "QPushButton { padding: 10px 24px; background-color: #9B59B6; color: white;"
        "  border-radius: 8px; font-size: 14px; font-weight: 500; }"
        "QPushButton:hover { background-color: #8E44AD; }"
    );
    connect(m_publishBtn, &QPushButton::clicked, this, &CounselorPage::onPublishReport);
    pubLayout->addWidget(m_publishBtn, 0, Qt::AlignLeft);
    pubLayout->addStretch();

    m_tabWidget->addTab(m_publishTab, "发布任务");

    // ========== Tab 3: 历史报告 ==========
    m_historyTab = new QWidget();
    auto* histLayout = new QVBoxLayout(m_historyTab);
    histLayout->setContentsMargins(15, 15, 15, 15);
    histLayout->setSpacing(12);

    m_refreshReportsBtn = new QPushButton("刷新报告");
    m_refreshReportsBtn->setStyleSheet(
        "QPushButton { padding: 8px 16px; background-color: #9B59B6; color: white;"
        "  border-radius: 8px; font-size: 13px; }"
        "QPushButton:hover { background-color: #8E44AD; }"
    );
    connect(m_refreshReportsBtn, &QPushButton::clicked, this, &CounselorPage::onRefreshReports);
    histLayout->addWidget(m_refreshReportsBtn, 0, Qt::AlignLeft);

    m_reportTable = new QTableWidget();
    m_reportTable->setColumnCount(5);
    m_reportTable->setHorizontalHeaderLabels({"记录ID", "用户", "量表", "总分", "完成时间"});
    m_reportTable->horizontalHeader()->setStretchLastSection(true);
    m_reportTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_reportTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_reportTable->setStyleSheet(
        "QTableWidget { gridline-color: #E8D5E0; border: 1px solid #E8D5E0;"
        "  border-radius: 8px; selection-background-color: #F3E8F7; }"
    );
    histLayout->addWidget(m_reportTable);

    m_tabWidget->addTab(m_historyTab, "历史报告");

    m_mainLayout->addWidget(m_tabWidget);
}

void CounselorPage::loadData() {
    // 加载量表列表
    QJsonObject payload;
    TcpClient::instance().send(
        Message(Protocol::MessageType::GET_SCALES_REQUEST, 0, payload),
        [this](const Message& response) {
            if (response.payload()["code"].toInt() == 0) {
                m_scaleCombo->clear();
                QJsonArray scales = response.payload()["data"].toObject()["scales"].toArray();
                for (const auto& v : scales) {
                    QJsonObject s = v.toObject();
                    m_scaleCombo->addItem(s["name"].toString(), s["id"].toInt());
                }
            }
        }
    );
    loadAppointments();
    loadMyReports();
}

void CounselorPage::loadAppointments() {
    QJsonObject payload;
    payload["role"] = "counselor";
    TcpClient::instance().send(
        Message(Protocol::MessageType::GET_APPOINTMENTS_REQUEST, 0, payload),
        [this](const Message& response) {
            onAppointmentResponse(response);
        }
    );
}

void CounselorPage::onRefreshAppointments() {
    loadAppointments();
}

void CounselorPage::onConfirmAppointment(qint64 appointmentId) {
    QJsonObject payload;
    payload["appointmentId"] = appointmentId;
    payload["action"]         = "confirm";
    TcpClient::instance().send(
        Message(Protocol::MessageType::UPDATE_APPOINTMENT_REQUEST, 0, payload),
        [this](const Message& response) {
            if (response.payload()["code"].toInt() == 0) {
                QMessageBox::information(this, "成功", "预约已确认");
                loadAppointments();
            }
        }
    );
}

void CounselorPage::onCancelAppointment(qint64 appointmentId) {
    QJsonObject payload;
    payload["appointmentId"] = appointmentId;
    payload["action"]         = "cancel";
    TcpClient::instance().send(
        Message(Protocol::MessageType::UPDATE_APPOINTMENT_REQUEST, 0, payload),
        [this](const Message& response) {
            if (response.payload()["code"].toInt() == 0) {
                QMessageBox::information(this, "成功", "预约已取消");
                loadAppointments();
            }
        }
    );
}

void CounselorPage::onPublishReport() {
    QString title = m_reportTitleEdit->text().trimmed();
    if (title.isEmpty()) {
        QMessageBox::warning(this, "提示", "请输入任务标题");
        return;
    }
    if (m_scaleCombo->count() == 0) {
        QMessageBox::warning(this, "提示", "请先选择量表");
        return;
    }

    QJsonObject payload;
    payload["scaleId"]      = m_scaleCombo->currentData().toInt();
    payload["title"]        = title;
    payload["description"]  = m_reportDescEdit->toPlainText().trimmed();
    payload["targetUserIds"] = QJsonArray();  // 空=全部用户

    TcpClient::instance().send(
        Message(Protocol::MessageType::PUBLISH_TASK_REQUEST, 0, payload),
        [this](const Message& response) {
            onPublishReportResponse(response);
        }
    );
}

void CounselorPage::onRefreshReports() {
    loadMyReports();
}

void CounselorPage::loadMyReports() {
    QJsonObject payload;
    TcpClient::instance().send(
        Message(Protocol::MessageType::GET_MY_TASKS_REQUEST, 0, payload),
        [this](const Message& response) {
            onMyReportsResponse(response);
        }
    );
}

void CounselorPage::onAppointmentResponse(const Message& msg) {
    if (msg.payload()["code"].toInt() != 0) {
        QMessageBox::warning(this, "错误", msg.payload()["message"].toString());
        return;
    }
    QJsonArray appointments = msg.payload()["data"].toObject()["appointments"].toArray();
    m_appointmentTable->setRowCount(appointments.size());
    for (int i = 0; i < appointments.size(); ++i) {
        QJsonObject a = appointments[i].toObject();
        m_appointmentTable->setItem(i, 0, new QTableWidgetItem(QString::number(a["id"].toInt())));
        m_appointmentTable->setItem(i, 1, new QTableWidgetItem(a["userName"].toString()));
        m_appointmentTable->setItem(i, 2, new QTableWidgetItem(a["scheduledAt"].toString()));
        m_appointmentTable->setItem(i, 3, new QTableWidgetItem(QString("%1 分钟").arg(a["duration"].toInt())));
        m_appointmentTable->setItem(i, 4, new QTableWidgetItem(a["status"].toString()));

        auto* btnWidget = new QWidget();
        auto* btnLayout = new QHBoxLayout(btnWidget);
        btnLayout->setContentsMargins(0, 0, 0, 0);
        auto* confirmBtn = new QPushButton("确认");
        confirmBtn->setStyleSheet("padding: 4px 8px; font-size: 12px;");
        auto* cancelBtn = new QPushButton("取消");
        cancelBtn->setStyleSheet("padding: 4px 8px; font-size: 12px;");
        btnLayout->addWidget(confirmBtn);
        btnLayout->addWidget(cancelBtn);
        m_appointmentTable->setCellWidget(i, 5, btnWidget);

        qint64 aptId = a["id"].toInt();
        connect(confirmBtn, &QPushButton::clicked, this, [this, aptId]() {
            onConfirmAppointment(aptId);
        });
        connect(cancelBtn, &QPushButton::clicked, this, [this, aptId]() {
            onCancelAppointment(aptId);
        });
    }
}

void CounselorPage::onPublishReportResponse(const Message& msg) {
    if (msg.payload()["code"].toInt() != 0) {
        QMessageBox::warning(this, "发布失败", msg.payload()["message"].toString());
        return;
    }
    QMessageBox::information(this, "成功", "任务已提交，等待管理员审核");
    m_reportTitleEdit->clear();
    m_reportDescEdit->clear();
}

void CounselorPage::onMyReportsResponse(const Message& msg) {
    if (msg.payload()["code"].toInt() != 0) {
        return;
    }
    QJsonArray tasks = msg.payload()["data"].toObject()["tasks"].toArray();
    m_reportTable->setRowCount(tasks.size());
    for (int i = 0; i < tasks.size(); ++i) {
        QJsonObject t = tasks[i].toObject();
        m_reportTable->setItem(i, 0, new QTableWidgetItem(QString::number(t["id"].toInt())));
        m_reportTable->setItem(i, 1, new QTableWidgetItem(t["userName"].toString()));
        m_reportTable->setItem(i, 2, new QTableWidgetItem(t["scaleName"].toString()));
        m_reportTable->setItem(i, 3, new QTableWidgetItem(QString::number(t["totalScore"].toDouble())));
        m_reportTable->setItem(i, 4, new QTableWidgetItem(t["completedAt"].toString()));
    }
}
