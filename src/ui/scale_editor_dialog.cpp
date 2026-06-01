#include "ui/scale_editor_dialog.h"
#include <QMessageBox>
#include <QDialogButtonBox>
#include <QSplitter>
#include <QScrollArea>
#include <QHeaderView>
#include <QJsonDocument>

ScaleEditorDialog::ScaleEditorDialog(QWidget* parent) : QDialog(parent) {
    setWindowTitle("问卷编辑器");
    resize(1000, 700);
    setupUi();
    // Start with one empty question
    if (m_questions.isEmpty()) {
        onAddQuestion();
    }
}

void ScaleEditorDialog::setScaleData(const QJsonObject& scale) {
    m_inEditor = true;
    m_nameEdit->setText(scale["name"].toString());
    m_descEdit->setPlainText(scale["description"].toString());
    int catIdx = m_categoryCombo->findText(scale["category"].toString());
    if (catIdx >= 0) m_categoryCombo->setCurrentIndex(catIdx);
    int scorIdx = m_scoringCombo->findText(scale["scoringMethod"].toString());
    if (scorIdx >= 0) m_scoringCombo->setCurrentIndex(scorIdx);

    QJsonArray questions = scale["questions"].toArray();
    m_questions.clear();
    for (const auto& qVal : questions) {
        QJsonObject qObj = qVal.toObject();
        EditorQuestion eq;
        eq.id = qObj["id"].toInt();
        eq.number = qObj["questionNumber"].toInt();
        eq.content = qObj["content"].toString();
        eq.options = qObj["options"].toArray();
        eq.scoringRules = qObj["scoringRules"].toObject();
        eq.reverseScored = qObj["reverseScored"].toBool();
        eq.isNew = false;
        m_questions.append(eq);
    }
    refreshQuestionList();
}

QJsonObject ScaleEditorDialog::scaleData() const {
    QJsonObject scale;
    scale["name"] = m_nameEdit->text().trimmed();
    scale["description"] = m_descEdit->toPlainText().trimmed();
    scale["category"] = m_categoryCombo->currentText();
    scale["scoringMethod"] = m_scoringCombo->currentText();
    scale["totalQuestions"] = m_questions.size();

    QJsonArray questions;
    for (int i = 0; i < m_questions.size(); ++i) {
        const auto& eq = m_questions[i];
        QJsonObject qObj;
        qObj["questionNumber"] = i + 1;
        qObj["content"] = eq.content;
        qObj["options"] = eq.options;
        qObj["scoringRules"] = eq.scoringRules;
        qObj["reverseScored"] = eq.reverseScored;
        if (!eq.isNew) qObj["id"] = eq.id;
        questions.append(qObj);
    }
    scale["questions"] = questions;
    return scale;
}

void ScaleEditorDialog::setupUi() {
    auto* mainLayout = new QVBoxLayout(this);

    // --- Top: Scale Metadata ---
    auto* metaGroup = new QGroupBox("量表信息");
    auto* metaLayout = new QFormLayout(metaGroup);
    m_nameEdit = new QLineEdit();
    m_nameEdit->setPlaceholderText("输入量表名称，例如：SCL-90 症状自评量表");
    metaLayout->addRow("量表名称：", m_nameEdit);

    m_descEdit = new QTextEdit();
    m_descEdit->setMaximumHeight(60);
    m_descEdit->setPlaceholderText("量表描述（可选）");
    metaLayout->addRow("描述：", m_descEdit);

    m_categoryCombo = new QComboBox();
    m_categoryCombo->addItems({"depression", "anxiety", "stress", "personality", "general", "self_help"});
    metaLayout->addRow("分类：", m_categoryCombo);

    m_scoringCombo = new QComboBox();
    m_scoringCombo->addItems({"sum", "average", "factor"});
    metaLayout->addRow("计分方式：", m_scoringCombo);

    mainLayout->addWidget(metaGroup);

    // --- Bottom: Splitter (Question List | Question Editor) ---
    auto* splitter = new QSplitter(Qt::Horizontal);

    // Left: Question list panel
    auto* leftPanel = new QWidget();
    auto* leftLayout = new QVBoxLayout(leftPanel);
    leftLayout->setContentsMargins(0, 0, 0, 0);
    m_questionList = new QListWidget();
    m_questionList->setMinimumWidth(200);
    m_questionList->setStyleSheet(
        "QListWidget { border: 1px solid #ddd; border-radius: 4px; }"
        "QListWidget::item { padding: 6px; }"
        "QListWidget::item:selected { background-color: #e3f2fd; }"
    );
    leftLayout->addWidget(new QLabel("题目列表"));
    leftLayout->addWidget(m_questionList);

    auto* listBtnLayout = new QHBoxLayout();
    m_addQuestionBtn = new QPushButton("+ 添加题目");
    m_removeQuestionBtn = new QPushButton("删除");
    m_moveUpBtn = new QPushButton("上移");
    m_moveDownBtn = new QPushButton("下移");

    for (auto* btn : {m_addQuestionBtn, m_removeQuestionBtn, m_moveUpBtn, m_moveDownBtn}) {
        btn->setStyleSheet("QPushButton { padding: 5px 10px; border-radius: 3px; }");
    }
    m_addQuestionBtn->setStyleSheet(m_addQuestionBtn->styleSheet() +
        "QPushButton { background: #1a237e; color: white; } QPushButton:hover { background: #283593; }");

    listBtnLayout->addWidget(m_addQuestionBtn);
    listBtnLayout->addWidget(m_removeQuestionBtn);
    listBtnLayout->addWidget(m_moveUpBtn);
    listBtnLayout->addWidget(m_moveDownBtn);
    leftLayout->addLayout(listBtnLayout);
    splitter->addWidget(leftPanel);

    // Right: Question editor
    auto* rightPanel = new QWidget();
    auto* rightLayout = new QVBoxLayout(rightPanel);
    rightLayout->setContentsMargins(0, 0, 0, 0);

    auto* editorLabel = new QLabel("题目编辑");
    editorLabel->setStyleSheet("font-weight: bold; color: #1a237e; font-size: 14px;");
    rightLayout->addWidget(editorLabel);

    // Question content
    m_questionContentEdit = new QTextEdit();
    m_questionContentEdit->setMaximumHeight(80);
    m_questionContentEdit->setPlaceholderText("输入题目内容，例如：做事时提不起劲或没有兴趣");
    rightLayout->addWidget(new QLabel("题目内容："));
    rightLayout->addWidget(m_questionContentEdit);

    m_reverseScoredCheck = new QCheckBox("反向计分（高分=低症状）");
    rightLayout->addWidget(m_reverseScoredCheck);

    // Options table
    rightLayout->addWidget(new QLabel("选项设置（双击编辑）："));
    m_optionsTable = new QTableWidget();
    m_optionsTable->setColumnCount(3);
    m_optionsTable->setHorizontalHeaderLabels({"选项文字", "分值", ""});
    m_optionsTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_optionsTable->horizontalHeader()->setStretchLastSection(true);
    m_optionsTable->setColumnWidth(0, 250);
    m_optionsTable->setColumnWidth(1, 80);
    rightLayout->addWidget(m_optionsTable);

    auto* optionBtnLayout = new QHBoxLayout();
    m_addOptionBtn = new QPushButton("+ 添加选项");
    m_removeOptionBtn = new QPushButton("删除选项");
    for (auto* btn : {m_addOptionBtn, m_removeOptionBtn}) {
        btn->setStyleSheet("QPushButton { padding: 5px 10px; border-radius: 3px; }");
    }
    m_addOptionBtn->setStyleSheet(m_addOptionBtn->styleSheet() +
        "QPushButton { background: #388e3c; color: white; } QPushButton:hover { background: #2e7d32; }");
    optionBtnLayout->addWidget(m_addOptionBtn);
    optionBtnLayout->addWidget(m_removeOptionBtn);
    optionBtnLayout->addStretch();

    // Preview button
    m_previewBtn = new QPushButton("预览问卷");
    m_previewBtn->setStyleSheet(
        "QPushButton { background: #ff9800; color: white; padding: 8px 16px; border-radius: 4px; font-weight: bold; }"
        "QPushButton:hover { background: #f57c00; }");
    optionBtnLayout->addWidget(m_previewBtn);
    rightLayout->addLayout(optionBtnLayout);
    splitter->addWidget(rightPanel);
    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 2);

    mainLayout->addWidget(splitter, 1);

    // --- Bottom: Save/Cancel ---
    auto* bottomLayout = new QHBoxLayout();
    m_saveBtn = new QPushButton("保存问卷");
    m_saveBtn->setStyleSheet(
        "QPushButton { background: #1a237e; color: white; padding: 10px 30px; border-radius: 4px; font-weight: bold; font-size: 14px; }"
        "QPushButton:hover { background: #283593; }");
    auto* cancelBtn = new QPushButton("取消");
    cancelBtn->setStyleSheet(
        "QPushButton { padding: 10px 20px; border: 1px solid #ddd; border-radius: 4px; color: #666; }"
        "QPushButton:hover { background: #f5f5f5; }");
    bottomLayout->addStretch();
    bottomLayout->addWidget(cancelBtn);
    bottomLayout->addWidget(m_saveBtn);
    mainLayout->addLayout(bottomLayout);

    // Connections
    connect(m_addQuestionBtn, &QPushButton::clicked, this, &ScaleEditorDialog::onAddQuestion);
    connect(m_removeQuestionBtn, &QPushButton::clicked, this, &ScaleEditorDialog::onRemoveQuestion);
    connect(m_moveUpBtn, &QPushButton::clicked, this, &ScaleEditorDialog::onMoveUp);
    connect(m_moveDownBtn, &QPushButton::clicked, this, &ScaleEditorDialog::onMoveDown);
    connect(m_questionList, &QListWidget::currentRowChanged, this, &ScaleEditorDialog::onQuestionSelected);
    connect(m_questionContentEdit, &QTextEdit::textChanged, this, &ScaleEditorDialog::onQuestionContentChanged);
    connect(m_addOptionBtn, &QPushButton::clicked, this, &ScaleEditorDialog::onAddOption);
    connect(m_removeOptionBtn, &QPushButton::clicked, this, &ScaleEditorDialog::onRemoveOption);
    connect(m_optionsTable, &QTableWidget::cellChanged, this, &ScaleEditorDialog::onOptionChanged);
    connect(m_reverseScoredCheck, &QCheckBox::toggled, this, &ScaleEditorDialog::onReverseScoredChanged);
    connect(m_previewBtn, &QPushButton::clicked, this, &ScaleEditorDialog::onPreviewScale);
    connect(m_saveBtn, &QPushButton::clicked, this, &ScaleEditorDialog::onSave);
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
}

void ScaleEditorDialog::onAddQuestion() {
    EditorQuestion eq;
    eq.id = m_nextQuestionId++;
    eq.number = m_questions.size() + 1;
    eq.content = "";
    eq.options = {
        QJsonObject{{"label","完全不会"},{"value",0}},
        QJsonObject{{"label","好几天"},{"value",1}},
        QJsonObject{{"label","一半以上的天数"},{"value",2}},
        QJsonObject{{"label","几乎每天"},{"value",3}}
    };
    eq.scoringRules = QJsonObject{{"factors", QJsonArray{"total"}}, {"weights", QJsonArray{1}}};
    eq.isNew = true;
    m_questions.append(eq);
    refreshQuestionList();
    m_questionList->setCurrentRow(m_questions.size() - 1);
}

void ScaleEditorDialog::onRemoveQuestion() {
    int row = m_questionList->currentRow();
    if (row < 0 || row >= m_questions.size()) return;
    m_questions.removeAt(row);
    for (int i = 0; i < m_questions.size(); ++i) m_questions[i].number = i + 1;
    m_currentQuestionIndex = -1;
    refreshQuestionList();
}

void ScaleEditorDialog::onMoveUp() {
    int row = m_questionList->currentRow();
    if (row <= 0) return;
    m_questions.swapItemsAt(row, row - 1);
    refreshQuestionList();
    m_questionList->setCurrentRow(row - 1);
}

void ScaleEditorDialog::onMoveDown() {
    int row = m_questionList->currentRow();
    if (row < 0 || row >= m_questions.size() - 1) return;
    m_questions.swapItemsAt(row, row + 1);
    refreshQuestionList();
    m_questionList->setCurrentRow(row + 1);
}

void ScaleEditorDialog::onQuestionSelected(int row) {
    saveCurrentQuestion();
    m_currentQuestionIndex = row;
    loadQuestionsToEditor();
}

void ScaleEditorDialog::loadQuestionsToEditor() {
    if (m_currentQuestionIndex < 0 || m_currentQuestionIndex >= m_questions.size()) {
        m_questionContentEdit->clear();
        m_optionsTable->setRowCount(0);
        return;
    }

    const auto& eq = m_questions[m_currentQuestionIndex];

    m_questionContentEdit->blockSignals(true);
    m_questionContentEdit->setPlainText(eq.content);
    m_questionContentEdit->blockSignals(false);

    m_reverseScoredCheck->blockSignals(true);
    m_reverseScoredCheck->setChecked(eq.reverseScored);
    m_reverseScoredCheck->blockSignals(false);

    m_optionsTable->blockSignals(true);
    m_optionsTable->setRowCount(eq.options.size());
    for (int i = 0; i < eq.options.size(); ++i) {
        auto opt = eq.options[i].toObject();
        m_optionsTable->setItem(i, 0, new QTableWidgetItem(opt["label"].toString()));
        m_optionsTable->setItem(i, 1, new QTableWidgetItem(QString::number(opt["value"].toInt())));
        auto* delCell = new QTableWidgetItem("");
        m_optionsTable->setItem(i, 2, delCell);
    }
    m_optionsTable->blockSignals(false);
}

void ScaleEditorDialog::saveCurrentQuestion() {
    if (m_currentQuestionIndex < 0 || m_currentQuestionIndex >= m_questions.size()) return;

    auto& eq = m_questions[m_currentQuestionIndex];
    eq.content = m_questionContentEdit->toPlainText().trimmed();
    eq.reverseScored = m_reverseScoredCheck->isChecked();

    QJsonArray opts;
    for (int i = 0; i < m_optionsTable->rowCount(); ++i) {
        auto* labelItem = m_optionsTable->item(i, 0);
        auto* valueItem = m_optionsTable->item(i, 1);
        if (!labelItem) continue;
        QString label = labelItem->text().trimmed();
        if (label.isEmpty()) continue;
        int value = valueItem ? valueItem->text().toInt() : i;
        opts.append(QJsonObject{{"label", label}, {"value", value}});
    }
    eq.options = opts;
    eq.scoringRules = QJsonObject{{"factors", QJsonArray{"total"}}, {"weights", QJsonArray{1}}};
}

void ScaleEditorDialog::onQuestionContentChanged() {
    saveCurrentQuestion();
    refreshQuestionList();
}

void ScaleEditorDialog::onAddOption() {
    if (m_currentQuestionIndex < 0) return;
    int newRow = m_optionsTable->rowCount();
    m_optionsTable->insertRow(newRow);
    m_optionsTable->setItem(newRow, 0, new QTableWidgetItem("新选项"));
    m_optionsTable->setItem(newRow, 1, new QTableWidgetItem(QString::number(newRow)));
    m_optionsTable->setItem(newRow, 2, new QTableWidgetItem(""));
    saveCurrentQuestion();
}

void ScaleEditorDialog::onRemoveOption() {
    int row = m_optionsTable->currentRow();
    if (row < 0) return;
    m_optionsTable->removeRow(row);
    saveCurrentQuestion();
}

void ScaleEditorDialog::onOptionChanged(int /*row*/, int /*col*/) {
    saveCurrentQuestion();
}

void ScaleEditorDialog::onReverseScoredChanged(bool /*checked*/) {
    saveCurrentQuestion();
}

void ScaleEditorDialog::onPreviewScale() {
    saveCurrentQuestion();

    // Build preview HTML
    QString html = "<html><body style='font-family: sans-serif; padding: 20px;'>";
    html += "<h2>" + m_nameEdit->text().toHtmlEscaped() + "</h2>";
    html += "<p style='color: #666;'>" + m_descEdit->toPlainText().toHtmlEscaped() + "</p>";
    html += "<p><b>分类：</b>" + m_categoryCombo->currentText() + " | <b>计分：</b>" + m_scoringCombo->currentText() + "</p>";
    html += "<hr>";

    for (int i = 0; i < m_questions.size(); ++i) {
        const auto& eq = m_questions[i];
        html += QString("<div style='margin-bottom: 20px;'><p><b>%1. %2</b>%3</p>")
            .arg(i + 1).arg(eq.content.toHtmlEscaped())
            .arg(eq.reverseScored ? " <span style='color:red'>(反向计分)</span>" : "");

        for (const auto& optVal : eq.options) {
            auto opt = optVal.toObject();
            html += QString("<input type='radio' disabled> %1 &nbsp;&nbsp;")
                .arg(opt["label"].toString().toHtmlEscaped());
        }
        html += "</div>";
    }
    html += "</body></html>";

    auto* preview = new QDialog(this);
    preview->setWindowTitle("问卷预览 - " + m_nameEdit->text());
    preview->resize(600, 500);
    auto* layout = new QVBoxLayout(preview);
    auto* textEdit = new QTextEdit();
    textEdit->setReadOnly(true);
    textEdit->setHtml(html);
    layout->addWidget(textEdit);
    auto* closeBtn = new QPushButton("关闭预览");
    layout->addWidget(closeBtn);
    connect(closeBtn, &QPushButton::clicked, preview, &QDialog::accept);
    preview->exec();
    preview->deleteLater();
}

void ScaleEditorDialog::onSave() {
    saveCurrentQuestion();

    // Validate
    if (m_nameEdit->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "提示", "请输入量表名称");
        return;
    }
    if (m_questions.isEmpty()) {
        QMessageBox::warning(this, "提示", "请至少添加一道题目");
        return;
    }
    for (int i = 0; i < m_questions.size(); ++i) {
        if (m_questions[i].content.trimmed().isEmpty()) {
            QMessageBox::warning(this, "提示",
                QString("第 %1 题内容不能为空").arg(i + 1));
            return;
        }
        if (m_questions[i].options.size() < 2) {
            QMessageBox::warning(this, "提示",
                QString("第 %1 题至少需要 2 个选项").arg(i + 1));
            return;
        }
    }

    accept();
}

void ScaleEditorDialog::refreshQuestionList() {
    m_questionList->blockSignals(true);
    int savedRow = m_questionList->currentRow();
    m_questionList->clear();

    for (int i = 0; i < m_questions.size(); ++i) {
        const auto& eq = m_questions[i];
        QString text = QString("第%1题: %2")
            .arg(i + 1).arg(eq.content.isEmpty() ? "(空)" : eq.content.left(30));
        auto* item = new QListWidgetItem(text);
        m_questionList->addItem(item);
    }

    if (savedRow >= 0 && savedRow < m_questions.size()) {
        m_questionList->setCurrentRow(savedRow);
    }

    m_questionList->blockSignals(false);
}
