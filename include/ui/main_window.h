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

private:
    void setupUi();
    void setupSidebar();
    void setupPages();
    void updateUserInfo();

    // Sidebar
    QWidget* m_sidebar;
    QLabel* m_userInfoLabel;
    QLabel* m_roleLabel;
    QList<QPushButton*> m_navButtons;

    // Content
    QStackedWidget* m_contentStack;

    // Pages (forward declarations, implemented in separate files)
    QWidget* m_assessmentPage;
    QWidget* m_historyPage;
    QWidget* m_chatPage;
    QWidget* m_forumPage;
    QWidget* m_appointmentPage;
    QWidget* m_resourcePage;
    QWidget* m_profilePage;
    QWidget* m_counselorPage;  // 咨询师工作台（counselor / admin 可见）
    QWidget* m_adminPage;        // 管理后台（admin 可见）
};

#endif // MAIN_WINDOW_H
