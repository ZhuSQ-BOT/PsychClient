#include "ui/profile_page.h"
#include "network/tcp_client.h"
#include "protocol.h"
#include "message.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QJsonObject>
#include <QJsonArray>
#include <QMessageBox>
#include <QFile>
#include <QTextStream>
#include <QDateTime>
#include <QPushButton>
#include "utils/auth_manager.h"

ProfilePage::ProfilePage(QWidget* parent) : QWidget(parent), m_notifyEnabled(true) {
    setupUi();
}

void ProfilePage::setupUi() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->setSpacing(10);

    m_viewStack = new QStackedWidget();

    setupProfileView();
    setupEditView();

    mainLayout->addWidget(m_viewStack, 1);
}

void ProfilePage::setupProfileView() {
    auto* profileWidget = new QWidget();
    auto* layout = new QVBoxLayout(profileWidget);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(10);

    auto* titleLabel = new QLabel("个人中心");
    titleLabel->setStyleSheet("font-size: 18px; font-weight: bold; color: #1a237e;");
    layout->addWidget(titleLabel);

    // User info card
    auto* infoGroup = new QGroupBox("用户信息");
    infoGroup->setStyleSheet(
        "QGroupBox { font-weight: bold; border: 1px solid #ddd; border-radius: 4px; "
        "margin-top: 10px; padding-top: 15px; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 10px; padding: 0 5px; }"
    );
    auto* infoLayout = new QVBoxLayout(infoGroup);

    m_usernameLabel = new QLabel();
    m_usernameLabel->setStyleSheet("font-size: 16px; font-weight: bold; color: #1a237e;");
    infoLayout->addWidget(m_usernameLabel);

    m_roleLabel = new QLabel();
    m_roleLabel->setStyleSheet("color: #666;");
    infoLayout->addWidget(m_roleLabel);

    m_joinDateLabel = new QLabel();
    m_joinDateLabel->setStyleSheet("color: #999; font-size: 12px;");
    infoLayout->addWidget(m_joinDateLabel);

    layout->addWidget(infoGroup);

    // Stats card
    auto* statsGroup = new QGroupBox("活动统计");
    statsGroup->setStyleSheet(infoGroup->styleSheet());
    auto* statsLayout = new QVBoxLayout(statsGroup);

    m_statsLabel = new QLabel();
    m_statsLabel->setStyleSheet("font-size: 13px; line-height: 1.5;");
    statsLayout->addWidget(m_statsLabel);

    layout->addWidget(statsGroup);

    // Bio display
    auto* bioGroup = new QGroupBox("个人简介");
    bioGroup->setStyleSheet(infoGroup->styleSheet());
    auto* bioLayout = new QVBoxLayout(bioGroup);

    m_bioDisplay = new QLabel("暂无简介");
    m_bioDisplay->setWordWrap(true);
    m_bioDisplay->setStyleSheet("color: #555;");
    bioLayout->addWidget(m_bioDisplay);

    layout->addWidget(bioGroup);

    // Settings
    auto* settingsGroup = new QGroupBox("设置");
    settingsGroup->setStyleSheet(infoGroup->styleSheet());
    auto* settingsLayout = new QVBoxLayout(settingsGroup);

    m_notifyCheckBox = new QCheckBox("启用通知");
    m_notifyCheckBox->setChecked(true);
    m_notifyCheckBox->setStyleSheet("font-size: 13px;");
    settingsLayout->addWidget(m_notifyCheckBox);

    connect(m_notifyCheckBox, &QCheckBox::toggled, this, [this](bool checked) {
        m_notifyEnabled = checked;
    });

    layout->addWidget(settingsGroup);

    // Change password section
    auto* passwordGroup = new QGroupBox("修改密码");
    passwordGroup->setStyleSheet(infoGroup->styleSheet());
    auto* passwordLayout = new QVBoxLayout(passwordGroup);

    m_oldPasswordEdit = new QLineEdit();
    m_oldPasswordEdit->setPlaceholderText("当前密码");
    m_oldPasswordEdit->setEchoMode(QLineEdit::Password);
    passwordLayout->addWidget(m_oldPasswordEdit);

    m_newPasswordEdit = new QLineEdit();
    m_newPasswordEdit->setPlaceholderText("新密码（至少6位）");
    m_newPasswordEdit->setEchoMode(QLineEdit::Password);
    passwordLayout->addWidget(m_newPasswordEdit);

    m_changePasswordButton = new QPushButton("修改密码");
    m_changePasswordButton->setStyleSheet(
        "QPushButton { background-color: #ff9800; color: white; padding: 8px; "
        "border-radius: 4px; font-weight: bold; }"
        "QPushButton:hover { background-color: #f57c00; }"
    );
    passwordLayout->addWidget(m_changePasswordButton);

    layout->addWidget(passwordGroup);

    // Edit button
    m_editButton = new QPushButton("编辑资料");
    m_editButton->setStyleSheet(
        "QPushButton { background-color: #1a237e; color: white; padding: 10px; "
        "border-radius: 4px; font-weight: bold; font-size: 14px; }"
        "QPushButton:hover { background-color: #283593; }"
    );
    layout->addWidget(m_editButton);

    // Logout button
    m_logoutButton = new QPushButton("退出登录");
    m_logoutButton->setStyleSheet(
        "QPushButton { background-color: #e0e0e0; color: #333; padding: 10px; "
        "border-radius: 4px; font-size: 14px; }"
        "QPushButton:hover { background-color: #c0c0c0; }"
    );
    layout->addWidget(m_logoutButton);

    layout->addStretch();

    connect(m_editButton, &QPushButton::clicked, this, &ProfilePage::onEditClicked);
    connect(m_changePasswordButton, &QPushButton::clicked,
            this, &ProfilePage::onChangePasswordClicked);
    connect(m_logoutButton, &QPushButton::clicked, this, &ProfilePage::onLogoutClicked);

    m_viewStack->addWidget(profileWidget);
}

void ProfilePage::setupEditView() {
    auto* editWidget = new QWidget();
    auto* layout = new QVBoxLayout(editWidget);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(10);

    auto* titleLabel = new QLabel("编辑资料");
    titleLabel->setStyleSheet("font-size: 18px; font-weight: bold; color: #1a237e;");
    layout->addWidget(titleLabel);

    // Nickname
    layout->addWidget(new QLabel("昵称"));
    m_nicknameEdit = new QLineEdit();
    m_nicknameEdit->setStyleSheet(
        "QLineEdit { padding: 8px; border: 1px solid #ddd; border-radius: 4px; }"
        "QLineEdit:focus { border-color: #1a237e; }"
    );
    layout->addWidget(m_nicknameEdit);

    // Phone
    layout->addWidget(new QLabel("电话"));
    m_phoneEdit = new QLineEdit();
    m_phoneEdit->setStyleSheet(m_nicknameEdit->styleSheet());
    layout->addWidget(m_phoneEdit);

    // Email
    layout->addWidget(new QLabel("邮箱"));
    m_emailEdit = new QLineEdit();
    m_emailEdit->setStyleSheet(m_nicknameEdit->styleSheet());
    layout->addWidget(m_emailEdit);

    // Bio
    layout->addWidget(new QLabel("个人简介"));
    m_bioEdit = new QTextEdit();
    m_bioEdit->setMaximumHeight(120);
    m_bioEdit->setStyleSheet(
        "QTextEdit { padding: 8px; border: 1px solid #ddd; border-radius: 4px; }"
        "QTextEdit:focus { border-color: #1a237e; }"
    );
    layout->addWidget(m_bioEdit);

    // Buttons
    auto* buttonLayout = new QHBoxLayout();

    m_cancelButton = new QPushButton("取消");
    m_cancelButton->setStyleSheet(
        "QPushButton { padding: 10px; border: 1px solid #ddd; border-radius: 4px; color: #666; }"
        "QPushButton:hover { background-color: #f5f5f5; }"
    );
    buttonLayout->addWidget(m_cancelButton);

    m_saveButton = new QPushButton("保存");
    m_saveButton->setStyleSheet(
        "QPushButton { background-color: #1a237e; color: white; padding: 10px 20px; "
        "border-radius: 4px; font-weight: bold; }"
        "QPushButton:hover { background-color: #283593; }"
    );
    buttonLayout->addWidget(m_saveButton);

    layout->addLayout(buttonLayout);
    layout->addStretch();

    connect(m_saveButton, &QPushButton::clicked, this, &ProfilePage::onSaveClicked);
    connect(m_cancelButton, &QPushButton::clicked, this, &ProfilePage::onCancelClicked);

    m_viewStack->addWidget(editWidget);
}

void ProfilePage::loadData() {
    // GET_PROFILE_REQUEST (150) - get current user profile
    QJsonObject payload;
    auto* self = this;
    TcpClient::instance().send(
        Message(Protocol::MessageType::GET_PROFILE_REQUEST, 0, payload),
        [self](const Message& response) {
            QJsonObject resp = response.payload();
            if (resp["code"].toInt() == 0) {
                QJsonObject profile = resp["data"].toObject()["profile"].toObject();
                self->m_profile.userId     = profile["userId"].toInt();
                self->m_profile.username  = profile["username"].toString();
                self->m_profile.nickname  = profile["nickname"].toString();
                self->m_profile.email     = profile["email"].toString();
                self->m_profile.phone     = profile["phone"].toString();
                self->m_profile.role      = profile["role"].toString();
                self->m_profile.bio       = profile["bio"].toString();
                self->m_profile.joinDate  = profile["createdAt"].toString();
            } else {
                qWarning() << "[ProfilePage] GET_PROFILE failed:" << resp["message"].toString();
            }
            QMetaObject::invokeMethod(self, &ProfilePage::refreshProfileView, Qt::QueuedConnection);
        }
    );

    loadStats();
}

void ProfilePage::loadStats() {
    // GET_USER_STATS_REQUEST (156)
    QJsonObject payload;
    auto* self = this;
    TcpClient::instance().send(
        Message(Protocol::MessageType::GET_USER_STATS_REQUEST, 0, payload),
        [self](const Message& response) {
            QJsonObject resp = response.payload();
            if (resp["code"].toInt() == 0) {
                QJsonObject data = resp["data"].toObject();
                self->m_profile.assessmentCount = data["assessmentCount"].toInt();
                self->m_profile.appointmentCount = data["appointmentCount"].toInt();
                self->m_profile.postCount       = data["postCount"].toInt();
                self->m_profile.replyCount     = data["replyCount"].toInt();
                self->m_profile.messageCount   = data["messageCount"].toInt();
                QMetaObject::invokeMethod(self, &ProfilePage::refreshProfileView, Qt::QueuedConnection);
            }
        }
    );
}

void ProfilePage::refreshProfileView() {
    m_usernameLabel->setText(m_profile.username);

    QString roleText;
    if (m_profile.role == "admin")       roleText = "管理员";
    else if (m_profile.role == "counselor") roleText = "咨询师";
    else                                  roleText = "普通用户";

    m_roleLabel->setText(QString("角色: %1").arg(roleText));

    if (!m_profile.joinDate.isEmpty()) {
        m_joinDateLabel->setText(QString("加入时间: %1").arg(m_profile.joinDate));
    }

    m_statsLabel->setText(QString(
        "测评次数: %1\n预约次数: %2\n发帖数: %3\n回复数: %4\n消息数: %5")
        .arg(m_profile.assessmentCount)
        .arg(m_profile.appointmentCount)
        .arg(m_profile.postCount)
        .arg(m_profile.replyCount)
        .arg(m_profile.messageCount));

    m_bioDisplay->setText(m_profile.bio.isEmpty() ? "暂无简介" : m_profile.bio);
}

void ProfilePage::updateProfile(const QString& nickname, const QString& phone,
                               const QString& email, const QString& bio) {
    QString trimmedNickname = nickname.trimmed();
    if (trimmedNickname.isEmpty()) {
        QMessageBox::warning(this, "错误", "昵称不能为空");
        return;
    }

    QJsonObject payload;
    payload["nickname"] = trimmedNickname;
    payload["phone"]      = phone.trimmed();
    payload["email"]      = email.trimmed();
    payload["bio"]        = bio.trimmed();

    auto* self = this;
    TcpClient::instance().send(
        Message(Protocol::MessageType::UPDATE_PROFILE_REQUEST, 0, payload),
        [self](const Message& response) {
            QJsonObject resp = response.payload();
            if (resp["code"].toInt() == 0) {
                self->m_profile.nickname = self->m_nicknameEdit->text().trimmed();
                self->m_profile.phone    = self->m_phoneEdit->text().trimmed();
                self->m_profile.email    = self->m_emailEdit->text().trimmed();
                self->m_profile.bio      = self->m_bioEdit->toPlainText().trimmed();
                TcpClient::instance().setNickname(self->m_profile.nickname);
                QMetaObject::invokeMethod(self, &ProfilePage::refreshProfileView, Qt::QueuedConnection);
                QMessageBox::information(self, "成功", "资料更新成功");
                self->m_viewStack->setCurrentIndex(0);
            } else {
                QMessageBox::warning(self, "失败", resp["message"].toString());
            }
        }
    );
}

void ProfilePage::changePassword(const QString& oldPassword, const QString& newPassword) {
    if (oldPassword.trimmed().isEmpty() || newPassword.trimmed().isEmpty()) {
        QMessageBox::warning(this, "错误", "密码不能为空");
        return;
    }

    if (newPassword.length() < 6) {
        QMessageBox::warning(this, "错误", "新密码长度至少为6个字符");
        return;
    }

    QJsonObject payload;
    payload["oldPassword"] = oldPassword;
    payload["newPassword"] = newPassword;

    auto* self = this;
    TcpClient::instance().send(
        Message(Protocol::MessageType::CHANGE_PASSWORD_REQUEST, 0, payload),
        [self](const Message& response) {
            QJsonObject resp = response.payload();
            if (resp["code"].toInt() == 0) {
                QMessageBox::information(self, "成功", "密码修改成功");
                self->m_oldPasswordEdit->clear();
                self->m_newPasswordEdit->clear();
            } else {
                QMessageBox::warning(self, "失败", resp["message"].toString());
            }
        }
    );
}

void ProfilePage::setNotificationEnabled(bool enabled) {
    m_notifyEnabled = enabled;
    m_notifyCheckBox->setChecked(enabled);
}

void ProfilePage::onEditClicked() {
    m_nicknameEdit->setText(m_profile.nickname);
    m_phoneEdit->setText(m_profile.phone);
    m_emailEdit->setText(m_profile.email);
    m_bioEdit->setPlainText(m_profile.bio);
    m_viewStack->setCurrentIndex(1);
}

void ProfilePage::onSaveClicked() {
    // 先发送更新请求，成功后由 updateProfile 的回调切换视图
    updateProfile(m_nicknameEdit->text(), m_phoneEdit->text(),
                  m_emailEdit->text(), m_bioEdit->toPlainText());
    // 注意：不在这里切换视图，由 updateProfile 回调处理
}

void ProfilePage::onCancelClicked() {
    m_viewStack->setCurrentIndex(0);
}

void ProfilePage::onChangePasswordClicked() {
    changePassword(m_oldPasswordEdit->text(), m_newPasswordEdit->text());
}

void ProfilePage::onLogoutClicked() {
    if (QMessageBox::question(this, "确认退出", "确定要退出登录吗？",
                                QMessageBox::Yes | QMessageBox::No) != QMessageBox::Yes) {
        return;
    }

    // ===== 正确顺序：先发请求（token 还在），再清本地 =====
    // 1. 先发 LOGOUT_REQUEST 给服务端（此时 token 还在内存里）
    if (TcpClient::instance().isConnected()) {
        QJsonObject payload;
        // 等服务端处理完（清除数据库 token）后，再清本地数据
        TcpClient::instance().send(
            Message(Protocol::MessageType::LOGOUT_REQUEST, 0, payload),
            [this](const Message& /*resp*/) {
                // 服务端已处理，现在清本地数据
                TcpClient::instance().clearSession();
                AuthManager::instance().clearCredentials();
                emit logoutRequested();
            }
        );
    } else {
        // 已断开连接，直接清本地数据
        TcpClient::instance().clearSession();
        AuthManager::instance().clearCredentials();
        emit logoutRequested();
    }
}
