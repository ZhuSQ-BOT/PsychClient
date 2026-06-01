#ifndef PROFILE_PAGE_H
#define PROFILE_PAGE_H

#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QLineEdit>
#include <QTextEdit>
#include <QCheckBox>
#include <QStackedWidget>
#include <QVector>

struct UserProfile {
    int userId = 0;
    QString username;
    QString role;
    QString nickname;
    QString phone;
    QString email;
    QString bio;
    QString joinDate;
    int assessmentCount = 0;
    int appointmentCount = 0;
    int postCount = 0;
    int replyCount = 0;      // API 返回字段名：replyCount
    int messageCount = 0;    // API 返回字段名：messageCount
};

class ProfilePage : public QWidget {
    Q_OBJECT

signals:
    void logoutRequested();

public:
    explicit ProfilePage(QWidget* parent = nullptr);
    ~ProfilePage() override = default;

    void loadData();
    void loadStats();

    // Widget accessors for testing
    QStackedWidget* viewStack() const { return m_viewStack; }
    QLabel* usernameLabel() const { return m_usernameLabel; }
    QLabel* roleLabel() const { return m_roleLabel; }
    QLabel* statsLabel() const { return m_statsLabel; }
    QPushButton* editButton() const { return m_editButton; }
    QPushButton* saveButton() const { return m_saveButton; }
    QPushButton* cancelButton() const { return m_cancelButton; }
    QLineEdit* nicknameEdit() const { return m_nicknameEdit; }
    QLineEdit* phoneEdit() const { return m_phoneEdit; }
    QLineEdit* emailEdit() const { return m_emailEdit; }
    QTextEdit* bioEdit() const { return m_bioEdit; }
    QCheckBox* notifyCheckBox() const { return m_notifyCheckBox; }
    QPushButton* changePasswordButton() const { return m_changePasswordButton; }
    QPushButton* logoutButton() const { return m_logoutButton; }
    QLineEdit* oldPasswordEdit() const { return m_oldPasswordEdit; }
    QLineEdit* newPasswordEdit() const { return m_newPasswordEdit; }

    UserProfile profile() const { return m_profile; }
    bool isNotificationEnabled() const { return m_notifyEnabled; }

    void updateProfile(const QString& nickname, const QString& phone,
                       const QString& email, const QString& bio);
    void changePassword(const QString& oldPassword, const QString& newPassword);
    void setNotificationEnabled(bool enabled);

private slots:
    void onEditClicked();
    void onSaveClicked();
    void onCancelClicked();
    void onChangePasswordClicked();
    void onLogoutClicked();

private:
    void setupUi();
    void setupProfileView();
    void setupEditView();
    void refreshProfileView();

    UserProfile m_profile;
    bool m_notifyEnabled = true;

    QStackedWidget* m_viewStack;

    // Profile view (index 0)
    QLabel* m_usernameLabel;
    QLabel* m_roleLabel;
    QLabel* m_joinDateLabel;
    QLabel* m_statsLabel;
    QLabel* m_bioDisplay;
    QPushButton* m_editButton;
    QPushButton* m_changePasswordButton;
    QPushButton* m_logoutButton;
    QCheckBox* m_notifyCheckBox;
    QLineEdit* m_oldPasswordEdit;
    QLineEdit* m_newPasswordEdit;

    // Edit view (index 1)
    QLineEdit* m_nicknameEdit;
    QLineEdit* m_phoneEdit;
    QLineEdit* m_emailEdit;
    QTextEdit* m_bioEdit;
    QPushButton* m_saveButton;
    QPushButton* m_cancelButton;
};

#endif // PROFILE_PAGE_H
