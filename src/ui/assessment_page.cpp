#include "ui/assessment_page.h"
#include "ui/scale_manager_dialog.h"
#include "network/tcp_client.h"
#include "utils/style_helper.h"
#include <QHBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QJsonArray>
#include <QJsonObject>
#include <QDateTime>
#include <QGraphicsDropShadowEffect>
#include <QtCharts/QChart>
#include <QtCharts/QBarSeries>
#include <QtCharts/QBarSet>
#include <QtCharts/QBarCategoryAxis>
#include <QtCharts/QValueAxis>

AssessmentPage::AssessmentPage(QWidget* parent) : QWidget(parent),
    m_scaleSelectionWidget(nullptr),
    m_scaleSelectionLayout(nullptr),
    m_categoryTabWidget(nullptr),
    m_categoryTabLayout(nullptr),
    m_currentCategory("") {
    setupUi();
    m_answers.clear();
    m_currentIndex = 0;
    m_selectedAnswer = -1;
    m_completed = false;
    m_currentScaleId = 0;
    m_startedAt = 0;
}

void AssessmentPage::loadData() {
    // Hide scale manager button for regular users
    QString role = TcpClient::instance().currentRole();
    m_toolBtn->setVisible(role == "admin" || role == "counselor");

    if (!TcpClient::instance().isConnected()) {
        m_titleLabel->setText("未连接到服务器");
        return;
    }

    QJsonObject payload;
    auto* self = this;

    qDebug() << "[AssessmentPage] Sending GET_SCALES_REQUEST...";

    TcpClient::instance().send(
        Message(Protocol::MessageType::GET_SCALES_REQUEST, 0, payload),
        [self](const Message& response) {
            qDebug() << "[AssessmentPage] Received response!";
            
            QMetaObject::invokeMethod(self, [self, response]() {
QJsonObject resp = response.payload();
                qDebug() << "[AssessmentPage] Response code:" << resp["code"].toInt();
                
                if (resp["code"].toInt() == 0) {
                    QJsonObject data = resp["data"].toObject();
                    QJsonArray scales = data["scales"].toArray();
                    
                    qDebug() << "[AssessmentPage] Got" << scales.size() << "scales from server";

                    if (!scales.isEmpty()) {
                        self->m_availableScales = scales;
                        self->showScaleSelection(scales);
                        qDebug() << "[AssessmentPage] Scales displayed";
                    } else {
                        self->m_titleLabel->setText("暂无量表数据");
                        qDebug() << "[AssessmentPage] No scales to display";
                    }
                } else {
                    self->m_titleLabel->setText("加载失败: " + resp["message"].toString());
                    qDebug() << "[AssessmentPage] Error:" << resp["message"].toString();
                }
            }, Qt::QueuedConnection);
        }
    );
}

void AssessmentPage::showScaleSelection(const QJsonArray& scales) {
    m_questionLabel->setVisible(false);
    m_optionsContainer->setVisible(false);
    m_nextButton->setVisible(false);
    m_cancelButton->setVisible(false);
    m_progressLabel->setVisible(false);
    m_resultWidget->setVisible(false);
    m_progressBar->setVisible(false);

    // ===== 分类标签栏 =====
    if (!m_categoryTabWidget) {
        m_categoryTabWidget = new QWidget(this);
        m_categoryTabLayout = new QHBoxLayout(m_categoryTabWidget);
        m_categoryTabLayout->setContentsMargins(0, 0, 0, 20);
        m_categoryTabLayout->setSpacing(12);

        auto* mainLayout = qobject_cast<QVBoxLayout*>(layout());
        if (mainLayout) {
            mainLayout->insertWidget(1, m_categoryTabWidget);
        }
    }
    updateCategoryTabs();
    m_categoryTabWidget->setVisible(true);
    // ===== 分类标签栏结束 =====

    // ===== 量表选择网格区域 =====
    if (!m_scaleSelectionWidget) {
        m_scaleSelectionWidget = new QWidget(this);
        auto* outerLayout = new QVBoxLayout(m_scaleSelectionWidget);
        outerLayout->setContentsMargins(0, 0, 0, 0);
        outerLayout->setSpacing(0);

        auto* mainLayout = qobject_cast<QVBoxLayout*>(layout());
        if (mainLayout) {
            mainLayout->insertWidget(2, m_scaleSelectionWidget);
        }

        // 创建滚动区域
        m_scaleCardsScrollArea = new QScrollArea();
        m_scaleCardsScrollArea->setWidgetResizable(true);
        m_scaleCardsScrollArea->setFrameShape(QFrame::NoFrame);
        m_scaleCardsScrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        m_scaleCardsScrollArea->setStyleSheet(
            "QScrollArea { border: none; background: transparent; }"
            "QScrollBar:vertical { width: 6px; background: #F0ECF8; border-radius: 3px; }"
            "QScrollBar::handle:vertical { background: #C8B8E0; border-radius: 3px; min-height: 30px; }"
            "QScrollBar::handle:vertical:hover { background: #9B8BBE; }"
            "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0px; }"
        );

        // 网格容器
        m_scaleCardsContainer = new QWidget();
        m_scaleCardsLayout = new QGridLayout(m_scaleCardsContainer);
        m_scaleCardsLayout->setContentsMargins(0, 0, 0, 0);
        m_scaleCardsLayout->setSpacing(16);
        m_scaleCardsLayout->setColumnStretch(0, 1);
        m_scaleCardsLayout->setColumnStretch(1, 1);

        m_scaleCardsScrollArea->setWidget(m_scaleCardsContainer);
        outerLayout->addWidget(m_scaleCardsScrollArea);
    }

    // 清空旧卡片
    if (m_scaleCardsLayout) {
        QLayoutItem* child;
        while ((child = m_scaleCardsLayout->takeAt(0)) != nullptr) {
            if (child->widget()) delete child->widget();
            delete child;
        }
    }

    // 旧分类映射到4个功能类型（兼容历史数据）
    QMap<QString, QString> legacyCategoryMap;
    legacyCategoryMap["personality"] = "人格测量";
    legacyCategoryMap["stress"] = "症状筛查";
    legacyCategoryMap["情绪"] = "症状筛查";
    legacyCategoryMap["人格"] = "人格测量";
    legacyCategoryMap["压力"] = "症状筛查";

    // 按功能类型筛选
    QString currentCategory = m_currentCategory.isEmpty() ? "全部" : m_currentCategory;
    QJsonArray filteredScales;

    if (currentCategory == "全部" || currentCategory.isEmpty()) {
        filteredScales = scales;
    } else {
        for (const auto& scaleValue : scales) {
            QJsonObject scale = scaleValue.toObject();
            QString rawCat = scale["category"].toString("症状筛查");
            QString mappedCat = legacyCategoryMap.value(rawCat, rawCat);
            // 不在4个分类中的，默认归为"症状筛查"
            QStringList validCats = {"症状筛查", "诊断辅助", "人格测量", "发展评估", "职业测评"};
            if (!validCats.contains(mappedCat)) mappedCat = "症状筛查";
            if (mappedCat == currentCategory) {
                filteredScales.append(scale);
            }
        }
    }

    // 分类颜色映射（功能类型）
    QMap<QString, QString> categoryColors;
    categoryColors["症状筛查"] = "#E3F2FD";
    categoryColors["诊断辅助"] = "#F3E5F5";
    categoryColors["人格测量"] = "#E8F5E9";
    categoryColors["发展评估"] = "#FFF3E0";
    categoryColors["职业测评"] = "#FCE4EC";

    QMap<QString, QString> categoryTextColors;
    categoryTextColors["症状筛查"] = "#1565C0";
    categoryTextColors["诊断辅助"] = "#6A1B9A";
    categoryTextColors["人格测量"] = "#2E7D32";
    categoryTextColors["发展评估"] = "#E65100";
    categoryTextColors["职业测评"] = "#C2185B";

    QMap<QString, QString> categoryIcons;
    categoryIcons["症状筛查"] = "🔍";
    categoryIcons["诊断辅助"] = "🩺";
    categoryIcons["人格测量"] = "🧩";
    categoryIcons["发展评估"] = "📈";
    categoryIcons["职业测评"] = "💼";

    // 创建网格卡片
    int row = 0, col = 0;
    for (int i = 0; i < filteredScales.size(); ++i) {
        QJsonObject scale = filteredScales[i].toObject();
        int scaleId = scale["id"].toInt();
        QString rawCategory = scale["category"].toString("症状筛查");
        // 旧分类映射
        QString category = legacyCategoryMap.value(rawCategory, rawCategory);
        // 如果映射后还是不在4个分类中，默认归为"症状筛查"
        if (!categoryColors.contains(category)) {
            category = "症状筛查";
        }
        QString bgColor = categoryColors.value(category, "#E3F2FD");
        QString textColor = categoryTextColors.value(category, "#1565C0");
        QString icon = categoryIcons.value(category, "🔍");

        auto* cardWidget = new QWidget();
        cardWidget->setCursor(Qt::PointingHandCursor);
        cardWidget->setProperty("scaleId", scaleId);
        cardWidget->setStyleSheet(QString(
            "QWidget {"
            "  background: %1;"
            "  border: none;"
            "  border-radius: 16px;"
            "}"
            "QWidget:hover {"
            "  background: %2;"
            "}"
        ).arg(bgColor, bgColor));
        cardWidget->installEventFilter(this);
        cardWidget->setMinimumHeight(140);

        // 添加阴影效果
        auto* shadowEffect = new QGraphicsDropShadowEffect(cardWidget);
        shadowEffect->setBlurRadius(20);
        shadowEffect->setColor(QColor(0, 0, 0, 25));
        shadowEffect->setOffset(0, 4);
        cardWidget->setGraphicsEffect(shadowEffect);

        auto* cardLayout = new QVBoxLayout(cardWidget);
        cardLayout->setContentsMargins(20, 18, 20, 18);
        cardLayout->setSpacing(8);

        // 顶部行：图标 + 分类标签
        auto* topLayout = new QHBoxLayout();
        topLayout->setSpacing(8);

        auto* iconLabel = new QLabel(icon);
        iconLabel->setStyleSheet("font-size: 28px;");
        topLayout->addWidget(iconLabel);

        topLayout->addStretch();

        auto* catTag = new QLabel(category);
        catTag->setStyleSheet(QString(
            "font-size: 11px; font-weight: 600; color: %1;"
            "background: rgba(255,255,255,0.85);"
            "padding: 4px 12px; border-radius: 10px;"
        ).arg(textColor));
        topLayout->addWidget(catTag);

        cardLayout->addLayout(topLayout);

        // 标题
        auto* nameLabel = new QLabel(scale["name"].toString());
        nameLabel->setStyleSheet(QString(
            "font-size: 17px; font-weight: 700; color: %1;"
        ).arg(textColor));
        cardLayout->addWidget(nameLabel);

        // 描述
        QString desc = scale["description"].toString();
        QString shortDesc = desc.left(45);
        if (desc.length() > 45) shortDesc += "...";
        auto* descLabel = new QLabel(shortDesc);
        descLabel->setStyleSheet("font-size: 12px; color: #666; line-height: 1.4;");
        descLabel->setWordWrap(true);
        cardLayout->addWidget(descLabel);

        cardLayout->addStretch();

        // 底部行：题目数量
        auto* bottomLayout = new QHBoxLayout();
        auto* metaLabel = new QLabel(
            QString("%1 题  ·  %2 分钟")
            .arg(scale["questionCount"].toInt())
            .arg(scale["timeMinutes"].toInt())
        );
        metaLabel->setStyleSheet("font-size: 11px; color: #888;");
        bottomLayout->addWidget(metaLabel);
        bottomLayout->addStretch();
        cardLayout->addLayout(bottomLayout);

        m_scaleCardsLayout->addWidget(cardWidget, row, col);

        col++;
        if (col >= 2) {
            col = 0;
            row++;
        }
    }

    m_scaleSelectionWidget->setVisible(true);
    m_titleLabel->setText("心理测评");
}

void AssessmentPage::onCategoryTabClicked(const QString& category) {
    m_currentCategory = (category == "全部") ? "" : category;
    showScaleSelection(m_availableScales);
}

void AssessmentPage::updateCategoryTabs() {
    // 清空现有标签
    QLayoutItem* child;
    while ((child = m_categoryTabLayout->takeAt(0)) != nullptr) {
        delete child->widget();
        delete child;
    }

    // 固定显示5个功能类型分类 + 全部
    QStringList orderedCategories;
    orderedCategories << "全部"
                      << "症状筛查"
                      << "诊断辅助"
                      << "人格测量"
                      << "发展评估"
                      << "职业测评";

    for (const QString& category : orderedCategories) {
        auto* tabBtn = new QPushButton(category);
        tabBtn->setCheckable(true);
        bool isChecked = (m_currentCategory.isEmpty() && category == "全部") || m_currentCategory == category;
        tabBtn->setChecked(isChecked);
        tabBtn->setStyleSheet(
            "QPushButton {"
            "  background: #FFFFFF;"
            "  color: #7C6B9E;"
            "  border: 1.5px solid #E8E4F0;"
            "  border-radius: 22px;"
            "  padding: 9px 22px;"
            "  font-size: 13px;"
            "  font-weight: 500;"
            "}"
            "QPushButton:checked {"
            "  background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #7C6B9E, stop:1 #9B8BBE);"
            "  color: white;"
            "  border: 1.5px solid #7C6B9E;"
            "  font-weight: 600;"
            "}"
            "QPushButton:hover {"
            "  background: #F8F6FC;"
            "  border: 1.5px solid #B8A9D4;"
            "}"
            "QPushButton:checked:hover {"
            "  background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #6A5A8A, stop:1 #8A7AAE);"
            "  border: 1.5px solid #6A5A8A;"
            "}"
        );

        QString categoryCopy = category;
        connect(tabBtn, &QPushButton::clicked, this, [this, categoryCopy]() {
            onCategoryTabClicked(categoryCopy);
        });

        m_categoryTabLayout->addWidget(tabBtn);
    }

    m_categoryTabLayout->addStretch();
}

bool AssessmentPage::eventFilter(QObject* obj, QEvent* event) {
    if (event->type() == QEvent::MouseButtonRelease) {
        QWidget* w = qobject_cast<QWidget*>(obj);
        if (!w) return QWidget::eventFilter(obj, event);

        // Scale card click
        if (w->property("scaleId").isValid()) {
            int scaleId = w->property("scaleId").toInt();
            m_scaleSelectionWidget->setVisible(false);
            m_questionLabel->setVisible(true);
            m_optionsContainer->setVisible(true);
            m_nextButton->setVisible(true);
            m_cancelButton->setVisible(true);
            m_progressLabel->setVisible(true);
            loadScaleDetail(scaleId);
            return true;
        }

        // Option row click
        if (w->property("optionIndex").isValid()) {
            int idx = w->property("optionIndex").toInt();
            if (idx >= 0 && idx < m_optionRadioButtons.size()) {
                m_optionRadioButtons[idx]->setChecked(true);
                m_selectedAnswer = idx;
                m_nextButton->setEnabled(true);
                // Highlight selected
                for (int i = 0; i < m_optionButtons.size(); ++i) {
                    auto* prefix = m_optionButtons[i]->findChild<QLabel*>("prefixLabel");
                    auto* text = m_optionButtons[i]->findChild<QLabel*>("optionText");
                    if (i == idx) {
                        m_optionButtons[i]->setStyleSheet(
                            "QWidget#optionWidget {"
                            "    background: qlineargradient(x1:0, y1:0, x2:1, y2:0,"
                            "        stop:0 #7C6B9E, stop:1 #9B8BBE);"
                            "    border: 1.5px solid #7C6B9E;"
                            "    border-radius: 12px;"
                            "}"
                            "QWidget#optionWidget:hover {"
                            "    background: qlineargradient(x1:0, y1:0, x2:1, y2:0,"
                            "        stop:0 #6A5A8A, stop:1 #8A7AAE);"
                            "    border-color: #6A5A8A;"
                            "}"
                        );
                        if (prefix) {
                            prefix->setStyleSheet(
                                "font-size: 14px; font-weight: 600; color: #7C6B9E;"
                                "background: #FFFFFF;"
                                "border-radius: 8px;"
                            );
                        }
                        if (text) {
                            text->setStyleSheet("font-size: 14px; color: #FFFFFF; font-weight: 500;");
                        }
                    } else {
                        m_optionButtons[i]->setStyleSheet(
                            "QWidget#optionWidget {"
                            "    background: #FFFFFF;"
                            "    border: 1.5px solid #E8E4F0;"
                            "    border-radius: 12px;"
                            "}"
                            "QWidget#optionWidget:hover {"
                            "    background: #F8F6FC;"
                            "    border-color: #B8A9D4;"
                            "}"
                        );
                        if (prefix) {
                            prefix->setStyleSheet(
                                "font-size: 14px; font-weight: 600; color: #7C6B9E;"
                                "background: #F0ECF8;"
                                "border-radius: 8px;"
                            );
                        }
                        if (text) {
                            text->setStyleSheet("font-size: 14px; color: #4A3F6B; font-weight: 500;");
                        }
                    }
                }
                return true;
            }
        }
    }
    return QWidget::eventFilter(obj, event);
}

void AssessmentPage::loadScaleDetail(int scaleId) {
    QJsonObject payload;
    payload["scaleId"] = scaleId;
    m_currentScaleId = scaleId;
    m_startedAt = QDateTime::currentSecsSinceEpoch();

    auto* self = this;
    TcpClient::instance().send(
        Message(Protocol::MessageType::GET_SCALE_DETAIL_REQUEST, 0, payload),
        [self](const Message& response) {
            QMetaObject::invokeMethod(self, [self, response]() {
                if (!self->isVisible()) return;

                QJsonObject resp = response.payload();

                if (resp["code"].toInt() == 0) {
                    QJsonObject data = resp["data"].toObject();
                    QJsonObject scale = data["scale"].toObject();
                    self->m_titleLabel->setText(scale["name"].toString());

                    // 显示进度标签和进度条
                    self->m_progressLabel->setVisible(true);
                    self->m_progressBar->setVisible(true);

                    QJsonArray questions = scale["questions"].toArray();

                    self->m_questions.clear();
                    for (const auto& q : questions) {
                        QJsonObject qObj = q.toObject();
                        Question question;
                        question.id = qObj["id"].toInt();
                        question.text = qObj["content"].toString();

                        // Parse dimension from scoring_rules
                        QJsonObject scoringRules = qObj["scoring_rules"].toObject();
                        question.dimension = scoringRules["dimension"].toString();
                        if (question.dimension.isEmpty()) {
                            question.dimension = "总分";
                        }

                        QJsonArray options = qObj["options"].toArray();
                        for (const auto& opt : options) {
                            QJsonObject optObj = opt.toObject();
                            QuestionOption option;
                            option.label = optObj["label"].toString();
                            option.value = optObj["value"].toInt();
                            question.options.append(option);
                        }
                        self->m_questions.append(question);
                    }

                    self->m_answers.resize(self->m_questions.size());
                    self->m_answers.fill(-1);
                    self->m_currentIndex = 0;
                    self->displayQuestion();
                } else {
                    self->m_titleLabel->setText("加载失败: " + resp["message"].toString());
                }
            }, Qt::QueuedConnection);
        }
    );
}

void AssessmentPage::setupUi() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(40, 30, 40, 30);
    mainLayout->setSpacing(20);
    setStyleSheet(
        "background-color: #F5F3FF;"
    );

    auto* titleBarLayout = new QHBoxLayout();

    m_titleLabel = new QLabel("心理测评");
    m_titleLabel->setStyleSheet(
        "font-size: 26px; font-weight: 700; color: #4A3F6B;"
    );
    titleBarLayout->addWidget(m_titleLabel);
    titleBarLayout->addStretch();

    m_toolBtn = new QPushButton("  量表管理");
    m_toolBtn->setFixedSize(130, 42);
    m_toolBtn->setCursor(Qt::PointingHandCursor);
    m_toolBtn->setStyleSheet(
        "QPushButton {"
        "    background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #7C6B9E, stop:1 #9B8BBE);"
        "    color: white;"
        "    font-size: 13px; font-weight: 600;"
        "    border: none; border-radius: 10px;"
        "}"
        "QPushButton:hover {"
        "    background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #6A5A8A, stop:1 #8A7AAE);"
        "}"
    );
    titleBarLayout->addWidget(m_toolBtn);

    mainLayout->addLayout(titleBarLayout);

    m_progressLabel = new QLabel();
    m_progressLabel->setStyleSheet(
        "font-size: 13px; font-weight: 500; color: #8B7B9A;"
        "background: rgba(139,123,154,0.08);"
        "padding: 6px 14px; border-radius: 12px;"
    );
    mainLayout->addWidget(m_progressLabel);

    m_progressBar = new QProgressBar();
    m_progressBar->setStyleSheet(
        "QProgressBar {"
        "    border: none;"
        "    border-radius: 4px;"
        "    background: #E8E4F0;"
        "    height: 8px;"
        "    text-align: center;"
        "}"
        "QProgressBar::chunk {"
        "    background: qlineargradient(x1:0, y1:0, x2:1, y2:0,"
        "        stop:0 #7C6B9E, stop:0.5 #9B8BBE, stop:1 #B8A9D4);"
        "    border-radius: 4px;"
        "}"
    );
    m_progressBar->setFixedHeight(8);
    m_progressBar->setTextVisible(false);
    mainLayout->addWidget(m_progressBar);

    m_questionLabel = new QLabel();
    m_questionLabel->setWordWrap(true);
    m_questionLabel->setStyleSheet(
        "font-size: 17px; font-weight: 500; color: #3D3452;"
        "background: #FFFFFF;"
        "border: 1px solid #E8E4F0;"
        "border-radius: 16px;"
        "padding: 28px 32px;"
        "line-height: 1.7;"
    );
    mainLayout->addWidget(m_questionLabel);

    auto* optionsGroup = new QWidget();
    optionsGroup->setStyleSheet(
        "background: #FFFFFF;"
        "border: 1px solid #E8E4F0;"
        "border-radius: 16px;"
    );
    m_optionsLayout = new QVBoxLayout(optionsGroup);
    m_optionsLayout->setContentsMargins(24, 24, 24, 24);
    m_optionsLayout->setSpacing(10);

    auto* optionsTitle = new QLabel("请选择最符合您近两周情况的选项：");
    optionsTitle->setStyleSheet(
        "font-size: 13px; color: #8B7B9A; font-weight: 500;"
        "margin-bottom: 4px;"
    );
    m_optionsLayout->addWidget(optionsTitle);

    m_optionGroup = new QButtonGroup(this);
    QStringList optionPrefixes = {"A", "B", "C", "D"};
    for (int i = 0; i < 4; ++i) {
        auto* optionWidget = new QWidget();
        optionWidget->setMinimumHeight(52);
        optionWidget->setStyleSheet(
            "QWidget#optionWidget {"
            "    background: #FFFFFF;"
            "    border: 1.5px solid #E8E4F0;"
            "    border-radius: 12px;"
            "}"
            "QWidget#optionWidget:hover {"
            "    background: #F8F6FC;"
            "    border-color: #B8A9D4;"
            "}"
        );
        optionWidget->setObjectName("optionWidget");

        auto* optionLayout = new QHBoxLayout(optionWidget);
        optionLayout->setContentsMargins(16, 10, 16, 10);
        optionLayout->setSpacing(14);

        // 字母指示器（替代radio button）
        auto* prefixLabel = new QLabel(optionPrefixes[i]);
        prefixLabel->setFixedSize(28, 28);
        prefixLabel->setAlignment(Qt::AlignCenter);
        prefixLabel->setStyleSheet(
            "font-size: 13px; font-weight: 600; color: #7C6B9E;"
            "background: #F0ECF8;"
            "border-radius: 8px;"
        );
        prefixLabel->setObjectName("prefixLabel");

        auto* radio = new QRadioButton();
        radio->setStyleSheet(
            "QRadioButton::indicator { width: 0px; height: 0px; }"
            "QRadioButton { spacing: 0px; }"
        );
        radio->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);

        auto* label = new QLabel();
        label->setStyleSheet("font-size: 14px; color: #4A3F6B; font-weight: 500;");
        label->setWordWrap(true);
        label->setObjectName("optionText");

        optionLayout->addWidget(prefixLabel);
        optionLayout->addWidget(label, 1);
        // radio button用于按钮组逻辑，不加入可见layout

        optionWidget->setCursor(Qt::PointingHandCursor);
        optionWidget->installEventFilter(this);
        optionWidget->setProperty("optionIndex", i);

        m_optionButtons.append(optionWidget);
        m_optionLabels.append(label);
        m_optionRadioButtons.append(radio);
        m_optionGroup->addButton(radio, i);
        m_optionsLayout->addWidget(optionWidget);
    }

    connect(m_optionGroup, &QButtonGroup::idClicked, this, [this](int id) {
        m_selectedAnswer = id;
        m_nextButton->setEnabled(true);
        for (int i = 0; i < m_optionButtons.size(); ++i) {
            auto* prefix = m_optionButtons[i]->findChild<QLabel*>("prefixLabel");
            auto* text = m_optionButtons[i]->findChild<QLabel*>("optionText");
            if (i == id) {
                m_optionButtons[i]->setStyleSheet(
                    "QWidget#optionWidget {"
                    "    background: qlineargradient(x1:0, y1:0, x2:1, y2:0,"
                    "        stop:0 #7C6B9E, stop:1 #9B8BBE);"
                    "    border: 1.5px solid #7C6B9E;"
                    "    border-radius: 12px;"
                    "}"
                    "QWidget#optionWidget:hover {"
                    "    background: qlineargradient(x1:0, y1:0, x2:1, y2:0,"
                    "        stop:0 #6A5A8A, stop:1 #8A7AAE);"
                    "    border-color: #6A5A8A;"
                    "}"
                );
                if (prefix) {
                    prefix->setStyleSheet(
                        "font-size: 14px; font-weight: 600; color: #7C6B9E;"
                        "background: #FFFFFF;"
                        "border-radius: 8px;"
                    );
                }
                if (text) {
                    text->setStyleSheet("font-size: 14px; color: #FFFFFF; font-weight: 500;");
                }
            } else {
                m_optionButtons[i]->setStyleSheet(
                    "QWidget#optionWidget {"
                    "    background: #FFFFFF;"
                    "    border: 1.5px solid #E8E4F0;"
                    "    border-radius: 12px;"
                    "}"
                    "QWidget#optionWidget:hover {"
                    "    background: #F8F6FC;"
                    "    border-color: #B8A9D4;"
                    "}"
                );
                if (prefix) {
                    prefix->setStyleSheet(
                        "font-size: 14px; font-weight: 600; color: #7C6B9E;"
                        "background: #F0ECF8;"
                        "border-radius: 8px;"
                    );
                }
                if (text) {
                    text->setStyleSheet("font-size: 14px; color: #4A3F6B; font-weight: 500;");
                }
            }
        }
    });

    m_optionsContainer = optionsGroup;
    mainLayout->addWidget(optionsGroup);

    auto* btnLayout = new QHBoxLayout();
    btnLayout->setSpacing(15);

    m_cancelButton = new QPushButton("返回");
    m_cancelButton->setFixedSize(120, 44);
    m_cancelButton->setStyleSheet(
        "QPushButton {"
        "    background: #FFFFFF;"
        "    border: 1.5px solid #E8E4F0;"
        "    color: #7C6B9E;"
        "    font-size: 14px;"
        "    font-weight: 600;"
        "    border-radius: 12px;"
        "}"
        "QPushButton:hover {"
        "    border-color: #7C6B9E;"
        "    background: #F8F6FC;"
        "    color: #4A3F6B;"
        "}"
    );
    btnLayout->addWidget(m_cancelButton);

    btnLayout->addStretch();

    m_nextButton = new QPushButton("下一题");
    m_nextButton->setFixedSize(120, 44);
    m_nextButton->setEnabled(false);
    m_nextButton->setStyleSheet(
        "QPushButton {"
        "    background: qlineargradient(x1:0, y1:0, x2:1, y2:0,"
        "        stop:0 #7C6B9E, stop:1 #9B8BBE);"
        "    color: #FFFFFF;"
        "    font-size: 14px;"
        "    font-weight: 600;"
        "    border: none;"
        "    border-radius: 12px;"
        "}"
        "QPushButton:hover {"
        "    background: qlineargradient(x1:0, y1:0, x2:1, y2:0,"
        "        stop:0 #6A5A8A, stop:1 #8A7AAE);"
        "}"
        "QPushButton:disabled {"
        "    background: #E8E4F0;"
        "    color: #A89BBE;"
        "}"
        "QPushButton:pressed {"
        "    background: qlineargradient(x1:0, y1:0, x2:1, y2:0,"
        "        stop:0 #5A4A7A, stop:1 #7A6A9E);"
        "}"
    );
    btnLayout->addWidget(m_nextButton);

    mainLayout->addLayout(btnLayout);

    connect(m_nextButton, &QPushButton::clicked, this, &AssessmentPage::onNextClicked);
    connect(m_cancelButton, &QPushButton::clicked, this, &AssessmentPage::onCancelClicked);
    connect(m_toolBtn, &QPushButton::clicked, this, &AssessmentPage::onOpenScaleManager);

    m_resultWidget = new QWidget();
    m_resultWidget->setVisible(false);
    m_resultWidget->setStyleSheet(
        "background: #FFFFFF;"
        "border: 1px solid #E8E4F0;"
        "border-radius: 20px;"
    );
    auto* resultLayout = new QVBoxLayout(m_resultWidget);
    resultLayout->setContentsMargins(36, 32, 36, 32);
    resultLayout->setSpacing(20);

    auto* resultIcon = new QLabel("🎉");
    resultIcon->setStyleSheet("font-size: 52px; text-align: center;");
    resultIcon->setAlignment(Qt::AlignCenter);
    resultLayout->addWidget(resultIcon);

    m_resultLabel = new QLabel();
    m_resultLabel->setWordWrap(true);
    m_resultLabel->setAlignment(Qt::AlignCenter);
    m_resultLabel->setStyleSheet(
        "font-size: 15px; color: #4A3F6B; line-height: 1.8;"
    );
    resultLayout->addWidget(m_resultLabel);

    // 维度分析图表
    m_resultChartView = new QChartView();
    m_resultChartView->setFixedHeight(280);
    m_resultChartView->setRenderHint(QPainter::Antialiasing);
    m_resultChartView->setVisible(false);
    m_resultChartView->setStyleSheet("background: transparent; border: none;");
    resultLayout->addWidget(m_resultChartView);

    auto* tipLabel = new QLabel("💡 此结果仅供参考，如有需要请咨询专业心理咨询师");
    tipLabel->setStyleSheet(
        "font-size: 12px; color: #8B7B9A; text-align: center;"
        "background: #F8F6FC;"
        "padding: 10px 16px;"
        "border-radius: 8px;"
    );
    tipLabel->setAlignment(Qt::AlignCenter);
    resultLayout->addWidget(tipLabel);

    m_retryButton = new QPushButton("返回量表列表");
    m_retryButton->setFixedSize(180, 46);
    m_retryButton->setCursor(Qt::PointingHandCursor);
    m_retryButton->setStyleSheet(
        "QPushButton {"
        "    background: qlineargradient(x1:0, y1:0, x2:1, y2:0,"
        "        stop:0 #7C6B9E, stop:1 #9B8BBE);"
        "    color: #FFFFFF;"
        "    font-size: 15px;"
        "    font-weight: 600;"
        "    border: none;"
        "    border-radius: 12px;"
        "}"
        "QPushButton:hover {"
        "    background: qlineargradient(x1:0, y1:0, x2:1, y2:0,"
        "        stop:0 #6A5A8A, stop:1 #8A7AAE);"
        "}"
    );
    QPalette pal = m_retryButton->palette();
    pal.setColor(QPalette::ButtonText, Qt::white);
    m_retryButton->setPalette(pal);
    resultLayout->addWidget(m_retryButton, 0, Qt::AlignCenter);

    connect(m_retryButton, &QPushButton::clicked, this, &AssessmentPage::resetAssessment);

    // AI Chat button
    m_aiChatButton = new QPushButton("💬 和AI聊聊");
    m_aiChatButton->setFixedSize(180, 46);
    m_aiChatButton->setCursor(Qt::PointingHandCursor);
    m_aiChatButton->setStyleSheet(
        "QPushButton {"
        "    background: #FFFFFF;"
        "    color: #7C6B9E;"
        "    font-size: 15px;"
        "    font-weight: 600;"
        "    border: 2px solid #7C6B9E;"
        "    border-radius: 12px;"
        "}"
        "QPushButton:hover {"
        "    background: #F8F6FC;"
        "    border-color: #9B8BBE;"
        "}"
    );
    resultLayout->addWidget(m_aiChatButton, 0, Qt::AlignCenter);
    resultLayout->addSpacing(10);

    connect(m_aiChatButton, &QPushButton::clicked, this, [this]() {
        if (!m_resultLabel->text().isEmpty()) {
            emit requestAiChat(m_resultLabel->text());
        }
    });

    mainLayout->addWidget(m_resultWidget);
    mainLayout->addStretch();
}

void AssessmentPage::displayQuestion() {
    if (m_currentIndex >= m_questions.size()) {
        submitAssessment();
        return;
    }

    const auto& q = m_questions[m_currentIndex];
    m_progressLabel->setText(
        QString("第 %1 题 / 共 %2 题")
        .arg(m_currentIndex + 1).arg(m_questions.size())
    );
    m_progressBar->setMaximum(m_questions.size());
    m_progressBar->setValue(m_currentIndex + 1);

    m_questionLabel->setText(
        QString("<span style='font-size: 22px; font-weight: 700; color: #7C6B9E;'>%1</span>"
                "<span style='font-size: 17px; font-weight: 500; color: #3D3452;'> %2</span>")
        .arg(m_currentIndex + 1).arg(q.text)
    );

    for (int i = 0; i < m_optionButtons.size(); ++i) {
        m_optionButtons[i]->setVisible(false);
        m_optionRadioButtons[i]->setChecked(false);
        auto* prefix = m_optionButtons[i]->findChild<QLabel*>("prefixLabel");
        auto* text = m_optionButtons[i]->findChild<QLabel*>("optionText");
        m_optionButtons[i]->setStyleSheet(
            "QWidget#optionWidget {"
            "    background: #FFFFFF;"
            "    border: 1.5px solid #E8E4F0;"
            "    border-radius: 12px;"
            "}"
            "QWidget#optionWidget:hover {"
            "    background: #F8F6FC;"
            "    border-color: #B8A9D4;"
            "}"
        );
        if (prefix) {
            prefix->setStyleSheet(
                "font-size: 14px; font-weight: 600; color: #7C6B9E;"
                "background: #F0ECF8;"
                "border-radius: 8px;"
            );
        }
        if (text) {
            text->setStyleSheet("font-size: 14px; color: #4A3F6B; font-weight: 500;");
        }
    }

    for (int i = 0; i < q.options.size() && i < m_optionButtons.size(); ++i) {
        m_optionLabels[i]->setText(q.options[i].label);
        m_optionRadioButtons[i]->setChecked(false);
        m_optionButtons[i]->setVisible(true);
    }

    m_selectedAnswer = -1;
    m_optionGroup->setExclusive(false);
    for (auto* btn : m_optionRadioButtons) {
        btn->setChecked(false);
    }
    m_optionGroup->setExclusive(true);

    m_nextButton->setEnabled(false);
    m_nextButton->setText(m_currentIndex == m_questions.size() - 1 ? "提交" : "下一题");
    m_cancelButton->setVisible(true);

    m_optionsContainer->update();
    update();
}

void AssessmentPage::onNextClicked() {
    if (m_selectedAnswer < 0) return;
    if (m_currentIndex >= m_questions.size()) return;
    if (m_selectedAnswer >= m_questions[m_currentIndex].options.size()) return;

    m_answers[m_currentIndex] = m_questions[m_currentIndex].options[m_selectedAnswer].value;
    m_currentIndex++;

    if (m_currentIndex >= m_questions.size()) {
        submitAssessment();
    } else {
        displayQuestion();
    }
}

void AssessmentPage::onCancelClicked() {
    m_questionLabel->setVisible(false);
    m_optionsContainer->setVisible(false);
    m_nextButton->setVisible(false);
    m_cancelButton->setVisible(false);
    m_progressLabel->setVisible(false);
    m_progressBar->setVisible(false);
    m_resultWidget->setVisible(false);

    m_currentIndex = 0;
    m_selectedAnswer = -1;
    m_completed = false;
    m_answers.clear();
    m_questions.clear();

    showScaleSelection(m_availableScales);
}

void AssessmentPage::onOpenScaleManager() {
    ScaleManagerDialog dialog(this);
    dialog.exec();

    if (TcpClient::instance().isConnected()) {
        loadData();
    }
}

void AssessmentPage::submitAssessment() {
    QJsonObject payload;
    payload["scaleId"] = m_currentScaleId;
    payload["startedAt"] = m_startedAt;
    payload["completedAt"] = QDateTime::currentSecsSinceEpoch();

    QJsonArray answers;
    for (int i = 0; i < m_questions.size(); ++i) {
        QJsonObject answer;
        answer["questionId"] = m_questions[i].id;
        answer["score"] = m_answers[i];
        answers.append(answer);
    }
    payload["answers"] = answers;

    TcpClient::instance().send(
        Message(Protocol::MessageType::SUBMIT_ASSESSMENT_REQUEST, 0, payload),
        [this](const Message& response) {
            QJsonObject resp = response.payload();
            if (resp["code"].toInt() == 0) {
                QJsonObject data = resp["data"].toObject();
                int totalScore = data["totalScore"].toInt();
                QString resultLevel = data["resultLevel"].toString();
                QString interpretation = data["interpretation"].toString();

                QString severity;
                QString bgColor;
                QString textColor;

                // Color-code based on server result level (works for any scale)
                if (resultLevel == "normal") {
                    severity = "正常范围";
                    bgColor = "#C8E6C9";
                    textColor = "#2E7D32";
                } else if (resultLevel == "mild") {
                    severity = "轻度症状";
                    bgColor = "#FFF9C4";
                    textColor = "#F57F17";
                } else if (resultLevel == "moderate") {
                    severity = "中度症状";
                    bgColor = "#FFE0B2";
                    textColor = "#E65100";
                } else if (resultLevel == "mod_severe") {
                    severity = "中重度症状";
                    bgColor = "#F8B4B4";
                    textColor = "#C62828";
                } else { // severe
                    severity = "重度症状";
                    bgColor = "#EF9A9A";
                    textColor = "#B71C1C";
                }

                m_resultLabel->setStyleSheet(
                    QString("font-size: 15px; color: %1; line-height: 1.8;")
                    .arg(textColor)
                );
                m_resultLabel->setText(
                    QString("<div style='font-size: 24px; font-weight: 700; margin-bottom: 18px; color: #4A3F6B;'>🎉 测评完成！</div>"
                            "<div style='margin-bottom: 12px; font-size: 15px; color: #666;'>您的测评结果</div>"
                            "<div style='margin-bottom: 16px;'>"
                            "<span style='font-size: 42px; font-weight: 700; color: %1;'>%2</span>"
                            "<span style='font-size: 16px; color: #888;'> 分</span></div>"
                            "<div style='display: inline-block; padding: 8px 20px; background: %3; border-radius: 20px; font-weight: 600; color: %1; margin-bottom: 20px;'>"
                            "%4</div>"
                            "<div style='background: #F8F6FC; padding: 18px 22px; border-radius: 12px; margin-bottom: 20px; text-align: left; color: #4A3F6B; line-height: 1.7;'>"
                            "%5</div>"
                            "<div style='font-size: 13px; color: #9B8BBE;'>继续关注自己的心理健康，您做得很棒！</div>")
                        .arg(textColor).arg(totalScore).arg(bgColor).arg(severity).arg(interpretation)
                );

                // 计算各维度得分并显示图表
                this->m_dimensionScores.clear();
                QMap<QString, int> dimCounts;
                for (int i = 0; i < this->m_questions.size(); ++i) {
                    QString dim = this->m_questions[i].dimension;
                    if (dim.isEmpty()) dim = "总分";
                    this->m_dimensionScores[dim] += this->m_answers[i];
                    dimCounts[dim]++;
                }

                // 创建维度得分柱状图
                if (this->m_dimensionScores.size() > 1) {
                    auto* chart = new QChart();
                    chart->setTitle("各维度得分分析");
                    chart->setTitleFont(QFont("Microsoft YaHei", 14, QFont::Bold));
                    chart->setAnimationOptions(QChart::SeriesAnimations);
                    chart->setBackgroundVisible(false);

                    auto* series = new QBarSeries();
                    series->setBarWidth(0.6);

                    auto* barSet = new QBarSet("得分");
                    QStringList categories;
                    for (auto it = this->m_dimensionScores.begin(); it != this->m_dimensionScores.end(); ++it) {
                        *barSet << it.value();
                        categories << it.key();
                    }
                    series->append(barSet);
                    chart->addSeries(series);

                    auto* axisX = new QBarCategoryAxis();
                    axisX->append(categories);
                    axisX->setLabelsFont(QFont("Microsoft YaHei", 10));
                    chart->addAxis(axisX, Qt::AlignBottom);
                    series->attachAxis(axisX);

                    auto* axisY = new QValueAxis();
                    axisY->setLabelsFont(QFont("Microsoft YaHei", 10));
                    int maxScore = 0;
                    for (int v : this->m_dimensionScores.values()) {
                        if (v > maxScore) maxScore = v;
                    }
                    axisY->setRange(0, maxScore * 1.2);
                    axisY->setLabelFormat("%d");
                    chart->addAxis(axisY, Qt::AlignLeft);
                    series->attachAxis(axisY);

                    chart->legend()->setVisible(false);

                    this->m_resultChartView->setChart(chart);
                    this->m_resultChartView->setVisible(true);
                } else {
                    this->m_resultChartView->setVisible(false);
                }

                m_questionLabel->setVisible(false);
                m_optionsContainer->setVisible(false);
                m_nextButton->setVisible(false);
                m_cancelButton->setVisible(false);
                m_progressLabel->setText("测评已完成");
                m_resultWidget->setVisible(true);
                m_completed = true;
            }
        }
    );
}

void AssessmentPage::showResult() {
}

void AssessmentPage::resetAssessment() {
    m_currentIndex = 0;
    m_selectedAnswer = -1;
    m_completed = false;
    m_answers.fill(-1);

    // 先隐藏所有答题相关控件
    m_questionLabel->setVisible(false);
    m_optionsContainer->setVisible(false);
    m_nextButton->setVisible(false);
    m_cancelButton->setVisible(false);
    m_progressBar->setVisible(false);
    m_resultWidget->setVisible(false);
    m_progressLabel->setVisible(false);

    // 返回量表选择界面
    if (m_scaleSelectionWidget && !m_availableScales.isEmpty()) {
        showScaleSelection(m_availableScales);
    } else {
        loadData();
    }
}