#ifndef SCALE_MANAGER_DIALOG_H
#define SCALE_MANAGER_DIALOG_H

#include <QDialog>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QTextEdit>
#include <QSpinBox>

class ScaleManagerDialog : public QDialog {
    Q_OBJECT

public:
    explicit ScaleManagerDialog(QWidget* parent = nullptr);

private slots:
    void onAddScale();
    void onEditScale();
    void onDeleteScale();
    void onImportScale();
    void onRefresh();

private:
    void setupUi();
    void loadScales();

    QTableWidget* m_scaleTable;
    QPushButton* m_addBtn;
    QPushButton* m_editBtn;
    QPushButton* m_deleteBtn;
    QPushButton* m_importBtn;
    QPushButton* m_refreshBtn;
    QPushButton* m_closeBtn;
};

#endif // SCALE_MANAGER_DIALOG_H
