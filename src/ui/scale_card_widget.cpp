#include "ui/scale_card_widget.h"
#include "utils/style_helper.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QJsonObject>
#include <QJsonArray>

ScaleCardWidget::ScaleCardWidget(const QJsonObject& scaleData, QWidget* parent) 
    : QWidget(parent) {
    setupUi(scaleData);
}

void ScaleCardWidget::setupUi(const QJsonObject& scaleData) {
    int scaleId = scaleData["id"].toInt();
    QString title = scaleData["title"].toString();
    QString description = scaleData["description"].toString();
    QString category = scaleData["category"].toString("情绪类");
    int questionCount = scaleData["question_count"].toInt();
    int estimatedTime = scaleData["estimated_time"].toInt();
    
    // Card style
    setFixedSize(280, 200);
    setStyleSheet(
        "ScaleCardWidget {"
        "  background: white;"
        "  border-radius: 12px;"
        "  border: 1px solid #E8E8E8;"
        "}"
        "ScaleCardWidget:hover {"
        "  border: 2px solid #4A90D9;"
        "  box-shadow: 0 4px 12px rgba(74, 144, 217, 0.2);"
        "}"
    );
    
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(16, 16, 16, 16);
    mainLayout->setSpacing(12);
    
    // Category badge
    auto* categoryBadge = new QLabel(getCategoryIcon(category) + " " + category);
    categoryBadge->setStyleSheet(QString(
        "QLabel {"
        "  background: %1;"
        "  color: white;"
        "  border-radius: 4px;"
        "  padding: 4px 8px;"
        "  font-size: 12px;"
        "  font-weight: bold;"
        "}"
    ).arg(getCategoryColor(category)));
    categoryBadge->setAlignment(Qt::AlignLeft);
    mainLayout->addWidget(categoryBadge);
    
    // Title
    auto* titleLabel = new QLabel(title);
    titleLabel->setStyleSheet(
        "QLabel {"
        "  font-size: 16px;"
        "  font-weight: bold;"
        "  color: #1a237e;"
        "  margin-top: 8px;"
        "}"
    );
    titleLabel->setWordWrap(true);
    mainLayout->addWidget(titleLabel);
    
    // Description
    auto* descLabel = new QLabel(description);
    descLabel->setStyleSheet(
        "QLabel {"
        "  font-size: 12px;"
        "  color: #666;"
        "}"
    );
    descLabel->setWordWrap(true);
    descLabel->setMaximumHeight(40);
    mainLayout->addWidget(descLabel);
    
    mainLayout->addStretch();
    
    // Info row
    auto* infoLayout = new QHBoxLayout;
    infoLayout->setSpacing(8);
    
    auto* questionLabel = new QLabel(QString("📝 %1题").arg(questionCount));
    questionLabel->setStyleSheet("QLabel { font-size: 12px; color: #999; }");
    infoLayout->addWidget(questionLabel);
    
    infoLayout->addStretch();
    
    auto* timeLabel = new QLabel(QString("⏱️ %1分钟").arg(estimatedTime));
    timeLabel->setStyleSheet("QLabel { font-size: 12px; color: #999; }");
    infoLayout->addWidget(timeLabel);
    
    mainLayout->addLayout(infoLayout);
    
    // Start button
    auto* startBtn = new QPushButton("开始测评");
    startBtn->setStyleSheet(
        "QPushButton {"
        "  background: #4A90D9;"
        "  color: white;"
        "  border: none;"
        "  border-radius: 6px;"
        "  padding: 8px 16px;"
        "  font-size: 14px;"
        "  font-weight: bold;"
        "}"
        "QPushButton:hover { background: #357ABD; }"
    );
    connect(startBtn, &QPushButton::clicked, [this, scaleId]() {
        emit scaleSelected(scaleId);
    });
    mainLayout->addWidget(startBtn);
}

QString ScaleCardWidget::getCategoryIcon(const QString& category) {
    QMap<QString, QString> icons = {
        {"情绪类", "😊"},
        {"人格类", "🧠"},
        {"压力与应对类", "⚡"},
        {"自尊与自我概念类", "💪"},
        {"睡眠与生理类", "😴"},
        {"创伤与应激类", "🛡️"},
        {"社会关系类", "👥"},
        {"成瘾类", "⚠️"},
        {"进食与身体意象类", "🍽️"}
    };
    return icons.value(category, "📊");
}

QString ScaleCardWidget::getCategoryColor(const QString& category) {
    QMap<QString, QString> colors = {
        {"情绪类", "#4A90D9"},
        {"人格类", "#9C27B0"},
        {"压力与应对类", "#FF9800"},
        {"自尊与自我概念类", "#4CAF50"},
        {"睡眠与生理类", "#607D8B"},
        {"创伤与应激类", "#F44336"},
        {"社会关系类", "##00BCD4"},
        {"成瘾类", "#FF5722"},
        {"进食与身体意象类", "#8BC34A"}
    };
    return colors.value(category, "#4A90D9");
}
