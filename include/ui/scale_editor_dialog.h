#ifndef SCALE_EDITOR_DIALOG_H
#define SCALE_EDITOR_DIALOG_H

#include <QDialog>
#include <QLineEdit>
#include <QTextEdit>
#include <QComboBox>
#include <QListWidget>
#include <QPushButton>
#include <QTableWidget>
#include <QSpinBox>
#include <QCheckBox>
#include <QJsonArray>
#include <QJsonObject>
#include <QLabel>
#include <QStackedWidget>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QFormLayout>
#include <QGroupBox>

struct EditorQuestion {
    int id = 0;
    int number = 0;
    QString content;
    QJsonArray options;        // [{"label":"xxx","value":0}, ...]
    QJsonObject scoringRules;  // {"factors":["total"],"weights":[1]}
    bool reverseScored = false;
    bool isNew = true;
};

class ScaleEditorDialog : public QDialog {
    Q_OBJECT
public:
    explicit ScaleEditorDialog(QWidget* parent = nullptr);
    void setScaleData(const QJsonObject& scale);
    QJsonObject scaleData() const;

private slots:
    void onAddQuestion();
    void onRemoveQuestion();
    void onMoveUp();
    void onMoveDown();
    void onQuestionSelected(int row);
    void onQuestionContentChanged();
    void onAddOption();
    void onRemoveOption();
    void onOptionChanged(int row, int col);
    void onReverseScoredChanged(bool checked);
    void onPreviewScale();
    void onSave();

private:
    void setupUi();
    void loadQuestionsToEditor();
    void saveCurrentQuestion();
    void refreshQuestionList();

    // Scale metadata
    QLineEdit* m_nameEdit;
    QTextEdit* m_descEdit;
    QComboBox* m_categoryCombo;
    QComboBox* m_scoringCombo;

    // Question list
    QListWidget* m_questionList;
    QPushButton* m_addQuestionBtn;
    QPushButton* m_removeQuestionBtn;
    QPushButton* m_moveUpBtn;
    QPushButton* m_moveDownBtn;

    // Question editor
    QTextEdit* m_questionContentEdit;
    QCheckBox* m_reverseScoredCheck;
    QTableWidget* m_optionsTable;
    QPushButton* m_addOptionBtn;
    QPushButton* m_removeOptionBtn;
    QPushButton* m_previewBtn;
    QPushButton* m_saveBtn;

    // Data
    QVector<EditorQuestion> m_questions;
    int m_currentQuestionIndex = -1;
    int m_nextQuestionId = 100;
    bool m_inEditor = false; // track whether editing existing scale or creating new
};

#endif // SCALE_EDITOR_DIALOG_H
