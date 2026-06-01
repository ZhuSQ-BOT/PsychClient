#include "ui/scale_manager_dialog.h"
#include "ui/scale_editor_dialog.h"
#include "network/tcp_client.h"
#include "protocol.h"
#include <QJsonArray>
#include <QJsonObject>
#include <QJsonDocument>
#include <QMessageBox>
#include <QHeaderView>
#include <QFileDialog>
#include <QFile>

ScaleManagerDialog::ScaleManagerDialog(QWidget* parent) : QDialog(parent) {
    setWindowTitle("量表管理");
    resize(800, 600);
    setupUi();
    loadScales();
}

void ScaleManagerDialog::setupUi() {
    auto* mainLayout = new QVBoxLayout(this);

    auto* titleLabel = new QLabel("量表管理");
    titleLabel->setStyleSheet("font-size: 18px; font-weight: bold; color: #1a237e; padding: 10px 0;");
    mainLayout->addWidget(titleLabel);

    m_scaleTable = new QTableWidget();
    m_scaleTable->setColumnCount(6);
    m_scaleTable->setHorizontalHeaderLabels({"ID", "量表名称", "分类", "描述", "题数", "状态"});
    m_scaleTable->horizontalHeader()->setStretchLastSection(true);
    m_scaleTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_scaleTable->setAlternatingRowColors(true);
    m_scaleTable->setStyleSheet(
        "QTableWidget { gridline-color: #e0e0e0; } "
        "QHeaderView::section { background-color: #f5f5f5; padding: 8px; border: 1px solid #e0e0e0; } "
        "QTableWidget::item { padding: 8px; }"
    );
    mainLayout->addWidget(m_scaleTable);

    auto* btnLayout = new QHBoxLayout();
    m_addBtn = new QPushButton("添加量表");
    m_editBtn = new QPushButton("编辑量表");
    m_deleteBtn = new QPushButton("删除量表");
    m_importBtn = new QPushButton("导入量表");
    m_refreshBtn = new QPushButton("刷新");
    m_closeBtn = new QPushButton("关闭");

    QString btnStyle =
        "QPushButton { padding: 10px 20px; font-size: 14px; border-radius: 5px; }";

    m_addBtn->setStyleSheet(btnStyle + "QPushButton { background-color: #1a237e; color: white; } QPushButton:hover { background-color: #283593; }");
    m_importBtn->setStyleSheet(btnStyle + "QPushButton { background-color: #4caf50; color: white; } QPushButton:hover { background-color: #43a047; }");
    m_editBtn->setStyleSheet(btnStyle + "QPushButton { background-color: #ff9800; color: white; } QPushButton:hover { background-color: #fb8c00; }");
    m_deleteBtn->setStyleSheet(btnStyle + "QPushButton { background-color: #f44336; color: white; } QPushButton:hover { background-color: #e53935; }");
    m_refreshBtn->setStyleSheet(btnStyle + "QPushButton { background-color: #757575; color: white; } QPushButton:hover { background-color: #616161; }");
    m_closeBtn->setStyleSheet(btnStyle + "QPushButton { background-color: #9e9e9e; color: white; } QPushButton:hover { background-color: #757575; }");

    btnLayout->addWidget(m_addBtn);
    btnLayout->addWidget(m_editBtn);
    btnLayout->addWidget(m_deleteBtn);
    btnLayout->addStretch();
    btnLayout->addWidget(m_importBtn);
    btnLayout->addWidget(m_refreshBtn);
    btnLayout->addWidget(m_closeBtn);
    mainLayout->addLayout(btnLayout);

    connect(m_addBtn, &QPushButton::clicked, this, &ScaleManagerDialog::onAddScale);
    connect(m_editBtn, &QPushButton::clicked, this, &ScaleManagerDialog::onEditScale);
    connect(m_deleteBtn, &QPushButton::clicked, this, &ScaleManagerDialog::onDeleteScale);
    connect(m_importBtn, &QPushButton::clicked, this, &ScaleManagerDialog::onImportScale);
    connect(m_refreshBtn, &QPushButton::clicked, this, &ScaleManagerDialog::onRefresh);
    connect(m_closeBtn, &QPushButton::clicked, this, &QDialog::accept);
}

void ScaleManagerDialog::loadScales() {
    QJsonObject payload;
    auto* self = this;

    TcpClient::instance().send(
        Message(Protocol::MessageType::GET_SCALES_REQUEST, 0, payload),
        [self](const Message& response) {
            QMetaObject::invokeMethod(self, [self, response]() {
                QJsonObject resp = response.payload();
                if (resp["code"].toInt() == 0) {
                    QJsonObject data = resp["data"].toObject();
                    QJsonArray scales = data["scales"].toArray();

                    self->m_scaleTable->setRowCount(scales.size());
                    for (int i = 0; i < scales.size(); ++i) {
                        QJsonObject scale = scales[i].toObject();
                        self->m_scaleTable->setItem(i, 0,
                            new QTableWidgetItem(QString::number(scale["id"].toInt())));
                        self->m_scaleTable->setItem(i, 1,
                            new QTableWidgetItem(scale["name"].toString()));
                        self->m_scaleTable->setItem(i, 2,
                            new QTableWidgetItem(scale["category"].toString()));
                        self->m_scaleTable->setItem(i, 3,
                            new QTableWidgetItem(scale["description"].toString()));

                        int totalQ = scale["totalQuestions"].toInt();
                        self->m_scaleTable->setItem(i, 4,
                            new QTableWidgetItem(QString::number(totalQ)));

                        bool active = scale.value("isActive").toBool(true);
                        auto* statusItem = new QTableWidgetItem(active ? "启用" : "禁用");
                        if (!active) statusItem->setForeground(Qt::gray);
                        self->m_scaleTable->setItem(i, 5, statusItem);
                    }
                } else {
                    QMessageBox::warning(self, "加载失败", resp["message"].toString());
                }
            }, Qt::QueuedConnection);
        }
    );
}

void ScaleManagerDialog::onAddScale() {
    ScaleEditorDialog editor(this);
    if (editor.exec() == QDialog::Accepted) {
        QJsonObject data = editor.scaleData();
        QJsonObject payload;
        payload["name"] = data["name"].toString();
        payload["description"] = data["description"].toString();
        payload["category"] = data["category"].toString();
        payload["scoringMethod"] = data["scoringMethod"].toString();
        payload["totalQuestions"] = data["totalQuestions"].toInt();
        payload["questions"] = data["questions"].toArray();

        TcpClient::instance().send(
            Message(Protocol::MessageType::IMPORT_SCALE_REQUEST, 0, payload),
            [this](const Message& response) {
                QJsonObject resp = response.payload();
                if (resp["code"].toInt() == 0) {
                    QMessageBox::information(this, "成功", "量表创建成功！");
                    loadScales();
                } else {
                    QMessageBox::warning(this, "创建失败", resp["message"].toString());
                }
            }
        );
    }
}

void ScaleManagerDialog::onEditScale() {
    int row = m_scaleTable->currentRow();
    if (row < 0) {
        QMessageBox::warning(this, "提示", "请先选择要编辑的量表");
        return;
    }

    int scaleId = m_scaleTable->item(row, 0)->text().toInt();

    // Load full scale detail including questions
    QJsonObject payload;
    payload["scaleId"] = scaleId;

    auto* self = this;
    TcpClient::instance().send(
        Message(Protocol::MessageType::GET_SCALE_DETAIL_REQUEST, 0, payload),
        [self, scaleId](const Message& response) {
            QJsonObject resp = response.payload();
            if (resp["code"].toInt() != 0) {
                QMessageBox::warning(self, "错误", "加载量表详情失败");
                return;
            }

            QJsonObject data = resp["data"].toObject();
            QJsonObject scaleData;
            scaleData["name"] = data["name"].toString();
            scaleData["description"] = data["description"].toString();
            scaleData["category"] = data["category"].toString();
            scaleData["scoringMethod"] = data["scoringMethod"].toString();
            scaleData["questions"] = data["questions"].toArray();

            ScaleEditorDialog editor(self);
            editor.setScaleData(scaleData);
            if (editor.exec() == QDialog::Accepted) {
                QJsonObject updated = editor.scaleData();

                // Update scale metadata
                QJsonObject updatePayload;
                updatePayload["scaleId"] = scaleId;
                updatePayload["name"] = updated["name"];
                updatePayload["description"] = updated["description"];
                updatePayload["category"] = updated["category"];
                updatePayload["scoringMethod"] = updated["scoringMethod"];

                TcpClient::instance().send(
                    Message(Protocol::MessageType::UPDATE_SCALE_REQUEST, 0, updatePayload),
                    [](const Message&) {});

                QMessageBox::information(self, "成功", "量表更新成功！");
                self->loadScales();
            }
        }
    );
}

void ScaleManagerDialog::onDeleteScale() {
    int row = m_scaleTable->currentRow();
    if (row < 0) {
        QMessageBox::warning(this, "提示", "请先选择要删除的量表");
        return;
    }

    int scaleId = m_scaleTable->item(row, 0)->text().toInt();
    QString scaleName = m_scaleTable->item(row, 1)->text();

    auto ret = QMessageBox::question(this, "确认删除",
        QString("确定要删除量表 \"%1\" 吗？\n此操作将停用量表，已有测评记录不受影响。").arg(scaleName),
        QMessageBox::Yes | QMessageBox::No);

    if (ret != QMessageBox::Yes) return;

    QJsonObject payload;
    payload["scaleId"] = scaleId;

    TcpClient::instance().send(
        Message(Protocol::MessageType::DELETE_SCALE_REQUEST, 0, payload),
        [this](const Message& response) {
            QJsonObject resp = response.payload();
            if (resp["code"].toInt() == 0) {
                loadScales();
            } else {
                QMessageBox::warning(this, "删除失败", resp["message"].toString());
            }
        }
    );
}

void ScaleManagerDialog::onImportScale() {
    QString fileName = QFileDialog::getOpenFileName(this, "导入量表", "", "JSON Files (*.json);;All Files (*)");
    if (fileName.isEmpty()) return;

    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(this, "导入失败", "无法打开文件: " + file.errorString());
        return;
    }

    QJsonParseError parseError;
    QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseError);
    file.close();

    if (parseError.error != QJsonParseError::NoError) {
        QMessageBox::warning(this, "导入失败", "JSON 解析错误: " + parseError.errorString());
        return;
    }

    QJsonObject root = doc.object();
    QString name = root["name"].toString();
    QJsonArray questions = root["questions"].toArray();

    if (name.isEmpty() || questions.isEmpty()) {
        QMessageBox::warning(this, "导入失败", "JSON 格式错误：需要 name 和 questions 字段");
        return;
    }

    QJsonObject payload;
    payload["name"] = name;
    payload["description"] = root["description"].toString();
    payload["category"] = root["category"].toString();
    payload["scoringMethod"] = root["scoringMethod"].toString();
    payload["questions"] = questions;

    TcpClient::instance().send(
        Message(Protocol::MessageType::IMPORT_SCALE_REQUEST, 0, payload),
        [this](const Message& response) {
            QJsonObject resp = response.payload();
            if (resp["code"].toInt() == 0) {
                QJsonObject data = resp["data"].toObject();
                QMessageBox::information(this, "导入成功",
                    QString("量表导入成功！\n量表ID: %1\n题目数: %2")
                        .arg(data["scaleId"].toInt())
                        .arg(data["questionsCount"].toInt()));
                loadScales();
            } else {
                QMessageBox::warning(this, "导入失败", resp["message"].toString());
            }
        }
    );
}

void ScaleManagerDialog::onRefresh() {
    loadScales();
}
