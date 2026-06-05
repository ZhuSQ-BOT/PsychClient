#include "network/tcp_client.h"
#include "app_config.h"
#include <QJsonDocument>

TcpClient& TcpClient::instance() {
    static TcpClient client;
    return client;
}

TcpClient::TcpClient(QObject* parent) : QObject(parent) {
    m_socket = new QTcpSocket(this);

    connect(m_socket, &QTcpSocket::connected, this, &TcpClient::onConnected);
    connect(m_socket, &QTcpSocket::disconnected, this, &TcpClient::onDisconnected);
    connect(m_socket, &QTcpSocket::readyRead, this, &TcpClient::onReadyRead);
    connect(m_socket, &QTcpSocket::errorOccurred, this, &TcpClient::onError);

    m_heartbeatTimer = new QTimer(this);
    m_heartbeatTimer->setInterval(AppConfig::HEARTBEAT_INTERVAL_MS);
    connect(m_heartbeatTimer, &QTimer::timeout, this, &TcpClient::sendHeartbeat);

    m_reconnectTimer = new QTimer(this);
    m_reconnectTimer->setInterval(AppConfig::RECONNECT_INTERVAL_MS);
    m_reconnectTimer->setSingleShot(true);
    connect(m_reconnectTimer, &QTimer::timeout, this, &TcpClient::tryReconnect);
}

TcpClient::~TcpClient() {
    disconnectFromServer();
}

void TcpClient::connectToServer(const QString& host, int port) {
    m_host = host;
    m_port = port;

    // 只要不是已连接状态，都尝试重连
    QAbstractSocket::SocketState state = m_socket->state();
    if (state == QAbstractSocket::ConnectedState) {
        emit connected();  // 已经连接，直接通知
        return;
    }
    
    // 如果正在连接，先断开再连接
    if (state == QAbstractSocket::ConnectingState) {
        m_socket->abort();
    }

    m_socket->connectToHost(host, port);
}

void TcpClient::disconnectFromServer() {
    m_heartbeatTimer->stop();
    m_reconnectTimer->stop();
    m_socket->disconnectFromHost();
}

bool TcpClient::isConnected() const {
    return m_socket->state() == QAbstractSocket::ConnectedState;
}

quint32 TcpClient::send(const Message& msg,
                         std::function<void(const Message&)> callback) {
    quint32 seq = ++m_seqCounter;
    Message msgWithSeq(msg.type(), seq, msg.payload());

    if (callback) {
        m_callbacks[seq] = callback;
    }

    if (isConnected()) {
        m_socket->write(msgWithSeq.serialize());
    } else {
        emit errorOccurred("未连接到服务器");
    }

    return seq;
}

void TcpClient::onConnected() {
    m_heartbeatTimer->start();
    m_reconnectTimer->stop();
    emit connected();
}

void TcpClient::onDisconnected() {
    m_heartbeatTimer->stop();
    emit disconnected();

    // Try reconnect if we have credentials
    if (!m_token.isEmpty()) {
        m_reconnectTimer->start();
    }
}

void TcpClient::onReadyRead() {
    m_buffer.append(m_socket->readAll());
    processBuffer();
}

void TcpClient::processBuffer() {
    while (m_buffer.size() >= Protocol::HEADER_SIZE) {
        QDataStream peekStream(m_buffer);
        peekStream.setByteOrder(QDataStream::BigEndian);
        quint32 magic, bodyLen;
        peekStream >> magic >> bodyLen;

        if (magic != Protocol::MAGIC_NUMBER) {
            m_buffer.clear();
            return;
        }

        int totalLen = Protocol::HEADER_SIZE + static_cast<int>(bodyLen);
        if (m_buffer.size() < totalLen) break;

        QByteArray msgData = m_buffer.left(totalLen);
        m_buffer.remove(0, totalLen);

        Message msg;
        if (Message::deserialize(msgData, msg)) {
            // Check seq-based callback first
            if (m_callbacks.contains(msg.seq())) {
                auto cb = m_callbacks.take(msg.seq());
                cb(msg);
            }
            // Check push handler (for server-initiated messages)
            else if (m_pushHandlers.contains(msg.type())) {
                m_pushHandlers[msg.type()](msg);
            }
            // Emit for generic message handling
            emit messageReceived(msg);
        }
    }
}

void TcpClient::onError(QAbstractSocket::SocketError error) {
    Q_UNUSED(error)
    emit errorOccurred(m_socket->errorString());
}

void TcpClient::sendHeartbeat() {
    if (isConnected()) {
        QJsonObject payload;
        payload["timestamp"] = QDateTime::currentMSecsSinceEpoch();
        Message hb(Protocol::MessageType::HEARTBEAT, 0, payload);
        send(hb);
    }
}

void TcpClient::tryReconnect() {
    QAbstractSocket::SocketState state = m_socket->state();
    if (state == QAbstractSocket::ConnectedState || state == QAbstractSocket::ConnectingState) {
        return;  // 已经连接或正在连接，不需要重连
    }
    if (!m_host.isEmpty()) {
        m_socket->connectToHost(m_host, m_port);
    }
}

void TcpClient::registerPushHandler(Protocol::MessageType type, std::function<void(const Message&)> handler) {
    m_pushHandlers[type] = handler;
}

void TcpClient::clearSession() {
    m_heartbeatTimer->stop();
    m_reconnectTimer->stop();
    m_userId = -1;
    m_username.clear();
    m_nickname.clear();
    m_token.clear();
    m_role.clear();
    m_callbacks.clear();
    m_pushHandlers.clear();
}
