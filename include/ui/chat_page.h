#ifndef CHAT_PAGE_H
#define CHAT_PAGE_H

#include <QWidget>
#include <QPushButton>
#include <QLineEdit>
#include <QLabel>
#include <QVBoxLayout>
#include <QScrollArea>
#include <QVector>
#include <QMap>
#include <QWidget>
#include "protocol.h"
#include "message.h"

struct Contact {
    int id = 0;
    QString name;
    QString nickname;
    QString role;
    bool isOnline = false;
};

struct ChatMessage {
    int messageId = 0;
    int senderId = 0;
    QString senderName;
    QString content;
    QString msgType = "text";
    QString timestamp;
    bool isRead = false;
};

class ContactItemWidget : public QWidget {
    Q_OBJECT
public:
    explicit ContactItemWidget(const Contact& c, QWidget* parent = nullptr);
    int contactId() const { return m_contactId; }
signals:
    void clicked();
protected:
    void mousePressEvent(QMouseEvent* event) override;
private:
    int m_contactId;
};

class MessageBubbleWidget : public QWidget {
    Q_OBJECT
public:
    explicit MessageBubbleWidget(const ChatMessage& msg, int myId, QWidget* parent = nullptr);
};

class ChatPage : public QWidget {
    Q_OBJECT
public:
    explicit ChatPage(QWidget* parent = nullptr);
    void loadData(bool forceReload = false);
    void handleIncomingMessage(const QJsonObject& data);
    void handleOnlineStatusUpdate(const QJsonObject& data);

private slots:
    void onContactClicked();
    void onSendMessage();
    void onAddFriend();
    void onSendImage();

private:
    void setupUi();
    void populateContacts();
    void clearMessages();
    void addMessageBubble(const ChatMessage& msg);
    void displayMessages();
    void loadMessageHistory(int contactId);
    void showEmojiPopup();

    // --- Contact list ---
    QScrollArea* m_contactScroll = nullptr;
    QVBoxLayout* m_contactLayout = nullptr;

    // --- Chat header ---
    QLabel* m_chatTitle = nullptr;

    // --- Messages ---
    QScrollArea* m_msgScroll = nullptr;
    QVBoxLayout* m_msgLayout = nullptr;
    QWidget* m_msgWidget = nullptr;

    // --- Input ---
    QLineEdit* m_inputEdit = nullptr;
    QPushButton* m_sendBtn = nullptr;

    // --- Data ---
    QVector<Contact> m_contacts;
    QMap<int, QVector<ChatMessage>> m_conversations;
    int m_currentContactId = -1;
};

#endif
