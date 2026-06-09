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
#include <QPointer>
#include <QTimer>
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
    void updateContent(const QString& content);
    
private:
    QLabel* m_contentLabel = nullptr;
};

class ChatPage : public QWidget {
    Q_OBJECT
public:
    explicit ChatPage(QWidget* parent = nullptr);
    void loadData(bool forceReload = false);
    void handleIncomingMessage(const QJsonObject& data);
    void handleOnlineStatusUpdate(const QJsonObject& data);
    void handleAiChatResponse(const QJsonObject& data);
    void setAssessmentContext(const QString& context);

private slots:
    void onContactClicked();
    void onSendMessage();
    void onAddFriend();
    void onSendImage();
    void updateTypingAnimation();

private:
    void setupUi();
    void populateContacts();
    void clearMessages();
    void addMessageBubble(const ChatMessage& msg);
    void displayMessages();
    void loadMessageHistory(int contactId);
    void showEmojiPopup();
    void showTypingIndicator();
    void hideTypingIndicator();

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
    int m_currentContactId = 0;
    
    // --- Typing indicator ---
    QTimer* m_typingTimer = nullptr;
    MessageBubbleWidget* m_typingIndicator = nullptr;
    int m_typingDotCount = 0;
    bool m_isWaitingForAi = false;
};

#endif
