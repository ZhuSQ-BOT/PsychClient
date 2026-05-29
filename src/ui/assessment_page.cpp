#include "ui/assessment_page.h"
#include "network/tcp_client.h"
#include <QHBoxLayout>
#include <QGroupBox>
#include <QFont>
#include <QJsonArray>
#include <QJsonObject>
#include <QDateTime>

AssessmentPage::AssessmentPage(QWidget* parent) : QWidget(parent) {
    setupUi();
    m_answers.clear();
    m_currentIndex = 0;
    m_selectedAnswer = -1;
    m_completed = false;
    m_currentScaleId = 0;
    m_startedAt = 0;
}

void AssessmentPage::loadData() {
    // Request scale list from server
    QJsonObject payload;
    TcpClient::instance().send(
        Message(Protocol::MessageType::GET_SCALES_REQUEST, 0, payload),
        [this](const Message& response) {
            QJsonObject resp = response.payload();
            if (resp["code"].toInt() == 0) {
                QJsonArray scales = resp["scales"].toArray();
                if (!scales.isEmpty()) {
                    // Load the first scale by default
                    int scaleId = scales[0].toObject()["id"].toInt();
                    loadScaleDetail(scaleId);
                }
            }
        }
    );
}

void AssessmentPage::loadScaleDetail(int scaleId) {
    QJsonObject payload;
    payload["scaleId"] = scaleId;
    m_currentScaleId = scaleId;
    m_startedAt = QDateTime::currentSecsSinceEpoch();

    TcpClient::instance().send(
        Message(Protocol::MessageType::GET_SCALE_DETAIL_REQUEST, 0, payload),
        [this](const Message& response) {
            QJsonObject resp = response.payload();
            if (resp["code"].toInt() == 0) {
                QJsonObject scale = resp["scale"].toObject();
                m_titleLabel->setText(scale["name"].toString());

                QJsonArray questions = scale["questions"].toArray();
                m_questions.clear();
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
                    m_questions.append(question);
                }

                m_answers.resize(m_questions.size());
                m_answers.fill(-1);
                m_currentIndex = 0;
                displayQuestion();
            }
        }
    );
}

void AssessmentPage::setupUi() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(40, 30, 40, 30);
    mainLayout->setSpacing(20);

    // Title
    m_titleLabel = new QLabel("加载中...");
    m_titleLabel->setStyleSheet("font-size: 22px; font-weight: bold; color: #1a237e;");
    mainLayout->addWidget(m_titleLabel);

    // Progress
    m_progressLabel = new QLabel();
    m_progressLabel->setStyleSheet("font-size: 13px; color: #666;");
    mainLayout->addWidget(m_progressLabel);

    // Question
    m_questionLabel = new QLabel();
    m_questionLabel->setWordWrap(true);
    m_questionLabel->setStyleSheet(
        "font-size: 16px; color: #333; padding: 20px; "
        "background: #fff; border-radius: 8px; border:1px solid #e0e0e0;"
    );
    mainLayout->addWidget(m_questionLabel);

    // Options
    auto* optionsGroup = new QGroupBox("请选择最符合您近两周情况的选项：");
    optionsGroup->setStyleSheet(
        "QGroupBox { font-size: 14px; color: #555; border: 1px solid #ddd; "
        "border-radius: 6px; margin-top: 10px; padding-top: 15px; } "
        "QGroupBox::title { subcontrol-origin: margin; left: 10px; padding: 0 5px; }"
    );
    m_optionsLayout = new QVBoxLayout(optionsGroup);
    m_optionsLayout->setSpacing(10);

    m_optionGroup = new QButtonGroup(this);
    for (int i = 0; i < 4; ++i) {
        auto* radio = new QRadioButton();
        radio->setStyleSheet(
            "QRadioButton { font-size: 14px; padding: 8px; } "
            "QRadioButton::indicator { width: 18px; height: 18px; }"
        );
        m_optionButtons.append(radio);
        m_optionGroup->addButton(radio, i);
        m_optionsLayout->addWidget(radio);
    }

    connect(m_optionGroup, &QButtonGroup::idClicked, this, [this](int id) {
        m_selectedAnswer = id;
        m_nextButton->setEnabled(true);
    });

    m_optionsContainer = optionsGroup;
    mainLayout->addWidget(optionsGroup);

    // Next button
    auto* btnLayout = new QHBoxLayout();
    btnLayout->addStretch();
    m_nextButton = new QPushButton("下一题");
    m_nextButton->setFixedSize(120, 40);
    m_nextButton->setEnabled(false);
    m_nextButton->setStyleSheet(
        "QPushButton { background-color: #1a237e; color: white; font-size: 14px; "
        "border-radius: 5px; font-weight: bold; } "
        "QPushButton:hover { background-color: #283593; } "
        "QPushButton:disabled { background-color: #ccc; }"
    );
    btnLayout->addWidget(m_nextButton);
    mainLayout->addLayout(btnLayout);

    connect(m_nextButton, &QPushButton::clicked, this, &AssessmentPage::onNextClicked);

    // Result widget (hidden initially)
    m_resultWidget = new QWidget();
    m_resultWidget->setVisible(false);
    auto* resultLayout = new QVBoxLayout(m_resultWidget);
    resultLayout->setContentsMargins(20, 20, 20, 20);

    m_resultLabel = new QLabel();
    m_resultLabel->setWordWrap(true);
    m_resultLabel->setAlignment(Qt::AlignCenter);
    m_resultLabel->setStyleSheet(
        "font-size: 16px; color: #333; padding: 30px; "
        "background: #e8f5e9; border-radius: 10px;"
    );
    resultLayout->addWidget(m_resultLabel);

    m_retryButton = new QPushButton("重新测评");
    m_retryButton->setFixedSize(150, 40);
    m_retryButton->setStyleSheet(
        "QPushButton { background-color: #1a237e; color: white; font-size: 14px; "
        "border-radius: 5px; font-weight: bold; } "
        "QPushButton:hover { background-color: #283593; }"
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
    m_progressLabel->setText(QString("第 %1 题 / 共 %2 题")
        .arg(m_currentIndex + 1).arg(m_questions.size()));
    m_questionLabel->setText(QString("%1. %2").arg(q.id).arg(q.text));

    for (int i = 0; i < q.options.size() && i < m_optionButtons.size(); ++i) {
        m_optionButtons[i]->setText(q.options[i].label);
        m_optionButtons[i]->setChecked(false);
        m_optionButtons[i]->setVisible(true);
    }
    for (int i = q.options.size(); i < m_optionButtons.size(); ++i) {
        m_optionButtons[i]->setVisible(false);
    }

    m_selectedAnswer = -1;
    m_nextButton->setEnabled(false);
    m_nextButton->setText(m_currentIndex == m_questions.size() - 1 ? "提交" : "下一题");
}

void AssessmentPage::onNextClicked() {
    if (m_selectedAnswer < 0) return;

    m_answers[m_currentIndex] = m_questions[m_currentIndex].options[m_selectedAnswer].value;
    m_currentIndex++;

    if (m_currentIndex >= m_questions.size()) {
        submitAssessment();
    } else {
        displayQuestion();
    }
}

void AssessmentPage::submitAssessment() {
    // Calculate total score
    int totalScore = 0;
    for (int score : m_answers) {
        if (score >= 0) totalScore += score;
    }

    // Submit to server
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
                // Show result from server or calculate locally
                QString severity;
                QString color;
                if (totalScore <= 4) { severity = "无抑郁症状"; color = "#4caf50"; }
                else if (totalScore <= 9) { severity = "轻度抑郁"; color = "#8bc34a"; }
                else if (totalScore <= 14) { severity = "中度抑郁"; color = "#ff9800"; }
                else if (totalScore <= 19) { severity = "中重度抑郁"; color = "#f44336"; }
                else { severity = "重度抑郁"; color = "#b71c1c"; }

                m_resultLabel->setStyleSheet(
                    QString("font-size: 16px; color: #333; padding: 30px; "
                            "background: %1; border-radius: 10px;").arg(color + "33"));
                m_resultLabel->setText(
                    QString("测评完成！\n\n总分：%1 分\n严重程度：%2\n\n"
                            "注：此结果仅供参考，如有需要请咨询专业心理咨询师。")
                        .arg(totalScore).arg(severity));

                // Hide question UI, show result
                m_questionLabel->setVisible(false);
                m_optionsContainer->setVisible(false);
                m_nextButton->setVisible(false);
                m_progressLabel->setText("测评已完成");
                m_resultWidget->setVisible(true);
                m_completed = true;
            }
        }
    );
}

void AssessmentPage::showResult() {
    // This method is now replaced by submitAssessment
    // Keeping empty implementation for compatibility
}

void AssessmentPage::resetAssessment() {
    m_currentIndex = 0;
    m_selectedAnswer = -1;
    m_completed = false;
    m_answers.fill(-1);

    m_questionLabel->setVisible(true);
    m_optionsContainer->setVisible(true);
    m_nextButton->setVisible(true);
    m_resultWidget->setVisible(false);

    displayQuestion();
}
