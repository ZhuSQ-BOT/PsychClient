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
    QList<QRadioButton*> optionButtons() const { return m_optionRadioButtons; }

protected:
    bool eventFilter(QObject* obj, QEvent* event) override;

private slots:
    void onNextClicked();
    void onCancelClicked();
    void onOpenScaleManager();

private:
    void setupUi();
    void showScaleSelection(const QJsonArray& scales);
    void loadScaleDetail(int scaleId);
    void displayQuestion();
    void submitAssessment();
    void showResult();
    void startAssessment();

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
    QProgressBar* m_progressBar;
    QLabel* m_questionLabel;
    QWidget* m_optionsContainer;
    QVBoxLayout* m_optionsLayout;
    QList<QWidget*> m_optionButtons;
    QList<QLabel*> m_optionLabels;
    QList<QRadioButton*> m_optionRadioButtons;
    QButtonGroup* m_optionGroup;
    QPushButton* m_nextButton;
    QPushButton* m_cancelButton;
    QPushButton* m_toolBtn;
    QWidget* m_resultWidget;
    QLabel* m_resultLabel;
    QPushButton* m_retryButton;
    
    // Scale selection
    QWidget* m_scaleSelectionWidget;
    QVBoxLayout* m_scaleSelectionLayout;
    QJsonArray m_availableScales;
};

#endif // ASSESSMENT_PAGE_H
