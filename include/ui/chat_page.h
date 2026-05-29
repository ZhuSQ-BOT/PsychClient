#ifndef CHAT_PAGE_H
#define CHAT_PAGE_H

#include <QWidget>
#include <QListWidget>
#include <QTextEdit>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QVector>
#include <QMap>

struct ChatContact {
    int userId;
    QString username;
    QString nickname;
    QString role;
    bool online;
    int unreadCount;
};

struct ChatMessage {
    int messageId;
    int senderId;
    QString senderName;
    QString content;
    QString timestamp;
    bool isRead;
};

class ChatPage : public QWidget {
    Q_OBJECT

public:
    explicit ChatPage(QWidget* parent = nullptr);
    ~ChatPage() override = default;

    void loadData();

    // 处理服务器推送的消息和在线状态更新（由 MainWindow 推送注册调用）
    void handleIncomingMessage(const QJsonObject& data);
    void handleOnlineStatusUpdate(const QJsonObject& data);

    QListWidget* contactList() const { return m_contactList; }
    QTextEdit* messageArea() const { return m_messageArea; }
    QLineEdit* inputEdit() const { return m_inputEdit; }
    QPushButton* sendButton() const { return m_sendButton; }

    int currentContactId() const { return m_currentContactId; }
    QString currentContactName() const { return m_currentContactName; }
    int contactCount() const { return m_contacts.size(); }
    int messageCount() const;
    ChatMessage getMessage(int index) const;
    int getUnreadCount(int contactId) const;

private slots:
    void onContactSelected(int row);
    void onSendMessage();

private:
    void setupUi();
    void populateContacts();
    void displayMessages();
    void appendMessage(const ChatMessage& msg);
    void loadMessageHistory(int contactId);

    QVector<ChatContact> m_contacts;
    QMap<int, QVector<ChatMessage>> m_conversations;
    int m_currentContactId = -1;
    QString m_currentContactName;

    QListWidget* m_contactList;
    QTextEdit* m_messageArea;
    QLineEdit* m_inputEdit;
    QPushButton* m_sendButton;
};

#endif // CHAT_PAGE_H
