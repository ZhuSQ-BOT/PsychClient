#ifndef MAIN_WINDOW_H
#define MAIN_WINDOW_H

#include <QMainWindow>
#include <QTabWidget>
#include <QLabel>
#include <QPushButton>
#include <QStackedWidget>

/**
 * @brief 主窗口
 *
 * 登录后显示的主界面，包含侧边栏导航和各功能模块页面。
 */
class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

private slots:
    void switchPage(int index);
    void onLogout();
    void onAssessmentRequestAiChat(const QString& context);

private:
    void setupUi();
    void setupSidebar();
    void setupPages();
    void updateUserInfo();

    // Sidebar
    QWidget* m_sidebar = nullptr;
    QLabel* m_userInfoLabel = nullptr;
    QLabel* m_roleLabel = nullptr;
    QList<QPushButton*> m_navButtons;

    // Content
    QStackedWidget* m_contentStack = nullptr;

    // Pages (forward declarations, implemented in separate files)
    QWidget* m_assessmentPage = nullptr;
    QWidget* m_historyPage = nullptr;
    QWidget* m_chatPage = nullptr;
    QWidget* m_forumPage = nullptr;
    QWidget* m_appointmentPage = nullptr;
    QWidget* m_resourcePage = nullptr;
    QWidget* m_profilePage = nullptr;
    QWidget* m_counselorPage = nullptr;
    QWidget* m_adminPage = nullptr;
};

#endif // MAIN_WINDOW_H
