#include "ui/scale_manager_dialog.h"
#include "network/tcp_client.h"
#include "protocol.h"
#include <QJsonArray>
#include <QJsonObject>
#include <QMessageBox>
#include <QHeaderView>
#include <QFileDialog>

ScaleManagerDialog::ScaleManagerDialog(QWidget* parent) : QDialog(parent) {
    setWindowTitle("量表管理");
    resize(800, 600);
    setupUi();
    loadScales();
}

void ScaleManagerDialog::setupUi() {
    auto* mainLayout = new QVBoxLayout(this);

    // 标题
    auto* titleLabel = new QLabel("量表管理");
    titleLabel->setStyleSheet("font-size: 18px; font-weight: bold; color: #1a237e; padding: 10px 0;");
    mainLayout->addWidget(titleLabel);

    // 表格
    m_scaleTable = new QTableWidget();
    m_scaleTable->setColumnCount(5);
    m_scaleTable->setHorizontalHeaderLabels({"ID", "量表名称", "描述", "题数", "操作"});
    m_scaleTable->horizontalHeader()->setStretchLastSection(true);
    m_scaleTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_scaleTable->setAlternatingRowColors(true);
    m_scaleTable->setStyleSheet(
        "QTableWidget { gridline-color: #e0e0e0; } "
        "QHeaderView::section { background-color: #f5f5f5; padding: 8px; border: 1px solid #e0e0e0; } "
        "QTableWidget::item { padding: 8px; }"
    );
    mainLayout->addWidget(m_scaleTable);

    // 按钮区域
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
                        self->m_scaleTable->setItem(i, 0, new QTableWidgetItem(QString::number(scale["id"].toInt())));
                        self->m_scaleTable->setItem(i, 1, new QTableWidgetItem(scale["name"].toString()));
                        self->m_scaleTable->setItem(i, 2, new QTableWidgetItem(scale["description"].toString()));
                        
                        QJsonArray questions = scale["questions"].toArray();
                        self->m_scaleTable->setItem(i, 3, new QTableWidgetItem(QString::number(questions.size())));
                    }
                } else {
                    QMessageBox::warning(self, "加载失败", resp["message"].toString());
                }
            }, Qt::QueuedConnection);
        }
    );
}

void ScaleManagerDialog::onAddScale() {
    QMessageBox::information(this, "提示", "添加量表功能开发中...");
}

void ScaleManagerDialog::onEditScale() {
    QMessageBox::information(this, "提示", "编辑量表功能开发中...");
}

void ScaleManagerDialog::onDeleteScale() {
    int row = m_scaleTable->currentRow();
    if (row < 0) {
        QMessageBox::warning(this, "提示", "请先选择要删除的量表");
        return;
    }
    
    auto ret = QMessageBox::question(this, "确认删除", "确定要删除该量表吗？", QMessageBox::Yes | QMessageBox::No);
    if (ret == QMessageBox::Yes) {
        QMessageBox::information(this, "提示", "删除量表功能开发中...");
    }
}

void ScaleManagerDialog::onImportScale() {
    QString fileName = QFileDialog::getOpenFileName(this, "导入量表", "", "JSON Files (*.json);;All Files (*)");
    if (!fileName.isEmpty()) {
        QMessageBox::information(this, "提示", "导入量表功能开发中...\n选择的文件：" + fileName);
    }
}

void ScaleManagerDialog::onRefresh() {
    loadScales();
}
