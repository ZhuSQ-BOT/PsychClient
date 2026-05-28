#include "ui/chat_page.h"
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QSplitter>
#include <QLabel>
#include <QGroupBox>
#include <QFont>
#include <QTime>

ChatPage::ChatPage(QWidget* parent) : QWidget(parent) {
    setupUi();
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

void ChatPage::loadMockData() {
    m_contacts.clear();
    m_conversations.clear();

    m_contacts = {
        {2, "王咨询师", "counselor", true, 1},
        {3, "李明", "user", true, 0},
        {4, "张芳", "user", false, 2}
    };

    // Mock conversation with counselor (userId=2)
    m_conversations[2] = {
        {1, 2, "王咨询师", "你好，我是王咨询师。请问最近感觉怎么样？", "10:30", true},
        {2, 1, "我", "最近睡眠不太好，有点焦虑。", "10:32", true},
        {3, 2, "王咨询师", "这种情况持续多久了？", "10:33", true},
        {4, 1, "我", "大概两周了。", "10:35", true}
    };

    // Mock conversation with Li Ming (userId=3)
    m_conversations[3] = {
        {5, 3, "李明", "社区里那篇文章写得真好", "昨天", true},
        {6, 1, "我", "是的，对我帮助很大", "昨天", true}
    };

    // No conversation with Zhang Fang (userId=4) - empty

    populateContacts();
}

void ChatPage::populateContacts() {
    m_contactList->clear();

    for (const auto& contact : m_contacts) {
        QString display = QString("%1 [%2]")
            .arg(contact.username)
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
    m_currentContactName = contact.username;

    // Clear unread
    for (auto& c : m_contacts) {
        if (c.userId == contact.userId) {
            c.unreadCount = 0;
            break;
        }
    }
    populateContacts();
    m_contactList->setCurrentRow(row);

    displayMessages();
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
    bool isMe = (msg.senderId == 1);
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

    ChatMessage msg;
    msg.messageId = 0; // will be assigned by server
    msg.senderId = 1;
    msg.senderName = "我";
    msg.content = text;
    msg.timestamp = QTime::currentTime().toString("hh:mm");
    msg.isRead = true;

    m_conversations[m_currentContactId].append(msg);
    appendMessage(msg);

    m_inputEdit->clear();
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
