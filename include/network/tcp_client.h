#ifndef TCP_CLIENT_H
#define TCP_CLIENT_H

#include <QObject>
#include <QTcpSocket>
#include <QTimer>
#include <QHash>
#include <functional>
#include "message.h"

/**
 * @brief TCP 网络客户端
 *
 * 管理与服务端的 TCP 连接、消息收发、心跳维持和自动重连。
 */
class TcpClient : public QObject {
    Q_OBJECT

public:
    static TcpClient& instance();

    void connectToServer(const QString& host, int port);
    void disconnectFromServer();
    bool isConnected() const;

    /**
     * @brief 发送消息并注册回调
     * @param msg 要发送的消息
     * @param callback 响应回调（可选）
     * @return 消息序号
     */
    quint32 send(const Message& msg,
                 std::function<void(const Message&)> callback = nullptr);

    qint64 currentUserId() const { return m_userId; }
    void setCurrentUserId(qint64 id) { m_userId = id; }
    QString currentUsername() const { return m_username; }
    void setCurrentUsername(const QString& name) { m_username = name; }
    QString nickname() const { return m_nickname; }
    void setNickname(const QString& nickname) { m_nickname = nickname; }
    QString currentToken() const { return m_token; }
    void setCurrentToken(const QString& token) { m_token = token; }
    QString currentRole() const { return m_role; }
    void setCurrentRole(const QString& role) { m_role = role; }

    void registerPushHandler(Protocol::MessageType type, std::function<void(const Message&)> handler);
    void clearSession();

signals:
    void connected();
    void disconnected();
    void messageReceived(const Message& msg);
    void errorOccurred(const QString& error);

private slots:
    void onConnected();
    void onDisconnected();
    void onReadyRead();
    void onError(QAbstractSocket::SocketError error);
    void sendHeartbeat();
    void tryReconnect();

private:
    explicit TcpClient(QObject* parent = nullptr);
    ~TcpClient() override;
    TcpClient(const TcpClient&) = delete;
    TcpClient& operator=(const TcpClient&) = delete;

    void processBuffer();

    QTcpSocket* m_socket;
    QByteArray m_buffer;
    quint32 m_seqCounter = 0;
    qint64 m_userId = -1;
    QString m_username;
    QString m_token;
    QString m_role;
    QString m_host;
    int m_port = 0;
    QString m_nickname;

    QTimer* m_heartbeatTimer;
    QTimer* m_reconnectTimer;

    QHash<quint32, std::function<void(const Message&)>> m_callbacks;
    QHash<Protocol::MessageType, std::function<void(const Message&)>> m_pushHandlers;
};

#endif // TCP_CLIENT_H
