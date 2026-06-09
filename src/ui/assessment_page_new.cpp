#include "ui/assessment_page.h"
#include "ui/scale_card_widget.h"
#include "network/tcp_client.h"
#include "utils/style_helper.h"
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QJsonArray>
#include <QJsonObject>
#include <QDateTime>
#include <QScrollArea>
#include <QScrollBar>
#include <QPushButton>
#include <QLabel>

AssessmentPage::AssessmentPage(QWidget* parent) : QWidget(parent),
    m_scaleSelectionWidget(nullptr),
    m_scaleSelectionLayout(nullptr),
    m_categoryTabWidget(nullptr),
    m_categoryTabLayout(nullptr),
    m_scaleCardsScrollArea(nullptr),
    m_scaleCardsContainer(nullptr),
    m_scaleCardsLayout(nullptr) {
    
    setupUi();
    m_answers.clear();
    m_currentIndex = 0;
    m_selectedAnswer = -1;
    m_completed = false;
    m_currentScaleId = 0;
    m_startedAt = 0;
    m_currentCategory = "";
}

void AssessmentPage::setupUi() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(20, 20, 20, 20);
    mainLayout->setSpacing(15);
    
    // Title
    m_titleLabel = new QLabel("心理测评");
    m_titleLabel->setStyleSheet(
        "QLabel {"
        "  font-size: 24px;"
        "  font-weight: bold;"
        "  color: #1a237e;"
        "  margin-bottom: 10px;"
        "}"
    );
    mainLayout->addWidget(m_titleLabel);
    
    // Category tabs (initially hidden, shown after scales are loaded)
    m_categoryTabWidget = new QWidget(this);
    m_categoryTabLayout = new QHBoxLayout(m_categoryTabWidget);
    m_categoryTabLayout->setContentsMargins(0, 0, 0, 0);
    m_categoryTabLayout->setSpacing(10);
    m_categoryTabWidget->setVisible(false);
    mainLayout->addWidget(m_categoryTabWidget);
    
    // Scale cards scroll area
    m_scaleCardsScrollArea = new QScrollArea(this);
    m_scaleCardsScrollArea->setWidgetResizable(true);
    m_scaleCardsScrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_scaleCardsScrollArea->setStyleSheet(
        "QScrollArea {"
        "  border: none;"
        "  background: transparent;"
        "}"
        "QScrollBar:vertical {"
        "  width: 8px;"
        "  background: #f0f0f0;"
        "  border-radius: 4px;"
        "}"
        "QScrollBar::handle:vertical {"
        "  background: #c0c0c0;"
        "  border-radius: 4px;"
        "}"
    );
    
    m_scaleCardsContainer = new QWidget();
    m_scaleCardsLayout = new QGridLayout(m_scaleCardsContainer);
    m_scaleCardsLayout->setContentsMargins(0, 0, 0, 0);
    m_scaleCardsLayout->setSpacing(15);
    
    m_scaleCardsScrollArea->setWidget(m_scaleCardsContainer);
    m_scaleCardsScrollArea->setVisible(false);
    mainLayout->addWidget(m_scaleCardsScrollArea);
    
    // ... rest of the existing UI setup (question label, options, etc.)
    // This part remains largely the same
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
                        self->categorizeScales(scales);
                        self->updateCategoryTabs();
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

void AssessmentPage::categorizeScales(const QJsonArray& scales) {
    m_scalesByCategory.clear();
    
    for (const auto& scaleValue : scales) {
        QJsonObject scale = scaleValue.toObject();
        QString category = scale["category"].toString("情绪类");
        m_scalesByCategory[category].append(scale);
    }
}

void AssessmentPage::updateCategoryTabs() {
    // Clear existing tabs
    QLayoutItem* child;
    while ((child = m_categoryTabLayout->takeAt(0)) != nullptr) {
        delete child->widget();
        delete child;
    }
    m_categoryTabButtons.clear();
    
    // Add "全部" tab
    auto* allTabBtn = new QPushButton("全部");
    allTabBtn->setCheckable(true);
    allTabBtn->setChecked(true);
    allTabBtn->setStyleSheet(
        "QPushButton {"
        "  background: #4A90D9;"
        "  color: white;"
        "  border: none;"
        "  border-radius: 16px;"
        "  padding: 8px 16px;"
        "  font-size: 14px;"
        "}"
        "QPushButton:checked { background: #357ABD; }"
        "QPushButton:hover { background: #357ABD; }"
    );
    connect(allTabBtn, &QPushButton::clicked, [this]() {
        onCategoryTabClicked("全部");
    });
    m_categoryTabLayout->addWidget(allTabBtn);
    m_categoryTabButtons["全部"] = allTabBtn;
    
    // Add category tabs
    QStringList categories = m_scalesByCategory.keys();
    for (const QString& category : categories) {
        auto* tabBtn = new QPushButton(QString("%1 %2").arg(getCategoryIcon(category)).arg(category));
        tabBtn->setCheckable(true);
        tabBtn->setStyleSheet(
            "QPushButton {"
            "  background: #f0f0f0;"
            "  color: #333;"
            "  border: none;"
            "  border-radius: 16px;"
            "  padding: 8px 16px;"
            "  font-size: 14px;"
            "}"
            "QPushButton:checked { background: #4A90D9; color: white; }"
            "QPushButton:hover { background: #e0e0e0; }"
        );
        
        QString categoryCopy = category;
        connect(tabBtn, &QPushButton::clicked, [this, categoryCopy]() {
            onCategoryTabClicked(categoryCopy);
        });
        
        m_categoryTabLayout->addWidget(tabBtn);
        m_categoryTabButtons[category] = tabBtn;
    }
    
    m_categoryTabLayout->addStretch();
    m_categoryTabWidget->setVisible(true);
}

void AssessmentPage::showScaleSelection(const QJsonArray& scales) {
    // Hide question UI elements
    m_questionLabel->setVisible(false);
    m_optionsContainer->setVisible(false);
    m_nextButton->setVisible(false);
    m_cancelButton->setVisible(false);
    m_progressLabel->setVisible(false);
    m_resultWidget->setVisible(false);
    
    // Show scale cards area
    m_scaleCardsScrollArea->setVisible(true);
    
    // Display all scales initially
    displayScalesByCategory("全部");
    
    m_titleLabel->setText("心理测评 - 选择量表");
}

void AssessmentPage::displayScalesByCategory(const QString& category) {
    // Clear existing cards
    QLayoutItem* child;
    while ((child = m_scaleCardsLayout->takeAt(0)) != nullptr) {
        delete child->widget();
        delete child;
    }
    
    // Get scales to display
    QVector<QJsonObject> scalesToShow;
    if (category == "全部") {
        for (const auto& scaleValue : m_availableScales) {
            scalesToShow.append(scaleValue.toObject());
        }
    } else {
        scalesToShow = m_scalesByCategory[category];
    }
    
    // Create scale cards
    int row = 0;
    int col = 0;
    int maxCols = 3;  // 3 cards per row
    
    for (const auto& scale : scalesToShow) {
        auto* cardWidget = new ScaleCardWidget(scale, m_scaleCardsContainer);
        connect(cardWidget, &ScaleCardWidget::scaleSelected, 
                this, &AssessmentPage::onScaleCardSelected);
        
        m_scaleCardsLayout->addWidget(cardWidget, row, col);
        
        col++;
        if (col >= maxCols) {
            col = 0;
            row++;
        }
    }
    
    // Add stretch to prevent cards from stretching vertically
    m_scaleCardsLayout->setRowStretch(row + 1, 1);
}

void AssessmentPage::onCategoryTabClicked(const QString& category) {
    // Update tab button states
    for (auto it = m_categoryTabButtons.begin(); it != m_categoryTabButtons.end(); ++it) {
        it.value()->setChecked(it.key() == category);
    }
    
    m_currentCategory = category;
    displayScalesByCategory(category);
}

void AssessmentPage::onScaleCardSelected(int scaleId) {
    // Hide scale selection UI
    m_scaleCardsScrollArea->setVisible(false);
    m_categoryTabWidget->setVisible(false);
    
    // Show question UI
    m_questionLabel->setVisible(true);
    m_optionsContainer->setVisible(true);
    m_nextButton->setVisible(true);
    m_cancelButton->setVisible(true);
    m_progressLabel->setVisible(true);
    
    // Load scale detail
    loadScaleDetail(scaleId);
}

QString AssessmentPage::getCategoryIcon(const QString& category) {
    QMap<QString, QString> icons = {
        {"情绪类", "😊"},
        {"人格类", "🧠"},
        {"压力与应对类", "⚡"},
        {"自尊与自我概念类", "💪"},
        {"睡眠与生理类", "😴"},
        {"创伤与应激类", "🛡️"},
        {"社会关系类", "👥"},
        {"成瘾类", "⚠️"},
        {"进食与身体意象类", "🍽️"},
        {"全部", "📊"}
    };
    return icons.value(category, "📊");
}

// ... rest of the existing methods (loadScaleDetail, displayQuestion, etc.)
// These methods remain largely unchanged
