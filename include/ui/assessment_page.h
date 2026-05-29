#ifndef ASSESSMENT_PAGE_H
#define ASSESSMENT_PAGE_H

#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QRadioButton>
#include <QButtonGroup>
#include <QVBoxLayout>
#include <QVector>

struct QuestionOption {
    QString label;
    int value;
};

struct Question {
    int id;
    QString text;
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
    QList<QRadioButton*> optionButtons() const { return m_optionButtons; }

private slots:
    void onNextClicked();

private:
    void setupUi();
    void loadScaleDetail(int scaleId);
    void displayQuestion();
    void submitAssessment();
    void showResult();

    QVector<Question> m_questions;
    QVector<int> m_answers;
    int m_currentIndex = 0;
    int m_selectedAnswer = -1;
    bool m_completed = false;
    int m_currentScaleId = 0;
    qint64 m_startedAt = 0;

    // UI
    QLabel* m_titleLabel;
    QLabel* m_progressLabel;
    QLabel* m_questionLabel;
    QWidget* m_optionsContainer;
    QVBoxLayout* m_optionsLayout;
    QList<QRadioButton*> m_optionButtons;
    QButtonGroup* m_optionGroup;
    QPushButton* m_nextButton;
    QWidget* m_resultWidget;
    QLabel* m_resultLabel;
    QPushButton* m_retryButton;
};

#endif // ASSESSMENT_PAGE_H
