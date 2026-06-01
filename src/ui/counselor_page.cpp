#include "ui/counselor_page.h"
#include "ui/task_detail_dialog.h"
#include "network/tcp_client.h"
#include "utils/style_helper.h"
#include "protocol.h"

#include <QGroupBox>
#include <QFormLayout>
#include <QMessageBox>
#include <QHeaderView>
#include <QDateTimeEdit>
#include <QDialog>
#include <QListWidget>
#include <QDialogButtonBox>
#include <QEventLoop>
#include <QTimer>
#include <QApplication>

CounselorPage::CounselorPage(QWidget* parent)
    : QWidget(parent)
{
    setStyleSheet("background-color: #FFF5F5;");
    setupUi();
}

void CounselorPage::setupUi() {
    m_mainLayout = new QVBoxLayout(this);
    m_mainLayout->setContentsMargins(30, 30, 30, 30);
    m_mainLayout->setSpacing(20);

    // Title
    m_titleLabel = new QLabel("🌸 咨询师工作台");
    m_titleLabel->setStyleSheet("font-size: 22px; font-weight: 600; color: #5D4E6D;");
    m_mainLayout->addWidget(m_titleLabel);

    // Tab widget
    m_tabWidget = new QTabWidget();
    m_tabWidget->setStyleSheet(
        "QTabWidget::pane { border: 1px solid #E8D5E0; border-radius: 12px; }"
        "QTabBar::tab { padding: 10px 20px; font-size: 14px; border-radius: 8px 8px 0 0; }"
        "QTabBar::tab:selected { background-color: #FFE8F0; color: #5D4E6D; font-weight: 600; }"
        "QTabBar::tab:!selected { background-color: #F8F0F5; color: #8B7B9A; }");

    // ========== Tab 1: 预约管理 ==========
    m_appointmentTab = new QWidget();
    auto* aptLayout = new QVBoxLayout(m_appointmentTab);
    aptLayout->setContentsMargins(18, 18, 18, 18);
    aptLayout->setSpacing(16);

    m_refreshApptBtn = new QPushButton("🔄 刷新预约");
    m_refreshApptBtn->setStyleSheet(StyleHelper::primaryButtonStyle());
    connect(m_refreshApptBtn, &QPushButton::clicked, this, &CounselorPage::onRefreshAppointments);
    aptLayout->addWidget(m_refreshApptBtn, 0, Qt::AlignLeft);

    m_appointmentTable = new QTableWidget();
    m_appointmentTable->setColumnCount(6);
    m_appointmentTable->setHorizontalHeaderLabels({"ID", "用户", "时间", "时长", "状态", "操作"});
    m_appointmentTable->horizontalHeader()->setStretchLastSection(true);
    m_appointmentTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_appointmentTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_appointmentTable->setStyleSheet(StyleHelper::tableStyle());
    aptLayout->addWidget(m_appointmentTable);

    m_tabWidget->addTab(m_appointmentTab, "📅 预约管理");

    // ========== Tab 2: 发布任务 ==========
    m_publishTab = new QWidget();
    auto* pubLayout = new QVBoxLayout(m_publishTab);
    pubLayout->setContentsMargins(18, 18, 18, 18);
    pubLayout->setSpacing(18);

    QGroupBox* pubGroup = new QGroupBox("发布新测评任务");
    pubGroup->setStyleSheet(StyleHelper::cardStyle());
    QFormLayout* pubForm = new QFormLayout(pubGroup);
    pubForm->setLabelAlignment(Qt::AlignRight);
    pubForm->setHorizontalSpacing(15);
    pubForm->setVerticalSpacing(16);
    pubForm->setContentsMargins(25, 25, 25, 25);

    m_scaleCombo = new QComboBox();
    m_scaleCombo->setStyleSheet(StyleHelper::lineEditStyle());
    m_scaleCombo->setMinimumHeight(40);
    pubForm->addRow("选择量表：", m_scaleCombo);

    m_taskTitleEdit = new QLineEdit();
    m_taskTitleEdit->setPlaceholderText("请输入任务标题...");
    m_taskTitleEdit->setStyleSheet(StyleHelper::lineEditStyle());
    m_taskTitleEdit->setMinimumHeight(40);
    pubForm->addRow("任务标题：", m_taskTitleEdit);

    m_taskDescEdit = new QTextEdit();
    m_taskDescEdit->setMaximumHeight(100);
    m_taskDescEdit->setPlaceholderText("任务说明（可选）");
    m_taskDescEdit->setStyleSheet(StyleHelper::lineEditStyle());
    pubForm->addRow("任务说明：", m_taskDescEdit);

    m_targetCombo = new QComboBox();
    m_targetCombo->addItem("所有用户", "all");
    m_targetCombo->addItem("指定用户", "specific");
    m_targetCombo->setStyleSheet(StyleHelper::lineEditStyle());
    m_targetCombo->setMinimumHeight(40);
    connect(m_targetCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &CounselorPage::onTargetChanged);
    pubForm->addRow("发布对象：", m_targetCombo);

    m_dueDateEdit = new QDateTimeEdit();
    m_dueDateEdit->setCalendarPopup(true);
    m_dueDateEdit->setDateTime(QDateTime::currentDateTime().addDays(7));
    m_dueDateEdit->setStyleSheet(StyleHelper::lineEditStyle());
    m_dueDateEdit->setMinimumHeight(40);
    pubForm->addRow("截止日期：", m_dueDateEdit);

    pubLayout->addWidget(pubGroup);

    m_publishBtn = new QPushButton("✅ 发布任务");
    m_publishBtn->setStyleSheet(StyleHelper::primaryButtonStyle());
    connect(m_publishBtn, &QPushButton::clicked, this, &CounselorPage::onPublishTask);
    pubLayout->addWidget(m_publishBtn, 0, Qt::AlignLeft);
    pubLayout->addStretch();

    m_tabWidget->addTab(m_publishTab, "📝 发布任务");

    // ========== Tab 3: 我的任务 ==========
    m_myTasksTab = new QWidget();
    auto* taskLayout = new QVBoxLayout(m_myTasksTab);
    taskLayout->setContentsMargins(18, 18, 18, 18);
    taskLayout->setSpacing(16);

    m_refreshTasksBtn = new QPushButton("🔄 刷新任务");
    m_refreshTasksBtn->setStyleSheet(StyleHelper::primaryButtonStyle());
    connect(m_refreshTasksBtn, &QPushButton::clicked, this, &CounselorPage::onRefreshTasks);
    taskLayout->addWidget(m_refreshTasksBtn, 0, Qt::AlignLeft);

    m_taskTable = new QTableWidget();
    m_taskTable->setColumnCount(7);
    m_taskTable->setHorizontalHeaderLabels({"ID", "任务标题", "量表", "状态", "发布时间", "已提交", "操作"});
    m_taskTable->horizontalHeader()->setStretchLastSection(true);
    m_taskTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_taskTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_taskTable->setStyleSheet(StyleHelper::tableStyle());
    taskLayout->addWidget(m_taskTable);

    m_tabWidget->addTab(m_myTasksTab, "📊 我的任务");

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
        });
    loadAppointments();
    loadMyTasks();
}

void CounselorPage::loadAppointments() {
    QJsonObject payload;
    payload["role"] = "counselor";
    TcpClient::instance().send(
        Message(Protocol::MessageType::GET_APPOINTMENTS_REQUEST, 0, payload),
        [this](const Message& response) {
            onAppointmentResponse(response);
        });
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
                QMessageBox::information(this, "成功", "预约已确认！");
                loadAppointments();
            }
        });
}

void CounselorPage::onCancelAppointment(qint64 appointmentId) {
    QJsonObject payload;
    payload["appointmentId"] = appointmentId;
    payload["action"]         = "cancel";
    TcpClient::instance().send(
        Message(Protocol::MessageType::UPDATE_APPOINTMENT_REQUEST, 0, payload),
        [this](const Message& response) {
            if (response.payload()["code"].toInt() == 0) {
                QMessageBox::information(this, "成功", "预约已取消！");
                loadAppointments();
            }
        });
}

void CounselorPage::onPublishTask() {
    QString title = m_taskTitleEdit->text().trimmed();
    if (title.isEmpty()) {
        QMessageBox::warning(this, "提示", "请输入任务标题！");
        return;
    }
    if (m_scaleCombo->count() == 0) {
        QMessageBox::warning(this, "提示", "请先选择量表！");
        return;
    }

    QJsonObject payload;
    payload["scaleId"]      = m_scaleCombo->currentData().toInt();
    payload["title"]        = title;
    payload["description"]  = m_taskDescEdit->toPlainText().trimmed();
    QJsonArray targetIds;
    if (m_targetCombo->currentData().toString() == "specific") {
        for (qint64 id : m_selectedUserIds) {
            targetIds.append(id);
        }
    }
    payload["targetUserIds"] = targetIds;
    payload["dueDate"]      = m_dueDateEdit->dateTime().toString(Qt::ISODate);

    TcpClient::instance().send(
        Message(Protocol::MessageType::PUBLISH_TASK_REQUEST, 0, payload),
        [this](const Message& response) {
            onPublishTaskResponse(response);
        });
}

void CounselorPage::onRefreshTasks() {
    loadMyTasks();
}

void CounselorPage::loadMyTasks() {
    QJsonObject payload;
    TcpClient::instance().send(
        Message(Protocol::MessageType::GET_MY_TASKS_REQUEST, 0, payload),
        [this](const Message& response) {
            onMyTasksResponse(response);
        });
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
        btnLayout->setContentsMargins(6, 6, 6, 6);
        auto* confirmBtn = new QPushButton("确认");
        confirmBtn->setStyleSheet(StyleHelper::secondaryButtonStyle());
        auto* cancelBtn = new QPushButton("取消");
        cancelBtn->setStyleSheet(StyleHelper::secondaryButtonStyle());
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

void CounselorPage::onPublishTaskResponse(const Message& msg) {
    if (msg.payload()["code"].toInt() != 0) {
        QMessageBox::warning(this, "发布失败", msg.payload()["message"].toString());
        return;
    }
    QMessageBox::information(this, "成功", "任务已提交，等待管理员审核！");
    m_taskTitleEdit->clear();
    m_taskDescEdit->clear();
    loadMyTasks();
}

void CounselorPage::onMyTasksResponse(const Message& msg) {
    if (msg.payload()["code"].toInt() != 0) {
        QMessageBox::warning(this, "错误", msg.payload()["message"].toString());
        return;
    }
    QJsonArray tasks = msg.payload()["data"].toObject()["tasks"].toArray();
    m_taskTable->setRowCount(tasks.size());
    for (int i = 0; i < tasks.size(); ++i) {
        QJsonObject t = tasks[i].toObject();
        qint64 taskId = t["id"].toVariant().toLongLong();

        m_taskTable->setItem(i, 0, new QTableWidgetItem(QString::number(taskId)));
        m_taskTable->setItem(i, 1, new QTableWidgetItem(t["title"].toString()));
        m_taskTable->setItem(i, 2, new QTableWidgetItem(t["scaleName"].toString()));

        QString status = t["status"].toString();
        QTableWidgetItem* statusItem = new QTableWidgetItem();
        if (status == "pending") {
            statusItem->setText("待审核");
            statusItem->setBackground(QColor(255, 230, 200));
        } else if (status == "active") {
            statusItem->setText("已发布");
            statusItem->setBackground(QColor(200, 255, 200));
        } else {
            statusItem->setText("已关闭");
            statusItem->setBackground(QColor(230, 230, 230));
        }
        m_taskTable->setItem(i, 3, statusItem);

        m_taskTable->setItem(i, 4, new QTableWidgetItem(t["createdAt"].toString()));
        m_taskTable->setItem(i, 5, new QTableWidgetItem(QString::number(t["submitCount"].toInt())));

        // 详情按钮
        auto* btnWidget = new QWidget();
        auto* btnLayout = new QHBoxLayout(btnWidget);
        btnLayout->setContentsMargins(6, 6, 6, 6);
        auto* detailBtn = new QPushButton("📊 详情");
        detailBtn->setStyleSheet(StyleHelper::primaryButtonStyle());
        btnLayout->addWidget(detailBtn);
        m_taskTable->setCellWidget(i, 6, btnWidget);

        connect(detailBtn, &QPushButton::clicked, this, [this, taskId]() {
            onViewTaskDetail(taskId);
        });
    }
}

void CounselorPage::onViewTaskDetail(qint64 taskId) {
    TaskDetailDialog* dialog = new TaskDetailDialog(taskId, this);
    dialog->exec();
}

void CounselorPage::onTargetChanged(int index) {
    if (m_targetCombo->itemData(index).toString() == "specific") {
        showUserPicker();
    } else {
        m_selectedUserIds.clear();
    }
}

void CounselorPage::showUserPicker() {
    auto* dialog = new QDialog(this);
    dialog->setWindowTitle("选择目标用户");
    dialog->resize(400, 450);
    auto* layout = new QVBoxLayout(dialog);

    auto* label = new QLabel("请选择要发布任务的目标用户：");
    label->setStyleSheet("font-size: 13px; color: #555;");
    layout->addWidget(label);

    auto* listWidget = new QListWidget();
    listWidget->setStyleSheet(
        "QListWidget { border: 1px solid #ddd; border-radius: 4px; }"
        "QListWidget::item { padding: 8px; }"
    );
    layout->addWidget(listWidget);

    // Load users via GET_CONTACTS_REQUEST
    bool loaded = false;
    QList<QPair<qint64, QString>> users; // (id, name)
    TcpClient::instance().send(
        Message(Protocol::MessageType::GET_CONTACTS_REQUEST, 0, QJsonObject{}),
        [&users, &loaded](const Message& response) {
            QJsonObject resp = response.payload();
            if (resp["code"].toInt() == 0) {
                QJsonArray contacts = resp["data"].toObject()["contacts"].toArray();
                for (const auto& c : contacts) {
                    QJsonObject obj = c.toObject();
                    users.append({obj["userId"].toInteger(), obj["nickname"].toString()});
                }
            }
            loaded = true;
        }
    );

    // Wait for response (blocking event loop for modal dialog)
    QEventLoop loop;
    QTimer::singleShot(3000, &loop, &QEventLoop::quit);
    while (!loaded) {
        QApplication::processEvents();
    }

    // Fallback: if no contacts, try listing users via manage
    if (users.isEmpty()) {
        TcpClient::instance().send(
            Message(Protocol::MessageType::MANAGE_USER_REQUEST, 0,
                    QJsonObject{{"action", "list"}}),
            [&users](const Message& response) {
                QJsonObject resp = response.payload();
                if (resp["code"].toInt() == 0) {
                    QJsonArray uList = resp["data"].toObject()["users"].toArray();
                    for (const auto& u : uList) {
                        QJsonObject obj = u.toObject();
                        if (obj["role"].toString() == "user") {
                            users.append({obj["userId"].toInteger(),
                                          obj["nickname"].toString()});
                        }
                    }
                }
            }
        );
        QTimer::singleShot(3000, &loop, &QEventLoop::quit);
        loaded = false;
        while (!loaded) {
            QApplication::processEvents();
        }
    }

    for (const auto& user : users) {
        auto* item = new QListWidgetItem(
            QString("%1 (ID:%2)").arg(user.second).arg(user.first));
        item->setCheckState(m_selectedUserIds.contains(user.first)
                                ? Qt::Checked : Qt::Unchecked);
        item->setData(Qt::UserRole, user.first);
        listWidget->addItem(item);
    }

    if (users.isEmpty()) {
        listWidget->addItem("（未找到可用用户，请检查网络连接）");
    }

    auto* buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    layout->addWidget(buttonBox);

    connect(buttonBox, &QDialogButtonBox::accepted, dialog, [this, dialog, listWidget]() {
        m_selectedUserIds.clear();
        for (int i = 0; i < listWidget->count(); ++i) {
            auto* item = listWidget->item(i);
            if (item->checkState() == Qt::Checked && item->data(Qt::UserRole).isValid()) {
                m_selectedUserIds.append(item->data(Qt::UserRole).toLongLong());
            }
        }
        dialog->accept();
    });
    connect(buttonBox, &QDialogButtonBox::rejected, dialog, &QDialog::reject);

    dialog->exec();
    dialog->deleteLater();
}
