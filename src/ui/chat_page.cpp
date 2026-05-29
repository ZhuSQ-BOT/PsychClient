#include "ui/chat_page.h"
#include "network/tcp_client.h"
#include "protocol.h"
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QSplitter>
#include <QLabel>
#include <QGroupBox>
#include <QFont>
#include <QTime>
#include <QDateTime>
#include <QJsonArray>
#include <QJsonObject>

ChatPage::ChatPage(QWidget* parent) : QWidget(parent) {
    setupUi();
    // Don't load data in constructor - will be called by MainWindow
}

void ChatPage::loadData() {
    // Request contact list from server
    QJsonObject payload;
    auto* self = this; // 避免lambda直接捕获this
    TcpClient::instance().send(
        Message(Protocol::MessageType::GET_CONTACTS_REQUEST, 0, payload),
        [self](const Message& response) {
            // 确保在UI线程处理
            QMetaObject::invokeMethod(self, [self, response]() {
                if (!self->isVisible()) return; // 页面已销毁
                
                QJsonObject resp = response.payload();
                if (resp["code"].toInt() == 0) {
                    self->m_contacts.clear();
                    QJsonArray contacts = resp["contacts"].toArray();
                    for (const auto& c : contacts) {
                        QJsonObject cObj = c.toObject();
                        ChatContact contact;
                        contact.userId = cObj["userId"].toInt();
                        contact.username = cObj["username"].toString();
                        contact.nickname = cObj["nickname"].toString();
                        contact.role = cObj["role"].toString();
                        contact.online = cObj["isOnline"].toBool();
                        contact.unreadCount = 0;
                        self->m_contacts.append(contact);
                    }
                    self->populateContacts();

                    // Auto-select first contact and load their messages
                    if (!self->m_contacts.isEmpty()) {
                        self->m_contactList->setCurrentRow(0);
                        self->onContactSelected(0);
                    }
                }
            }, Qt::QueuedConnection);
        }
    );
}

void ChatPage::loadMessageHistory(int contactId) {
    QJsonObject payload;
    payload["contactId"] = contactId;

    auto* self = this;
    TcpClient::instance().send(
        Message(Protocol::MessageType::GET_MESSAGE_HISTORY_REQUEST, 0, payload),
        [self, contactId](const Message& response) {
            QMetaObject::invokeMethod(self, [self, contactId, response]() {
                if (!self->isVisible()) return;
                
                QJsonObject resp = response.payload();
                if (resp["code"].toInt() == 0) {
                    QVector<ChatMessage> messages;
                    QJsonArray msgs = resp["messages"].toArray();
                    for (const auto& m : msgs) {
                        QJsonObject mObj = m.toObject();
                        ChatMessage msg;
                        msg.messageId = mObj["id"].toInt();
                        msg.senderId = mObj["senderId"].toInt();
                        msg.senderName = mObj["senderName"].toString();
                        msg.content = mObj["content"].toString();
                        msg.timestamp = mObj["createdAt"].toString();
                        msg.isRead = mObj["isRead"].toBool();
                        messages.append(msg);
                    }
                    self->m_conversations[contactId] = messages;
                    self->displayMessages();
                }
            }, Qt::QueuedConnection);
        }
    );
}

void ChatPage::setupUi() {
    auto* mainLayout = new QHBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    auto* splitter = new QSplitter(Qt::Horizontal);

    // === Left: Contact list ===
    auto* contactWidget = new QWidget();
    contactWidget->setMinimumWidth(220);
    contactWidget->setMaximumWidth(300);
    auto* contactLayout = new QVBoxLayout(contactWidget);
    contactLayout->setContentsMargins(10, 10, 10, 10);

    auto* contactTitle = new QLabel("联系人");
    contactTitle->setStyleSheet("font-size: 16px; font-weight: bold; color: #1a237e; padding: 5px;");
    contactLayout->addWidget(contactTitle);

    m_contactList = new QListWidget();
    m_contactList->setStyleSheet(
        "QListWidget { border: 1px solid #ddd; border-radius: 4px; } "
        "QListWidget::item { padding: 10px; border-bottom: 1px solid #f0f0f0; } "
        "QListWidget::item:selected { background-color: #e3f2fd; color: #1a237e; font-weight: bold; } "
        "QListWidget::item:hover { background-color: #f5f5f5; }"
    );
    contactLayout->addWidget(m_contactList);

    connect(m_contactList, &QListWidget::currentRowChanged, this, &ChatPage::onContactSelected);

    splitter->addWidget(contactWidget);

    // === Right: Chat area ===
    auto* chatWidget = new QWidget();
    auto* chatLayout = new QVBoxLayout(chatWidget);
    chatLayout->setContentsMargins(10, 10, 10, 10);
    chatLayout->setSpacing(10);

    // Message display area
    m_messageArea = new QTextEdit();
    m_messageArea->setReadOnly(true);
    m_messageArea->setStyleSheet(
        "QTextEdit { border: 1px solid #ddd; border-radius: 4px; "
        "background-color: #fafafa; padding: 10px; font-size: 13px; }"
    );
    chatLayout->addWidget(m_messageArea, 1);

    // Input area
    auto* inputLayout = new QHBoxLayout();
    inputLayout->setSpacing(8);

    m_inputEdit = new QLineEdit();
    m_inputEdit->setPlaceholderText("输入消息...");
    m_inputEdit->setMaxLength(2000);
    m_inputEdit->setStyleSheet(
        "QLineEdit { border: 1px solid #ddd; border-radius: 4px; "
        "padding: 8px 12px; font-size: 13px; }"
        "QLineEdit:focus { border-color: #1a237e; }"
    );
    inputLayout->addWidget(m_inputEdit, 1);

    m_sendButton = new QPushButton("发送");
    m_sendButton->setFixedSize(80, 36);
    m_sendButton->setStyleSheet(
        "QPushButton { background-color: #1a237e; color: white; font-size: 13px; "
        "border-radius: 4px; font-weight: bold; } "
        "QPushButton:hover { background-color: #283593; } "
        "QPushButton:disabled { background-color: #ccc; }"
    );
    inputLayout->addWidget(m_sendButton);

    chatLayout->addLayout(inputLayout);

    connect(m_sendButton, &QPushButton::clicked, this, &ChatPage::onSendMessage);
    connect(m_inputEdit, &QLineEdit::returnPressed, this, &ChatPage::onSendMessage);

    splitter->addWidget(chatWidget);
    splitter->setStretchFactor(0, 0);
    splitter->setStretchFactor(1, 1);

    mainLayout->addWidget(splitter);
}

void ChatPage::populateContacts() {
    m_contactList->clear();

    for (const auto& contact : m_contacts) {
        QString display = QString("%1 [%2]")
            .arg(contact.nickname.isEmpty() ? contact.username : contact.nickname)
            .arg(contact.role == "counselor" ? "咨询师" : "用户");

        if (contact.unreadCount > 0) {
            display += QString(" (%1)").arg(contact.unreadCount);
        }

        auto* item = new QListWidgetItem(display);

        // Online status indicator
        if (contact.online) {
            item->setForeground(QColor(76, 175, 80)); // green
        } else {
            item->setForeground(QColor(158, 158, 158)); // gray
        }

        item->setData(Qt::UserRole, contact.userId);
        m_contactList->addItem(item);
    }
}

void ChatPage::onContactSelected(int row) {
    if (row < 0 || row >= m_contacts.size()) return;

    const auto& contact = m_contacts[row];
    m_currentContactId = contact.userId;
    m_currentContactName = contact.nickname.isEmpty() ? contact.username : contact.nickname;

    // Clear unread
    for (auto& c : m_contacts) {
        if (c.userId == contact.userId) {
            c.unreadCount = 0;
            break;
        }
    }
    populateContacts();
    m_contactList->setCurrentRow(row);

    // Load message history for this contact
    loadMessageHistory(m_currentContactId);
}

void ChatPage::displayMessages() {
    m_messageArea->clear();

    if (m_currentContactId < 0) return;

    const auto& messages = m_conversations.value(m_currentContactId);
    for (const auto& msg : messages) {
        appendMessage(msg);
    }
}

void ChatPage::appendMessage(const ChatMessage& msg) {
    int myUserId = TcpClient::instance().currentUserId();
    bool isMe = (msg.senderId == myUserId);
    QString align = isMe ? "right" : "left";
    QString bgColor = isMe ? "#1a237e" : "#e0e0e0";
    QString textColor = isMe ? "white" : "#333";

    QString html = QString(
        "<div style='text-align: %1; margin: 8px 0;'>"
        "<span style='font-size: 11px; color: #999;'>%2 %3</span><br>"
        "<span style='background-color: %4; color: %5; padding: 8px 12px; "
        "border-radius: 8px; display: inline-block; max-width: 70%%;'>"
        "%6</span></div>"
    ).arg(align,
          msg.senderName.toHtmlEscaped(),
          msg.timestamp.toHtmlEscaped(),
          bgColor, textColor,
          msg.content.toHtmlEscaped());

    m_messageArea->append(html);
}

void ChatPage::onSendMessage() {
    QString text = m_inputEdit->text().trimmed();
    if (text.isEmpty() || text.length() > 2000 || m_currentContactId < 0) return;

    // Send message to server
    QJsonObject payload;
    payload["receiverId"] = m_currentContactId;
    payload["content"] = text;
    payload["timestamp"] = QDateTime::currentDateTime().toString(Qt::ISODate);

    auto* self = this;
    TcpClient::instance().send(
        Message(Protocol::MessageType::SEND_MESSAGE, 0, payload),
        [self, text](const Message& response) {
            QMetaObject::invokeMethod(self, [self, text, response]() {
                if (!self->isVisible()) return;
                
                QJsonObject resp = response.payload();
                if (resp["code"].toInt() == 0) {
                    // Message sent successfully, add to local conversation
                    ChatMessage msg;
                    msg.messageId = resp["messageId"].toInt();
                    msg.senderId = TcpClient::instance().currentUserId();
                    msg.senderName = TcpClient::instance().currentUsername();
                    msg.content = text;
                    msg.timestamp = QDateTime::currentDateTime().toString("hh:mm");
                    msg.isRead = true;

                    self->m_conversations[self->m_currentContactId].append(msg);
                    self->appendMessage(msg);
                    self->m_inputEdit->clear();
                }
            }, Qt::QueuedConnection);
        }
    );
}

int ChatPage::messageCount() const {
    if (m_currentContactId < 0) return 0;
    return m_conversations.value(m_currentContactId).size();
}

ChatMessage ChatPage::getMessage(int index) const {
    if (m_currentContactId < 0) return {};
    const auto& msgs = m_conversations.value(m_currentContactId);
    if (index < 0 || index >= msgs.size()) return {};
    return msgs[index];
}

int ChatPage::getUnreadCount(int contactId) const {
    for (const auto& c : m_contacts) {
        if (c.userId == contactId) return c.unreadCount;
    }
    return 0;
}

void ChatPage::handleIncomingMessage(const QJsonObject& data) {
    // 确保在UI线程处理
    QMetaObject::invokeMethod(this, [this, data]() {
        if (!isVisible()) return;
        
        // 服务器推送过来的新消息（RECEIVE_MESSAGE）
        ChatMessage msg;
        msg.messageId = data["messageId"].toInt();
        msg.senderId = data["senderId"].toInt();
        msg.senderName = data["senderName"].toString();
        msg.content = data["content"].toString();
        msg.timestamp = data["createdAt"].toString();
        msg.isRead = false;

        int senderId = msg.senderId;

        // 存入会话记录
        m_conversations[senderId].append(msg);

        // 更新未读计数
        for (auto& c : m_contacts) {
            if (c.userId == senderId) {
                c.unreadCount++;
                break;
            }
        }
        populateContacts();

        // 如果当前正在查看该联系人的消息，立即显示
        if (m_currentContactId == senderId) {
            appendMessage(msg);
        }
    }, Qt::QueuedConnection);
}

void ChatPage::handleOnlineStatusUpdate(const QJsonObject& data) {
    // 确保在UI线程处理
    QMetaObject::invokeMethod(this, [this, data]() {
        if (!isVisible()) return;
        
        // 服务器推送联系人在线状态变化（ONLINE_STATUS_UPDATE）
        int userId = data["userId"].toInt();
        bool online = data["isOnline"].toBool();

        for (auto& c : m_contacts) {
            if (c.userId == userId) {
                c.online = online;
                break;
            }
        }
        populateContacts();
    }, Qt::QueuedConnection);
}
