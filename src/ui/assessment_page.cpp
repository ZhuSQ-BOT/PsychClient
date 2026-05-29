#include "ui/assessment_page.h"
#include "ui/scale_manager_dialog.h"
#include "network/tcp_client.h"
#include "utils/style_helper.h"
#include <QHBoxLayout>
#include <QGroupBox>
#include <QFont>
#include <QJsonArray>
#include <QJsonObject>
#include <QDateTime>

AssessmentPage::AssessmentPage(QWidget* parent) : QWidget(parent),
    m_scaleSelectionWidget(nullptr),
    m_scaleSelectionLayout(nullptr),
    m_scaleButtonGroup(nullptr) {
    setupUi();
    m_answers.clear();
    m_currentIndex = 0;
    m_selectedAnswer = -1;
    m_completed = false;
    m_currentScaleId = 0;
    m_startedAt = 0;
}

void AssessmentPage::loadData() {
    if (!TcpClient::instance().isConnected()) {
        m_titleLabel->setText("未连接到服务器");
        return;
    }

    QJsonObject payload;
    auto* self = this;

    TcpClient::instance().send(
        Message(Protocol::MessageType::GET_SCALES_REQUEST, 0, payload),
        [self](const Message& response) {
            QMetaObject::invokeMethod(self, [self, response]() {
                if (!self->isVisible()) return;

                QJsonObject resp = response.payload();

                if (resp["code"].toInt() == 0) {
                    QJsonObject data = resp["data"].toObject();
                    QJsonArray scales = data["scales"].toArray();

                    if (!scales.isEmpty()) {
                        self->m_availableScales = scales;
                        self->showScaleSelection(scales);
                    } else {
                        self->m_titleLabel->setText("暂无量表数据");
                    }
                } else {
                    self->m_titleLabel->setText("加载失败: " + resp["message"].toString());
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

    if (!m_scaleSelectionWidget) {
        m_scaleSelectionWidget = new QWidget(this);
        m_scaleSelectionLayout = new QVBoxLayout(m_scaleSelectionWidget);
        m_scaleSelectionLayout->setSpacing(15);
        m_scaleSelectionLayout->setContentsMargins(0, 0, 0, 0);

        auto* titleLabel = new QLabel("请选择要进行的测评量表：");
        titleLabel->setStyleSheet(
            "font-size: 18px; font-weight: 600; color: #5D4E6D; margin-bottom: 20px;"
        );
        m_scaleSelectionLayout->addWidget(titleLabel);

        auto* descLabel = new QLabel("🌿 选择一个量表开始您的心理测评之旅");
        descLabel->setStyleSheet("font-size: 13px; color: #8B7B9A; margin-bottom: 25px;");
        m_scaleSelectionLayout->addWidget(descLabel);

        m_scaleButtonGroup = new QButtonGroup(this);
        connect(m_scaleButtonGroup, &QButtonGroup::idClicked, this, &AssessmentPage::onScaleSelected);

        m_scaleSelectionLayout->addStretch();

        auto* mainLayout = qobject_cast<QVBoxLayout*>(layout());
        if (mainLayout) {
            mainLayout->insertWidget(1, m_scaleSelectionWidget);
        }
    }

    QLayoutItem* child;
    while ((child = m_scaleSelectionLayout->takeAt(2)) != nullptr) {
        if (child->widget()) {
            delete child->widget();
        }
        delete child;
    }

    for (int i = 0; i < scales.size(); ++i) {
        QJsonObject scale = scales[i].toObject();

        auto* cardWidget = new QWidget();
        cardWidget->setStyleSheet(
            "QWidget {"
            "    background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #FFFAFA, stop:1 #FFF5F5);"
            "    border: 1px solid #E8D5E8;"
            "    border-radius: 16px;"
            "    padding: 0;"
            "}"
            "QWidget:hover {"
            "    border-color: #FFB6C1;"
            "    box-shadow: 0 6px 20px rgba(255, 182, 193, 0.25);"
            "}"
        );

        auto* cardLayout = new QVBoxLayout(cardWidget);
        cardLayout->setContentsMargins(20, 18, 20, 18);
        cardLayout->setSpacing(10);

        auto* headerLayout = new QHBoxLayout();
        headerLayout->setSpacing(12);

        auto* iconLabel = new QLabel("📋");
        iconLabel->setStyleSheet("font-size: 24px;");
        headerLayout->addWidget(iconLabel);

        auto* infoLayout = new QVBoxLayout();
        infoLayout->setSpacing(3);

        auto* nameLabel = new QLabel(scale["name"].toString());
        nameLabel->setStyleSheet("font-size: 16px; font-weight: 600; color: #5D4E6D;");
        infoLayout->addWidget(nameLabel);

        auto* metaLabel = new QLabel(
            QString("共 %1 题 | 总分 %2 分")
            .arg(scale["questionCount"].toInt())
            .arg(scale["maxScore"].toInt())
        );
        metaLabel->setStyleSheet("font-size: 12px; color: #8B7B9A;");
        infoLayout->addWidget(metaLabel);

        headerLayout->addLayout(infoLayout);
        cardLayout->addLayout(headerLayout);

        auto* descLabel = new QLabel(scale["description"].toString());
        descLabel->setStyleSheet("font-size: 13px; color: #8B7B9A; line-height: 1.5;");
        descLabel->setWordWrap(true);
        cardLayout->addWidget(descLabel);

        auto* btn = new QPushButton();
        btn->setObjectName("scaleBtn_" + QString::number(scale["id"].toInt()));
        btn->setStyleSheet(
            "QPushButton { border: none; background: transparent; }"
            "QPushButton:hover { }"
        );
        btn->setLayout(cardLayout);

        m_scaleButtonGroup->addButton(btn, scale["id"].toInt());
        m_scaleSelectionLayout->insertWidget(i + 2, btn);
    }

    m_scaleSelectionWidget->setVisible(true);
    m_titleLabel->setText("心理测评");
}

void AssessmentPage::onScaleSelected(int scaleId) {
    if (m_scaleSelectionWidget) {
        m_scaleSelectionWidget->setVisible(false);
    }

    m_questionLabel->setVisible(true);
    m_optionsContainer->setVisible(true);
    m_nextButton->setVisible(true);
    m_cancelButton->setVisible(true);
    m_progressLabel->setVisible(true);

    loadScaleDetail(scaleId);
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

                    QJsonArray questions = scale["questions"].toArray();

                    self->m_questions.clear();
                    for (const auto& q : questions) {
                        QJsonObject qObj = q.toObject();
                        Question question;
                        question.id = qObj["id"].toInt();
                        question.text = qObj["content"].toString();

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
    setStyleSheet("background-color: #FFF5F5;");

    auto* titleBarLayout = new QHBoxLayout();

    m_titleLabel = new QLabel("心理测评");
    m_titleLabel->setStyleSheet(
        "font-size: 24px; font-weight: 600; color: #5D4E6D;"
    );
    titleBarLayout->addWidget(m_titleLabel);
    titleBarLayout->addStretch();

    m_toolBtn = new QPushButton("⚙️ 量表管理");
    m_toolBtn->setFixedSize(130, 42);
    m_toolBtn->setStyleSheet(
        "QPushButton {"
        "    background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #FFB6C1, stop:1 #FFC0CB);"
        "    color: #5D4E6D;"
        "    font-size: 13px;"
        "    font-weight: 500;"
        "    border: none;"
        "    border-radius: 12px;"
        "}"
        "QPushButton:hover {"
        "    box-shadow: 0 4px 12px rgba(255, 182, 193, 0.4);"
        "}"
        "QPushButton:pressed {"
        "    transform: scale(0.98);"
        "}"
    );
    titleBarLayout->addWidget(m_toolBtn);

    mainLayout->addLayout(titleBarLayout);

    m_progressLabel = new QLabel();
    m_progressLabel->setStyleSheet("font-size: 13px; color: #8B7B9A;");
    mainLayout->addWidget(m_progressLabel);

    m_progressBar = new QProgressBar();
    m_progressBar->setStyleSheet(StyleHelper::progressBarStyle());
    m_progressBar->setFixedHeight(8);
    mainLayout->addWidget(m_progressBar);

    m_questionLabel = new QLabel();
    m_questionLabel->setWordWrap(true);
    m_questionLabel->setStyleSheet(
        "font-size: 16px; color: #5D4E6D; padding: 25px;"
        "background: #FFFAFA;"
        "border: 1px solid #E8D5E8;"
        "border-radius: 16px;"
        "line-height: 1.6;"
    );
    mainLayout->addWidget(m_questionLabel);

    auto* optionsGroup = new QWidget();
    optionsGroup->setStyleSheet(
        "background: #FFFAFA;"
        "border: 1px solid #E8D5E8;"
        "border-radius: 16px;"
        "padding: 20px;"
    );
    m_optionsLayout = new QVBoxLayout(optionsGroup);
    m_optionsLayout->setSpacing(12);

    auto* optionsTitle = new QLabel("请选择最符合您近两周情况的选项：");
    optionsTitle->setStyleSheet("font-size: 14px; color: #8B7B9A; margin-bottom: 10px;");
    m_optionsLayout->addWidget(optionsTitle);

    m_optionGroup = new QButtonGroup(this);
    for (int i = 0; i < 4; ++i) {
        auto* optionWidget = new QWidget();
        optionWidget->setStyleSheet(
            "QWidget {"
            "    background: transparent;"
            "    border: 2px solid #E8D5E8;"
            "    border-radius: 12px;"
            "    padding: 15px 20px;"
            "}"
            "QWidget:hover {"
            "    border-color: #FFB6C1;"
            "    background: rgba(255, 182, 193, 0.05);"
            "}"
        );

        auto* optionLayout = new QHBoxLayout(optionWidget);
        optionLayout->setContentsMargins(0, 0, 0, 0);
        optionLayout->setSpacing(15);

        auto* radio = new QRadioButton();
        radio->setStyleSheet(
            "QRadioButton::indicator {"
            "    width: 20px;"
            "    height: 20px;"
            "    border: 2px solid #E8D5E8;"
            "    border-radius: 10px;"
            "    background: white;"
            "}"
            "QRadioButton::indicator::checked {"
            "    background: #FFB6C1;"
            "    border-color: #FFB6C1;"
            "}"
            "QRadioButton {"
            "    font-size: 14px;"
            "    color: #5D4E6D;"
            "    padding: 0;"
            "}"
        );
        radio->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);

        auto* label = new QLabel();
        label->setStyleSheet("font-size: 14px; color: #5D4E6D;");
        label->setWordWrap(true);

        optionLayout->addWidget(radio);
        optionLayout->addWidget(label);
        optionLayout->addStretch();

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
            if (i == id) {
                m_optionButtons[i]->setStyleSheet(
                    "QWidget {"
                    "    background: rgba(255, 182, 193, 0.15);"
                    "    border: 2px solid #FFB6C1;"
                    "    border-radius: 12px;"
                    "    padding: 15px 20px;"
                    "}"
                );
            } else {
                m_optionButtons[i]->setStyleSheet(
                    "QWidget {"
                    "    background: transparent;"
                    "    border: 2px solid #E8D5E8;"
                    "    border-radius: 12px;"
                    "    padding: 15px 20px;"
                    "}"
                    "QWidget:hover {"
                    "    border-color: #FFB6C1;"
                    "}"
                );
            }
        }
    });

    m_optionsContainer = optionsGroup;
    mainLayout->addWidget(optionsGroup);

    auto* btnLayout = new QHBoxLayout();
    btnLayout->setSpacing(15);

    m_cancelButton = new QPushButton("返回");
    m_cancelButton->setFixedSize(120, 42);
    m_cancelButton->setStyleSheet(
        "QPushButton {"
        "    background: transparent;"
        "    border: 2px solid #E8D5E8;"
        "    color: #8B7B9A;"
        "    font-size: 14px;"
        "    font-weight: 500;"
        "    border-radius: 12px;"
        "}"
        "QPushButton:hover {"
        "    border-color: #8B7B9A;"
        "    color: #5D4E6D;"
        "}"
    );
    btnLayout->addWidget(m_cancelButton);

    btnLayout->addStretch();

    m_nextButton = new QPushButton("下一题");
    m_nextButton->setFixedSize(120, 42);
    m_nextButton->setEnabled(false);
    m_nextButton->setStyleSheet(
        "QPushButton {"
        "    background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #FFB6C1, stop:1 #FFC0CB);"
        "    color: #5D4E6D;"
        "    font-size: 14px;"
        "    font-weight: 500;"
        "    border: none;"
        "    border-radius: 12px;"
        "}"
        "QPushButton:hover {"
        "    box-shadow: 0 4px 12px rgba(255, 182, 193, 0.4);"
        "}"
        "QPushButton:disabled {"
        "    background: #E8D5E8;"
        "    color: #8B7B9A;"
        "}"
        "QPushButton:pressed {"
        "    transform: scale(0.98);"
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
        "background: #FFFAFA;"
        "border: 1px solid #E8D5E8;"
        "border-radius: 16px;"
        "padding: 30px;"
    );
    auto* resultLayout = new QVBoxLayout(m_resultWidget);
    resultLayout->setContentsMargins(0, 0, 0, 0);
    resultLayout->setSpacing(20);

    auto* resultIcon = new QLabel("🎉");
    resultIcon->setStyleSheet("font-size: 48px; text-align: center;");
    resultIcon->setAlignment(Qt::AlignCenter);
    resultLayout->addWidget(resultIcon);

    m_resultLabel = new QLabel();
    m_resultLabel->setWordWrap(true);
    m_resultLabel->setAlignment(Qt::AlignCenter);
    m_resultLabel->setStyleSheet(
        "font-size: 15px; color: #5D4E6D; line-height: 1.8;"
    );
    resultLayout->addWidget(m_resultLabel);

    auto* tipLabel = new QLabel("💡 温馨提示：此结果仅供参考，如有需要请咨询专业心理咨询师");
    tipLabel->setStyleSheet("font-size: 12px; color: #8B7B9A; text-align: center;");
    tipLabel->setAlignment(Qt::AlignCenter);
    resultLayout->addWidget(tipLabel);

    m_retryButton = new QPushButton("重新测评");
    m_retryButton->setFixedSize(150, 42);
    m_retryButton->setStyleSheet(
        "QPushButton {"
        "    background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #FFB6C1, stop:1 #FFC0CB);"
        "    color: #5D4E6D;"
        "    font-size: 14px;"
        "    font-weight: 500;"
        "    border: none;"
        "    border-radius: 12px;"
        "}"
        "QPushButton:hover {"
        "    box-shadow: 0 4px 12px rgba(255, 182, 193, 0.4);"
        "}"
    );
    resultLayout->addWidget(m_retryButton, 0, Qt::AlignCenter);

    connect(m_retryButton, &QPushButton::clicked, this, &AssessmentPage::resetAssessment);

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

    m_questionLabel->setText(QString("%1. %2").arg(q.id).arg(q.text));

    for (int i = 0; i < m_optionButtons.size(); ++i) {
        m_optionButtons[i]->setVisible(false);
        m_optionRadioButtons[i]->setChecked(false);
        m_optionButtons[i]->setStyleSheet(
            "QWidget {"
            "    background: transparent;"
            "    border: 2px solid #E8D5E8;"
            "    border-radius: 12px;"
            "    padding: 15px 20px;"
            "}"
            "QWidget:hover {"
            "    border-color: #FFB6C1;"
            "}"
        );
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
    int totalScore = 0;
    for (int score : m_answers) {
        if (score >= 0) totalScore += score;
    }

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
        [this, totalScore](const Message& response) {
            QJsonObject resp = response.payload();
            if (resp["code"].toInt() == 0) {
                QString severity;
                QString bgColor;
                QString textColor;

                if (totalScore <= 4) {
                    severity = "无抑郁症状";
                    bgColor = "#B8D4B8";
                    textColor = "#2E7D32";
                } else if (totalScore <= 9) {
                    severity = "轻度抑郁";
                    bgColor = "#C8E6C9";
                    textColor = "#388E3C";
                } else if (totalScore <= 14) {
                    severity = "中度抑郁";
                    bgColor = "#FFE4B5";
                    textColor = "#F57C00";
                } else if (totalScore <= 19) {
                    severity = "中重度抑郁";
                    bgColor = "#F8B4B4";
                    textColor = "#C62828";
                } else {
                    severity = "重度抑郁";
                    bgColor = "#EF9A9A";
                    textColor = "#B71C1C";
                }

                m_resultLabel->setStyleSheet(
                    QString("font-size: 15px; color: %1; line-height: 1.8;")
                    .arg(textColor)
                );
                m_resultLabel->setText(
                    QString("<div style='font-size: 20px; font-weight: 600; margin-bottom: 15px;'>测评完成！</div>"
                            "<div style='margin-bottom: 10px;'>您的总分：<span style='font-weight: 600; font-size: 24px;'>%1</span> 分</div>"
                            "<div style='margin-bottom: 10px;'>严重程度：<span style='font-weight: 600;'>%2</span></div>"
                            "<div style='font-size: 13px; opacity: 0.8;'>继续关注自己的心理健康，您做得很棒！</div>")
                        .arg(totalScore).arg(severity)
                );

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

    m_questionLabel->setVisible(true);
    m_optionsContainer->setVisible(true);
    m_nextButton->setVisible(true);
    m_cancelButton->setVisible(true);
    m_progressBar->setVisible(true);
    m_resultWidget->setVisible(false);

    displayQuestion();
}