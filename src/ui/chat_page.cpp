#include "ui/chat_page.h"
#include "network/tcp_client.h"
#include "protocol.h"
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QSplitter>
#include <QLabel>
#include <QGroupBox>
#include <QDateTime>
#include <QJsonArray>
#include <QJsonObject>

ChatPage::ChatPage(QWidget* parent) : QWidget(parent) {
    setupUi();
}

void ChatPage::loadData() {
    TcpClient::instance().send(
        Message(Protocol::MessageType::GET_CONTACTS_REQUEST, 0, QJsonObject{}),
        [this](const Message& response) {
            QMetaObject::invokeMethod(this, [this, response]() {
                QJsonObject resp = response.payload();
                if (resp["code"].toInt() != 0) return;

                m_contacts.clear();
                QJsonObject data = resp["data"].toObject();

                // AI bot always first
                ChatContact ai;
                ai.userId = -1;
                ai.nickname = "AI助手";
                ai.username = "AI助手";
                ai.role = "ai";
                ai.online = true;
                m_contacts.append(ai);

                // Counselors from server
                QJsonArray counselors = data["counselors"].toArray();
                for (const auto& c : counselors) {
                    QJsonObject o = c.toObject();
                    ChatContact ct;
                    ct.userId = o["userId"].toInt();
                    ct.username = o["username"].toString();
                    ct.nickname = o["nickname"].toString();
                    ct.role = o["role"].toString();
                    ct.online = o["isOnline"].toBool();
                    m_contacts.append(ct);
                }

                populateContacts();
                if (!m_contacts.isEmpty()) {
                    m_contactList->setCurrentRow(0);
                    onContactSelected(0);
                }
            }, Qt::QueuedConnection);
        }
    );
}

void ChatPage::loadMessageHistory(int contactId) {
    TcpClient::instance().send(
        Message(Protocol::MessageType::GET_MESSAGE_HISTORY_REQUEST, 0,
                QJsonObject{{"otherUserId", contactId}}),
        [this, contactId](const Message& response) {
            QMetaObject::invokeMethod(this, [this, contactId, response]() {
                QJsonObject resp = response.payload();
                if (resp["code"].toInt() != 0) return;

                QJsonObject data = resp["data"].toObject();
                QJsonArray msgs = data["messages"].toArray();
                QVector<ChatMessage> messages;
                for (const auto& m : msgs) {
                    QJsonObject o = m.toObject();
                    ChatMessage msg;
                    msg.messageId = o["id"].toInt();
                    msg.senderId = o["senderId"].toInt();
                    msg.senderName = o["senderName"].toString();
                    msg.content = o["content"].toString();
                    msg.timestamp = o["createdAt"].toString();
                    msg.isRead = o["isRead"].toBool();
                    messages.append(msg);
                }
                m_conversations[contactId] = messages;
                displayMessages();
            }, Qt::QueuedConnection);
        }
    );
}

void ChatPage::setupUi() {
    auto* mainLayout = new QHBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    auto* splitter = new QSplitter(Qt::Horizontal);

    // Left: Contact list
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

    // Right: Chat area
    auto* chatWidget = new QWidget();
    auto* chatLayout = new QVBoxLayout(chatWidget);
    chatLayout->setContentsMargins(10, 10, 10, 10);
    chatLayout->setSpacing(10);

    m_messageArea = new QTextEdit();
    m_messageArea->setReadOnly(true);
    m_messageArea->setStyleSheet(
        "QTextEdit { border: 1px solid #ddd; border-radius: 4px; "
        "background-color: #fafafa; padding: 10px; font-size: 13px; }"
    );
    chatLayout->addWidget(m_messageArea, 1);

    auto* inputLayout = new QHBoxLayout();
    inputLayout->setSpacing(8);

    m_inputEdit = new QLineEdit();
    m_inputEdit->setPlaceholderText("输入消息...");
    m_inputEdit->setMaxLength(2000);
    m_inputEdit->setStyleSheet(
        "QLineEdit { border: 1px solid #ddd; border-radius: 4px; padding: 8px 12px; font-size: 13px; }"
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
    for (const auto& c : m_contacts) {
        QString roleText;
        if (c.role == "ai") roleText = "AI";
        else if (c.role == "counselor") roleText = "咨询师";
        else roleText = "用户";

        QString display = QString("%1 [%2]")
            .arg(c.nickname.isEmpty() ? c.username : c.nickname)
            .arg(roleText);

        if (c.unreadCount > 0) display += QString(" (%1)").arg(c.unreadCount);

        auto* item = new QListWidgetItem(display);
        item->setForeground(c.online ? QColor(76, 175, 80) : QColor(158, 158, 158));
        item->setData(Qt::UserRole, c.userId);
        m_contactList->addItem(item);
    }
}

void ChatPage::onContactSelected(int row) {
    if (row < 0 || row >= m_contacts.size()) return;

    const auto& contact = m_contacts[row];
    m_currentContactId = contact.userId;
    m_currentContactName = contact.nickname.isEmpty() ? contact.username : contact.nickname;

    for (auto& c : m_contacts) {
        if (c.userId == contact.userId) { c.unreadCount = 0; break; }
    }
    populateContacts();
    m_contactList->setCurrentRow(row);

    loadMessageHistory(m_currentContactId);
}

void ChatPage::displayMessages() {
    m_messageArea->clear();
    if (m_currentContactId < 0) return;
    const auto& messages = m_conversations.value(m_currentContactId);
    for (const auto& msg : messages) appendMessage(msg);
}

void ChatPage::appendMessage(const ChatMessage& msg) {
    int myId = TcpClient::instance().currentUserId();
    bool isMe = (msg.senderId == myId);
    QString html = QString(
        "<div style='text-align: %1; margin: 8px 0;'>"
        "<span style='font-size: 11px; color: #999;'>%2 %3</span><br>"
        "<span style='background-color: %4; color: %5; padding: 8px 12px; "
        "border-radius: 8px; display: inline-block; max-width: 70%%;'>%6</span></div>")
        .arg(isMe ? "right" : "left",
             msg.senderName.toHtmlEscaped(),
             msg.timestamp.toHtmlEscaped(),
             isMe ? "#1a237e" : "#e0e0e0",
             isMe ? "white" : "#333",
             msg.content.toHtmlEscaped());
    m_messageArea->append(html);
}

void ChatPage::onSendMessage() {
    const QString text = m_inputEdit->text().trimmed();
    if (text.isEmpty() || text.length() > 2000 || m_currentContactId < 0) return;

    int contactId = m_currentContactId;
    Protocol::MessageType msgType = (contactId == -1)
        ? Protocol::MessageType::AI_CHAT_REQUEST
        : Protocol::MessageType::SEND_MESSAGE;

    TcpClient::instance().send(
        Message(msgType, 0,
            QJsonObject{{"receiverId", contactId}, {"content", text}}),
        [this, text, contactId](const Message& response) {
            QMetaObject::invokeMethod(this, [this, text, contactId, response]() {
                QJsonObject resp = response.payload();
                if (resp["code"].toInt() != 0) return;

                // Add user message
                ChatMessage myMsg;
                myMsg.senderId = TcpClient::instance().currentUserId();
                myMsg.senderName = TcpClient::instance().currentUsername();
                myMsg.content = text;
                myMsg.timestamp = QDateTime::currentDateTime().toString("hh:mm");
                myMsg.isRead = true;
                m_conversations[contactId].append(myMsg);
                appendMessage(myMsg);
                m_inputEdit->clear();

                // AI response
                if (contactId == -1) {
                    QJsonObject d = resp["data"].toObject();
                    QString aiText = d["content"].toString();
                    if (!aiText.isEmpty()) {
                        ChatMessage aiMsg;
                        aiMsg.senderId = -1;
                        aiMsg.senderName = "AI助手";
                        aiMsg.content = aiText;
                        aiMsg.timestamp = QDateTime::currentDateTime().toString("hh:mm");
                        aiMsg.isRead = true;
                        m_conversations[contactId].append(aiMsg);
                        appendMessage(aiMsg);
                    }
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
    QMetaObject::invokeMethod(this, [this, data]() {
        ChatMessage msg;
        msg.messageId = data["msgId"].toInt();
        msg.senderId = data["senderId"].toInt();
        msg.senderName = data["senderName"].toString();
        msg.content = data["content"].toString();
        msg.timestamp = data["timestamp"].toString();
        msg.isRead = false;

        int senderId = msg.senderId;
        m_conversations[senderId].append(msg);

        for (auto& c : m_contacts) {
            if (c.userId == senderId) { c.unreadCount++; break; }
        }
        populateContacts();

        if (m_currentContactId == senderId) appendMessage(msg);
    }, Qt::QueuedConnection);
}

void ChatPage::handleOnlineStatusUpdate(const QJsonObject& data) {
    QMetaObject::invokeMethod(this, [this, data]() {
        int userId = data["userId"].toInt();
        bool online = data["isOnline"].toBool();
        for (auto& c : m_contacts) {
            if (c.userId == userId) { c.online = online; break; }
        }
        populateContacts();
    }, Qt::QueuedConnection);
}
