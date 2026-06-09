#ifndef ASSESSMENT_PAGE_H
#define ASSESSMENT_PAGE_H

#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QRadioButton>
#include <QButtonGroup>
#include <QEvent>
#include <QVBoxLayout>
#include <QVector>
#include <QJsonArray>
#include <QHBoxLayout>
#include <QProgressBar>
#include <QScrollArea>
#include <QMap>
#include <QtCharts/QChartView>

QT_USE_NAMESPACE

struct QuestionOption {
    QString label;
    int value;
};

struct Question {
    int id;
    QString text;
    QString dimension;
    QVector<QuestionOption> options;
};

class AssessmentPage : public QWidget {
    Q_OBJECT

public:
    explicit AssessmentPage(QWidget* parent = nullptr);
    ~AssessmentPage() override = default;

    int currentIndex() const { return m_currentIndex; }
    int totalCount() const { return m_questions.size(); }
    bool isCompleted() const { return m_completed; }
    int selectedAnswer() const { return m_selectedAnswer; }

    void loadData();
    void resetAssessment();

    QLabel* titleLabel() const { return m_titleLabel; }
    QLabel* questionLabel() const { return m_questionLabel; }
    QLabel* progressLabel() const { return m_progressLabel; }
    QPushButton* nextButton() const { return m_nextButton; }
    QList<QRadioButton*> optionButtons() const { return m_optionRadioButtons; }

protected:
    bool eventFilter(QObject* obj, QEvent* event) override;

private slots:
    void onNextClicked();
    void onCancelClicked();
    void onOpenScaleManager();
    void onCategoryTabClicked(const QString& category);

signals:
    void requestAiChat(const QString& context);

private:
    void setupUi();
    void showScaleSelection(const QJsonArray& scales);
    void loadScaleDetail(int scaleId);
    void displayQuestion();
    void submitAssessment();
    void showResult();
    void startAssessment();
    void updateCategoryTabs();
    void displayScalesByCategory(const QString& category);

    QVector<Question> m_questions;
    QVector<int> m_answers;
    int m_currentIndex = 0;
    int m_selectedAnswer = -1;
    bool m_completed = false;
    int m_currentScaleId = 0;
    qint64 m_startedAt = 0;

    // UI
    QLabel* m_titleLabel = nullptr;
    QLabel* m_progressLabel = nullptr;
    QProgressBar* m_progressBar = nullptr;
    QLabel* m_questionLabel = nullptr;
    QWidget* m_optionsContainer = nullptr;
    QVBoxLayout* m_optionsLayout = nullptr;
    QList<QWidget*> m_optionButtons;
    QList<QLabel*> m_optionLabels;
    QList<QRadioButton*> m_optionRadioButtons;
    QButtonGroup* m_optionGroup = nullptr;
    QPushButton* m_nextButton = nullptr;
    QPushButton* m_cancelButton = nullptr;
    QPushButton* m_toolBtn = nullptr;
    QWidget* m_resultWidget = nullptr;
    QLabel* m_resultLabel = nullptr;
    QPushButton* m_retryButton = nullptr;
    QPushButton* m_aiChatButton = nullptr;
    QChartView* m_resultChartView = nullptr;
    QMap<QString, int> m_dimensionScores;
    
    // Scale selection
    QWidget* m_scaleSelectionWidget = nullptr;
    QVBoxLayout* m_scaleSelectionLayout = nullptr;
    QJsonArray m_availableScales;
    
    // Category tabs
    QWidget* m_categoryTabWidget = nullptr;
    QHBoxLayout* m_categoryTabLayout = nullptr;
    QMap<QString, QPushButton*> m_categoryTabButtons;
    QString m_currentCategory;
    
    // Scale cards area
    QScrollArea* m_scaleCardsScrollArea = nullptr;
    QWidget* m_scaleCardsContainer = nullptr;
    QGridLayout* m_scaleCardsLayout = nullptr;
    QMap<QString, QVector<QJsonObject>> m_scalesByCategory;
};

#endif // ASSESSMENT_PAGE_H
