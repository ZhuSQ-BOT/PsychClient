#include "ui/chat_page.h"
#include "network/tcp_client.h"
#include "protocol.h"
#include "message.h"
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QScrollBar>
#include <QDateTime>
#include <QFileDialog>
#include <QMessageBox>
#include <QMouseEvent>
#include <QTimer>
#include <QGridLayout>
#include <QListWidget>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>

static const QStringList EMOJI_S = {
    "😀","😃","😄","😁","😆","🤣","😂","🙂","😊","😇",
    "😍","🤩","😘","😋","😛","😜","🤪","😎","🤗","🤔",
    "😐","😶","😏","😒","🙄","😬","😮","😯","😴","🤤",
    "😢","😭","😤","😡","🤬","🤯","😱","😨","😰","😥",
    "💀","💩","👍","👎","👏","🙌","💪","🤝","🙏","❤️",
    "🧡","💛","💚","💙","💜","🖤","💔","❣️","💕","💯",
    "🔥","⭐","🎉","🎊","🌸","🌺","🌻","🌹","🍀","☀️",
    "✅","❌","❓","❗","🔔","💤","💢","👋","💌","💬"
};

// ================================================================
ContactItemWidget::ContactItemWidget(const Contact& c, QWidget* parent) 
    : QWidget(parent), m_contactId(c.id)
{
    setFixedHeight(68);
    setCursor(Qt::PointingHandCursor);
    
    auto* row = new QHBoxLayout(this);
    row->setContentsMargins(14, 10, 14, 10);
    row->setSpacing(12);
    
    // Avatar
    QString avLetter = c.name.left(1);
    if(avLetter.isEmpty()) avLetter = "?";
    QColor avBg = c.name.startsWith("AI") ? QColor("#4A90D9") : QColor("#1a237e");
    
    auto* av = new QLabel(avLetter);
    av->setFixedSize(46, 46);
    av->setAlignment(Qt::AlignCenter);
    av->setStyleSheet(QString(
        "QLabel { background: %1; color: white; border-radius: 23px; "
        "font-size: 18px; font-weight: bold; min-width: 46px; min-height: 46px; }"
    ).arg(avBg.name()));
    row->addWidget(av);
    
    // Info
    auto* info = new QVBoxLayout;
    info->setSpacing(3);
    
    auto* nameLabel = new QLabel(c.name);
    nameLabel->setStyleSheet("font-size: 15px; color: #111; font-weight: 500; border: none;");
    info->addWidget(nameLabel);
    
    auto* statusLabel = new QLabel(c.isOnline ? "在线" : "离线");
    statusLabel->setStyleSheet(QString(
        "font-size: 12px; color: %1; border: none;"
    ).arg(c.isOnline ? "#07C160" : "#999"));
    info->addWidget(statusLabel);
    
    row->addLayout(info, 1);
}

void ContactItemWidget::mousePressEvent(QMouseEvent* event) {
    Q_UNUSED(event);
    emit clicked();
}

// ================================================================
MessageBubbleWidget::MessageBubbleWidget(const ChatMessage& msg, int myId, QWidget* parent) 
    : QWidget(parent)
{
    bool isMe = (msg.senderId == myId);
    
    auto* row = new QHBoxLayout(this);
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(12);
    
    // Avatar
    QString avLetter = isMe ? "我" : msg.senderName.left(1);
    if(avLetter.isEmpty()) avLetter = "?";
    QColor avBg = isMe ? QColor("#07C160") : QColor("#7986CB");
    
    auto* av = new QLabel(avLetter);
    av->setFixedSize(40, 40);
    av->setAlignment(Qt::AlignCenter);
    av->setStyleSheet(QString(
        "QLabel { background: %1; color: white; border-radius: 20px; "
        "font-size: 16px; font-weight: bold; min-width: 40px; min-height: 40px; "
        "box-shadow: 0 1px 2px rgba(0,0,0,0.1); }"
    ).arg(avBg.name()));
    
    // Bubble
    auto* bubbleContainer = new QWidget;
    auto* bubbleLayout = new QVBoxLayout(bubbleContainer);
    bubbleLayout->setContentsMargins(0, 0, 0, 0);
    bubbleLayout->setSpacing(4);
    
    m_contentLabel = new QLabel(msg.content);
    m_contentLabel->setWordWrap(true);
    m_contentLabel->setStyleSheet(QString(
        "QLabel { background: %1; border: 1px solid %2; "
        "border-radius: %3; padding: 12px 16px; font-size: 14px; line-height: 1.6; "
        "color: #333; max-width: 300px; }"
    ).arg(
        isMe ? "#E8F4FC" : "white",
        isMe ? "#E8F4FC" : "#E5E5E5",
        isMe ? "18px 18px 4px 18px" : "18px 18px 18px 4px"
    ));
    bubbleLayout->addWidget(m_contentLabel);
    
    if (!msg.timestamp.isEmpty()) {
        auto* timeLabel = new QLabel(msg.timestamp);
        timeLabel->setStyleSheet("font-size: 10px; color: #999; border: none;");
        timeLabel->setAlignment(isMe ? Qt::AlignRight : Qt::AlignLeft);
        bubbleLayout->addWidget(timeLabel);
    }
    
    if(isMe) {
        row->addStretch();
        row->addWidget(bubbleContainer);
        row->addWidget(av);
    } else {
        row->addWidget(av);
        row->addWidget(bubbleContainer);
        row->addStretch();
    }
}

void MessageBubbleWidget::updateContent(const QString& content) {
    if(m_contentLabel) {
        m_contentLabel->setText(content);
    }
}

// ================================================================
ChatPage::ChatPage(QWidget* parent) : QWidget(parent) {
    m_typingTimer = new QTimer(this);
    m_typingTimer->setInterval(500);
    connect(m_typingTimer, &QTimer::timeout, this, &ChatPage::updateTypingAnimation);
    setupUi();
}

void ChatPage::setupUi() {
    auto* root = new QHBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // ---- Left: contact list ----
    auto* left = new QWidget;
    left->setFixedWidth(260);
    left->setStyleSheet("background: #F2F2F2;");
    auto* ll = new QVBoxLayout(left);
    ll->setContentsMargins(0, 0, 0, 0);
    ll->setSpacing(0);

    auto* searchBarW = new QWidget;
    searchBarW->setFixedHeight(50);
    searchBarW->setStyleSheet("background: #ECECEC;");
    auto* sl = new QHBoxLayout(searchBarW);
    sl->setContentsMargins(16, 10, 16, 10);
    
    auto* searchBtn = new QPushButton("  🔍  搜索");
    searchBtn->setFixedHeight(34);
    searchBtn->setStyleSheet(
        "QPushButton { background: white; border: 1px solid #DDD; border-radius: 4px; "
        "color: #AAA; font-size: 13px; text-align: left; padding-left: 10px; }"
        "QPushButton:hover { background: #F5F5F5; }"
    );
    connect(searchBtn, &QPushButton::clicked, this, &ChatPage::onAddFriend);
    sl->addWidget(searchBtn);
    ll->addWidget(searchBarW);

    m_contactScroll = new QScrollArea;
    m_contactScroll->setWidgetResizable(true);
    m_contactScroll->setStyleSheet("QScrollArea { border: none; background: #F2F2F2; }");
    auto* cw = new QWidget;
    cw->setStyleSheet("background: #F2F2F2;");
    m_contactLayout = new QVBoxLayout(cw);
    m_contactLayout->setContentsMargins(0, 0, 0, 0);
    m_contactLayout->setSpacing(0);
    m_contactLayout->addStretch();
    m_contactScroll->setWidget(cw);
    ll->addWidget(m_contactScroll, 1);
    root->addWidget(left);

    // ---- Right: chat ----
    auto* right = new QWidget;
    auto* rl = new QVBoxLayout(right);
    rl->setContentsMargins(0, 0, 0, 0);
    rl->setSpacing(0);

    auto* titleBar = new QWidget;
    titleBar->setFixedHeight(50);
    titleBar->setStyleSheet("background: #ECECEC; border-bottom: 1px solid #D8D8D8;");
    auto* tl = new QHBoxLayout(titleBar);
    tl->setContentsMargins(16, 0, 16, 0);
    m_chatTitle = new QLabel("选择联系人");
    m_chatTitle->setStyleSheet("font-size: 16px; font-weight: bold; color: #111; border: none;");
    tl->addWidget(m_chatTitle);
    tl->addStretch();
    rl->addWidget(titleBar);

    m_msgScroll = new QScrollArea;
    m_msgScroll->setWidgetResizable(true);
    m_msgScroll->setStyleSheet("QScrollArea { border: none; background: #F0F0F0; }");
    m_msgWidget = new QWidget;
    m_msgWidget->setStyleSheet("background: #F0F0F0;");
    m_msgLayout = new QVBoxLayout(m_msgWidget);
    m_msgLayout->setContentsMargins(14, 10, 14, 10);
    m_msgLayout->setSpacing(0);
    m_msgLayout->addStretch();
    m_msgScroll->setWidget(m_msgWidget);
    rl->addWidget(m_msgScroll, 1);

    auto* inputBar = new QWidget;
    inputBar->setFixedHeight(142);
    inputBar->setStyleSheet("background: #F5F5F5; border-top: 1px solid #D8D8D8;");
    auto* il = new QVBoxLayout(inputBar);
    il->setContentsMargins(14, 6, 14, 10);
    il->setSpacing(6);
    
    auto* toolRow = new QHBoxLayout;
    toolRow->setSpacing(4);
    
    auto makeToolBtn = [](const QString& icon) -> QPushButton* {
        auto* b = new QPushButton(icon);
        b->setFixedSize(32, 32);
        b->setStyleSheet(
            "QPushButton { font-size: 18px; border: none; background: transparent; }"
            "QPushButton:hover { background: #DDD; border-radius: 4px; }"
        );
        return b;
    };
    
    auto* emojiBtn = makeToolBtn("😊");
    auto* imgBtn = makeToolBtn("🖼");
    toolRow->addWidget(emojiBtn);
    toolRow->addWidget(imgBtn);
    toolRow->addStretch();
    il->addLayout(toolRow);
    
    auto* sendRow = new QHBoxLayout;
    sendRow->setSpacing(10);
    
    m_inputEdit = new QLineEdit;
    m_inputEdit->setStyleSheet(
        "QLineEdit { background: white; border: 1px solid #DDD; border-radius: 4px; "
        "padding: 8px 12px; font-size: 14px; color: #333; }"
        "QLineEdit:focus { border-color: #07C160; }"
    );
    m_inputEdit->setFixedHeight(34);
    sendRow->addWidget(m_inputEdit, 1);
    
    m_sendBtn = new QPushButton("发送");
    m_sendBtn->setFixedSize(66, 34);
    m_sendBtn->setStyleSheet(
        "QPushButton { background: #07C160; color: white; border: none; border-radius: 4px; "
        "font-size: 13px; font-weight: bold; }"
        "QPushButton:hover { background: #06AD56; }"
        "QPushButton:disabled { background: #BDBDBD; }"
    );
    sendRow->addWidget(m_sendBtn);
    il->addLayout(sendRow);
    rl->addWidget(inputBar);
    root->addWidget(right, 1);

    connect(m_sendBtn, &QPushButton::clicked, this, &ChatPage::onSendMessage);
    connect(m_inputEdit, &QLineEdit::returnPressed, this, &ChatPage::onSendMessage);
    connect(emojiBtn, &QPushButton::clicked, this, &ChatPage::showEmojiPopup);
    connect(imgBtn, &QPushButton::clicked, this, &ChatPage::onSendImage);
}

// ================================================================
void ChatPage::populateContacts() {
    while(m_contactLayout->count() > 1) {
        auto* item = m_contactLayout->takeAt(0);
        if(item->widget()) item->widget()->deleteLater();
        delete item;
    }
    
    for(const auto& c : m_contacts) {
        auto* item = new ContactItemWidget(c);
        connect(item, &ContactItemWidget::clicked, this, &ChatPage::onContactClicked);
        m_contactLayout->insertWidget(m_contactLayout->count() - 1, item);
    }
}

void ChatPage::onContactClicked() {
    auto* item = qobject_cast<ContactItemWidget*>(sender());
    if(!item) return;
    
    int id = item->contactId();
    for(const auto& c : m_contacts) {
        if(c.id == id) {
            m_currentContactId = id;
            m_chatTitle->setText(c.name);
            
            // 隐藏思考动画
            hideTypingIndicator();
            m_isWaitingForAi = false;
            
            clearMessages();
            loadMessageHistory(id);
            return;
        }
    }
}

// ================================================================
void ChatPage::clearMessages() {
    while(m_msgLayout->count() > 1) {
        auto* item = m_msgLayout->takeAt(0);
        if(item->widget()) item->widget()->deleteLater();
        delete item;
    }
}

void ChatPage::addMessageBubble(const ChatMessage& msg) {
    int myId = TcpClient::instance().currentUserId();
    auto* bubble = new MessageBubbleWidget(msg, myId);
    m_msgLayout->insertWidget(m_msgLayout->count() - 1, bubble);
    
    QTimer::singleShot(30, [this](){
        m_msgScroll->verticalScrollBar()->setValue(m_msgScroll->verticalScrollBar()->maximum());
    });
}

void ChatPage::displayMessages() {
    clearMessages();
    // 只有在选择了一个联系人后才显示消息（-1表示AI助手，也是有效的）
    if(!m_conversations.contains(m_currentContactId)) return;
    
    for(const auto& m : m_conversations.value(m_currentContactId)) {
        addMessageBubble(m);
    }
}

// ================================================================
void ChatPage::loadData(bool force) {
    if(!force && !m_contacts.isEmpty()) return;
    
    TcpClient::instance().send(
        Message(Protocol::MessageType::GET_CONTACTS_REQUEST, 0, QJsonObject()),
        [this](const Message& resp) {
            QMetaObject::invokeMethod(this, [this, resp](){
                auto r = resp.payload();
                if(r["code"].toInt() != 0) return;
                
                // 正确解析数据
                QJsonArray arr;
                if (r.contains("data")) {
                    auto dataObj = r["data"].toObject();
                    if (dataObj.contains("contacts")) {
                        arr = dataObj["contacts"].toArray();
                    }
                } else if (r.contains("contacts")) {
                    arr = r["contacts"].toArray();
                }
                
                m_contacts.clear();
                for(const auto& v : arr) {
                    auto o = v.toObject();
                    Contact c;
                    c.id = o["userId"].toInt();
                    c.name = o["nickname"].toString();
                    if(c.name.isEmpty()) c.name = o["username"].toString();
                    c.role = o["role"].toString();
                    c.isOnline = o["isOnline"].toBool();
                    m_contacts.append(c);
                }
                
                populateContacts();
            }, Qt::QueuedConnection);
        }
    );
}

void ChatPage::loadMessageHistory(int contactId) {
    TcpClient::instance().send(
        Message(Protocol::MessageType::GET_MESSAGE_HISTORY_REQUEST, 0,
            QJsonObject{{"otherUserId", contactId}, {"page", 1}, {"pageSize", 50}}),
        [this, contactId](const Message& resp) {
            QMetaObject::invokeMethod(this, [this, contactId, resp](){
                auto r = resp.payload();
                if(r["code"].toInt() != 0) return;
                
                // 正确解析数据
                QJsonArray msgs;
                if (r.contains("data")) {
                    auto dataObj = r["data"].toObject();
                    msgs = dataObj["messages"].toArray();
                } else if (r.contains("messages")) {
                    msgs = r["messages"].toArray();
                }
                
                QVector<ChatMessage> vec;
                for(int i = msgs.size() - 1; i >= 0; --i) {
                    auto o = msgs[i].toObject();
                    ChatMessage m;
                    m.messageId = o["id"].toInt();
                    m.senderId = o["senderId"].toInt();
                    m.senderName = o["senderName"].toString();
                    m.content = o["content"].toString();
                    m.msgType = o["msgType"].toString();
                    
                    auto dt = QDateTime::fromString(o["createdAt"].toString(), "yyyy-MM-dd hh:mm:ss");
                    m.timestamp = dt.isValid() ? dt.toString("hh:mm") : "";
                    
                    vec.prepend(m);
                }
                
                m_conversations[contactId] = vec;
                if(contactId == m_currentContactId) displayMessages();
            }, Qt::QueuedConnection);
        }
    );
}

void ChatPage::setAssessmentContext(const QString& context) {
    const int AI_USER_ID = 0;

    // Ensure AI contact exists
    bool hasAi = false;
    for (const auto& c : m_contacts) {
        if (c.id == AI_USER_ID) { hasAi = true; break; }
    }
    if (!hasAi) {
        Contact ai;
        ai.id = AI_USER_ID;
        ai.name = "心灵伙伴(AI)";
        ai.nickname = "心灵伙伴(AI)";
        ai.role = "ai";
        ai.isOnline = true;
        m_contacts.append(ai);
        populateContacts();
    }

    // Switch to AI contact
    m_currentContactId = AI_USER_ID;
    m_chatTitle->setText("心灵伙伴(AI)");

    // Clear messages and add system hint
    clearMessages();

    // Add a system/info message showing assessment result
    ChatMessage sysMsg;
    sysMsg.senderId = AI_USER_ID;
    sysMsg.senderName = "心灵伙伴(AI)";
    // Strip HTML tags for plain text summary
    QString plainContext = context;
    plainContext.replace(QRegularExpression("<[^>]*>"), "");
    sysMsg.content = "📋 我刚完成了心理测评，结果如下：\n" + plainContext.left(300);
    if (plainContext.length() > 300) sysMsg.content += "...";
    sysMsg.msgType = "text";
    sysMsg.timestamp = QDateTime::currentDateTime().toString("hh:mm");
    m_conversations[AI_USER_ID].append(sysMsg);
    addMessageBubble(sysMsg);

    // Add AI welcome message
    ChatMessage aiMsg;
    aiMsg.senderId = AI_USER_ID;
    aiMsg.senderName = "心灵伙伴(AI)";
    aiMsg.content = "你好！我看到你刚完成了心理测评。如果你愿意，可以和我聊聊你的感受。我在这里倾听，也会根据你的情况提供一些建议。😊";
    aiMsg.msgType = "text";
    aiMsg.timestamp = QDateTime::currentDateTime().toString("hh:mm");
    m_conversations[AI_USER_ID].append(aiMsg);
    addMessageBubble(aiMsg);
}

void ChatPage::onSendMessage() {
    auto text = m_inputEdit->text().trimmed();
    if(text.isEmpty() || m_contacts.isEmpty()) return;
    int cid = m_currentContactId;
    const int AI_USER_ID = 0;
    auto mtype = (cid == AI_USER_ID) ? Protocol::MessageType::AI_CHAT_REQUEST : Protocol::MessageType::SEND_MESSAGE;

    TcpClient::instance().send(
        Message(mtype, 0, QJsonObject{{"receiverId", cid}, {"content", text}, {"msgType", "text"}}),
        [this, text, cid](const Message& resp) {
            QMetaObject::invokeMethod(this, [this, text, cid, resp](){
                if (resp.payload()["code"].toInt() != 0) return;

                // Add user message
                ChatMessage my;
                my.senderId = TcpClient::instance().currentUserId();
                my.senderName = TcpClient::instance().currentUsername();
                my.content = text; my.msgType = "text";
                my.timestamp = QDateTime::currentDateTime().toString("hh:mm");
                m_conversations[cid].append(my);
                if (cid == m_currentContactId) addMessageBubble(my);
                m_inputEdit->clear();

                // AI response from direct callback
                if (cid == 0) {
                    QJsonObject d = resp.payload()["data"].toObject();
                    QString aiText = d["content"].toString();
                    if (!aiText.isEmpty()) {
                        ChatMessage ai;
                        ai.senderId = 0; ai.senderName = "AI助手";
                        ai.content = aiText; ai.msgType = "text";
                        ai.timestamp = QDateTime::currentDateTime().toString("hh:mm");
                        m_conversations[cid].append(ai);
                        if (cid == m_currentContactId) addMessageBubble(ai);
                    }
                }
            }, Qt::QueuedConnection);
        });
}

void ChatPage::handleIncomingMessage(const QJsonObject& data) {
    int sid = data["senderId"].toInt();
    if(sid == TcpClient::instance().currentUserId()) return;
    
    ChatMessage m;
    m.senderId = sid;
    m.senderName = data["senderName"].toString();
    m.content = data["content"].toString();
    m.msgType = data["msgType"].toString();
    m.timestamp = QDateTime::currentDateTime().toString("hh:mm");
    
    m_conversations[sid].append(m);
    if(m_currentContactId == sid) {
        QMetaObject::invokeMethod(this, [this, m](){
            addMessageBubble(m);
        }, Qt::QueuedConnection);
    }
}

void ChatPage::handleOnlineStatusUpdate(const QJsonObject& data) {
    int uid = data["userId"].toInt();
    bool on = data["isOnline"].toBool();
    
    for(auto& c : m_contacts) {
        if(c.id == uid) {
            c.isOnline = on;
            break;
        }
    }
    populateContacts();
}

void ChatPage::handleAiChatResponse(const QJsonObject& data) {
    // AI response is handled by onSendMessage's seq-based callback.
    // This push handler serves as a backup in case the seq-based response was missed.
    QJsonObject inner = data.contains("data") ? data["data"].toObject() : data;
    QString content = inner["content"].toString();
    if (content.isEmpty()) return;

    const int AI_USER_ID = 0;
    // Don't duplicate if already added by seq callback
    if (m_conversations.contains(AI_USER_ID)) {
        const auto& msgs = m_conversations[AI_USER_ID];
        if (!msgs.isEmpty() && msgs.last().content == content) return;
    }

    ChatMessage ai;
    ai.senderId = AI_USER_ID;
    ai.senderName = "心灵伙伴(AI)";
    ai.content = content; ai.msgType = "text";
    ai.timestamp = QDateTime::currentDateTime().toString("hh:mm");

    m_conversations[AI_USER_ID].append(ai);
    if (m_currentContactId == AI_USER_ID) addMessageBubble(ai);
}

void ChatPage::showTypingIndicator() {
    if(m_typingIndicator) return;
    
    // 创建消息气泡（和正常消息一样的结构）
    const int AI_USER_ID = 0;
    m_typingIndicator = new MessageBubbleWidget(ChatMessage{0, AI_USER_ID, "心灵伙伴(AI)", "...", "text", ""}, 
                                               TcpClient::instance().currentUserId());
    
    // 添加到消息布局
    m_msgLayout->insertWidget(m_msgLayout->count() - 1, m_typingIndicator);
    
    // 启动动画
    m_typingDotCount = 0;
    m_typingTimer->start();
    
    // 滚动到底部
    QTimer::singleShot(30, [this](){
        m_msgScroll->verticalScrollBar()->setValue(m_msgScroll->verticalScrollBar()->maximum());
    });
}

void ChatPage::hideTypingIndicator() {
    m_typingTimer->stop();
    if(m_typingIndicator) {
        // 从布局中移除并删除
        m_msgLayout->removeWidget(m_typingIndicator);
        m_typingIndicator->deleteLater();
        m_typingIndicator = nullptr;
    }
}

void ChatPage::updateTypingAnimation() {
    m_typingDotCount = (m_typingDotCount + 1) % 4;
    QString dots;
    for(int i = 0; i < m_typingDotCount; i++) {
        dots += ".";
    }
    
    // 如果有思考指示器，更新内容
    if(m_typingIndicator) {
        m_typingIndicator->updateContent(dots.isEmpty() ? " " : dots);
    }
}

// ================================================================
void ChatPage::onAddFriend() {
    auto* dlg = new QDialog(this);
    dlg->setWindowTitle("添加朋友");
    dlg->resize(380, 360);
    auto* l = new QVBoxLayout(dlg);
    l->setContentsMargins(20, 20, 20, 20);
    l->setSpacing(12);
    
    auto* edit = new QLineEdit;
    edit->setPlaceholderText("昵称/用户名");
    edit->setStyleSheet("padding: 10px; border: 1px solid #DDD; border-radius: 6px; font-size: 14px;");
    l->addWidget(edit);
    
    auto* s = new QPushButton("搜索");
    s->setStyleSheet(
        "QPushButton { background: #07C160; color: white; padding: 10px; "
        "border-radius: 6px; font-size: 14px; font-weight: bold; border: none; } "
        "QPushButton:hover { background: #06AD56; }"
    );
    l->addWidget(s);
    
    auto* lst = new QListWidget;
    lst->setStyleSheet(
        "QListWidget { border: 1px solid #EEE; border-radius: 6px; }"
        "QListWidget::item { padding: 10px; }"
    );
    l->addWidget(lst);
    
    auto* a = new QPushButton("添加到通讯录");
    a->setEnabled(false);
    a->setStyleSheet(
        "QPushButton { background: #07C160; color: white; padding: 10px; border-radius: 6px; "
        "font-size: 14px; font-weight: bold; border: none; }"
        "QPushButton:hover { background: #06AD56; }"
        "QPushButton:disabled { background: #BDBDBD; }"
    );
    l->addWidget(a);
    
    connect(lst, &QListWidget::itemSelectionChanged, [lst, a](){
        a->setEnabled(!lst->selectedItems().isEmpty());
    });
    
    connect(s, &QPushButton::clicked, [this, edit, lst](){
        auto kw = edit->text().trimmed();
        if(kw.isEmpty()) return;
        
        TcpClient::instance().send(
            Message(Protocol::MessageType::SEARCH_USERS_REQUEST, 0, QJsonObject{{"keyword", kw}}),
            [lst](const Message& r) {
                auto payload = r.payload();
                QJsonArray arr;
                if(payload.contains("data")) {
                    arr = payload["data"].toObject()["users"].toArray();
                } else if (payload.contains("users")) {
                    arr = payload["users"].toArray();
                }
                
                lst->clear();
                for(const auto& v : arr) {
                    auto o = v.toObject();
                    auto* it = new QListWidgetItem(
                        QString("%1 [%2]").arg(o["nickname"].toString(), o["role"].toString())
                    );
                    it->setData(Qt::UserRole, o["userId"].toInt());
                    lst->addItem(it);
                }
            }
        );
    });
    
    connect(a, &QPushButton::clicked, [this, lst, dlg](){
        auto items = lst->selectedItems();
        if(items.isEmpty()) return;
        
        TcpClient::instance().send(
            Message(Protocol::MessageType::ADD_CONTACT_REQUEST, 0,
                QJsonObject{{"contactId", items.first()->data(Qt::UserRole).toInt()}}),
            [dlg](const Message& r) {
                if(r.payload()["code"].toInt() == 0) {
                    QMessageBox::information(nullptr, "", "已发送");
                    dlg->close();
                } else {
                    QMessageBox::warning(nullptr, "", r.payload()["message"].toString());
                }
            }
        );
    });
    
    dlg->exec();
    dlg->deleteLater();
}

void ChatPage::onSendImage() {
    auto path = QFileDialog::getOpenFileName(this, "", "", "Images (*.png *.jpg *.jpeg *.gif *.bmp)");
    if(path.isEmpty() || m_currentContactId < 0) return;
    
    QFile f(path);
    if(!f.open(QIODevice::ReadOnly)) return;
    
    auto b64 = QString("data:image/%1;base64,%2")
        .arg(path.split('.').last(), QString::fromLatin1(f.readAll().toBase64()));
    
    int cid = m_currentContactId;
    TcpClient::instance().send(
        Message(Protocol::MessageType::SEND_MESSAGE, 0,
            QJsonObject{{"receiverId", cid}, {"content", b64}, {"msgType", "image"}}),
        [this, b64, cid](const Message& r) {
            QMetaObject::invokeMethod(this, [this, b64, cid, r](){
                if(r.payload()["code"].toInt() != 0) return;
                
                ChatMessage m;
                m.senderId = TcpClient::instance().currentUserId();
                m.senderName = TcpClient::instance().currentUsername();
                m.content = b64;
                m.msgType = "image";
                m.timestamp = QDateTime::currentDateTime().toString("hh:mm");
                
                m_conversations[cid].append(m);
                if(cid == m_currentContactId) addMessageBubble(m);
            }, Qt::QueuedConnection);
        }
    );
}

void ChatPage::showEmojiPopup() {
    auto* dlg = new QDialog(this, Qt::Popup | Qt::FramelessWindowHint);
    dlg->setAttribute(Qt::WA_DeleteOnClose);
    
    auto* g = new QGridLayout(dlg);
    g->setSpacing(2);
    g->setContentsMargins(6, 6, 6, 6);
    
    for(int i = 0; i < EMOJI_S.size(); ++i) {
        auto* b = new QPushButton(EMOJI_S[i]);
        b->setFixedSize(34, 34);
        b->setStyleSheet(
            "QPushButton { font-size: 20px; border: none; background: transparent; }"
            "QPushButton:hover { background: #E0E0E0; border-radius: 4px; }"
        );
        
        QString e = EMOJI_S[i];
        connect(b, &QPushButton::clicked, dlg, [this, dlg, e](){
            m_inputEdit->insert(e);
            dlg->close();
        });
        
        g->addWidget(b, i / 10, i % 10);
    }
    
    dlg->adjustSize();
    dlg->move(mapToGlobal(QPoint(60, height() - 190)));
    dlg->show();
}
