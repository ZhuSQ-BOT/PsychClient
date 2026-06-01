#include "utils/auth_manager.h"
#include "network/tcp_client.h"
#include "protocol.h"
#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QDataStream>

AuthManager::AuthManager(QObject* parent) : QObject(parent) {
    // 尝试加载保存的凭证
    loadCredentialsToClient();
}

AuthManager::~AuthManager() = default;

AuthManager& AuthManager::instance() {
    static AuthManager instance;
    return instance;
}

QString AuthManager::getConfigPath() const {
    QString configDir = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    QDir dir(configDir);
    if (!dir.exists()) {
        dir.mkpath(".");
    }
    return configDir + "/auth.conf";
}

QString AuthManager::encrypt(const QString& data) const {
    // 简单的异或加密（生产环境应使用更安全的加密方式）
    QByteArray ba = data.toUtf8();
    const char key = 0x5A;
    for (int i = 0; i < ba.size(); ++i) {
        ba[i] = ba[i] ^ key;
    }
    return QString::fromLatin1(ba.toBase64());
}

QString AuthManager::decrypt(const QString& data) const {
    QByteArray ba = QByteArray::fromBase64(data.toLatin1());
    const char key = 0x5A;
    for (int i = 0; i < ba.size(); ++i) {
        ba[i] = ba[i] ^ key;
    }
    return QString::fromUtf8(ba);
}

bool AuthManager::hasSavedCredentials() const {
    QString configPath = getConfigPath();
    if (!QFile::exists(configPath)) {
        return false;
    }
    
    QFile file(configPath);
    if (!file.open(QIODevice::ReadOnly)) {
        return false;
    }
    
    QByteArray data = file.readAll();
    file.close();
    
    QJsonDocument doc = QJsonDocument::fromJson(data);
    if (doc.isNull() || !doc.isObject()) {
        return false;
    }
    
    QJsonObject obj = doc.object();
    return !obj["token"].toString().isEmpty();
}

bool AuthManager::isLoggedIn() const {
    // 检查TcpClient中是否有有效的登录状态
    auto& tcp = TcpClient::instance();
    return tcp.currentUserId() > 0 && !tcp.currentToken().isEmpty();
}

void AuthManager::validateToken(std::function<void(bool)> callback) {
    auto& tcp = TcpClient::instance();
    
    // 如果没有token，直接返回失败
    if (tcp.currentToken().isEmpty()) {
        if (callback) callback(false);
        emit validationCompleted(false, "未找到登录凭证");
        return;
    }
    
    // 发送验证请求到服务器
    QJsonObject payload;
    payload["token"] = tcp.currentToken();
    payload["userId"] = tcp.currentUserId();
    
    tcp.send(
        Message(Protocol::MessageType::VALIDATE_TOKEN_REQUEST, 0, payload),
        [this, callback](const Message& response) {
            QJsonObject resp = response.payload();
            bool valid = (resp["code"].toInt() == 0);
            QString message = resp["message"].toString();
            
            if (!valid) {
                // Token无效，清除本地凭证
                clearCredentials();
            }
            
            if (callback) callback(valid);
            emit validationCompleted(valid, message);
        }
    );
}

void AuthManager::saveCredentials(qint64 userId, const QString& username,
                                   const QString& token, const QString& role,
                                   const QString& nickname) {
    m_savedUserId = userId;
    m_savedUsername = username;
    m_savedToken = token;
    m_savedRole = role;
    m_savedNickname = nickname;
    m_loginTime = QDateTime::currentDateTime();
    m_credentialsLoaded = true;
    
    // 保存到文件
    QJsonObject obj;
    obj["userId"] = QString::number(userId);
    obj["username"] = username;
    obj["token"] = encrypt(token);
    obj["role"] = role;
    obj["nickname"] = nickname;
    obj["loginTime"] = m_loginTime.toString(Qt::ISODate);
    
    QJsonDocument doc(obj);
    
    QFile file(getConfigPath());
    if (file.open(QIODevice::WriteOnly)) {
        file.write(doc.toJson());
        file.close();
    }
    
    // 同时更新TcpClient
    auto& tcp = TcpClient::instance();
    tcp.setCurrentUserId(userId);
    tcp.setCurrentUsername(username);
    tcp.setCurrentToken(token);
    tcp.setCurrentRole(role);
    tcp.setNickname(nickname);
}

void AuthManager::clearCredentials() {
    m_savedUserId = -1;
    m_savedUsername.clear();
    m_savedToken.clear();
    m_savedRole.clear();
    m_savedNickname.clear();
    m_loginTime = QDateTime();
    m_credentialsLoaded = false;
    
    // 删除配置文件
    QString configPath = getConfigPath();
    qDebug() << "[AuthManager] clearCredentials: path =" << configPath;
    if (QFile::exists(configPath)) {
        bool ok = QFile::remove(configPath);
        qDebug() << "[AuthManager] clearCredentials: QFile::remove returned" << ok << "exists after?" << QFile::exists(configPath);
    } else {
        qDebug() << "[AuthManager] clearCredentials: file does NOT exist at" << configPath;
    }
    
    // 清除TcpClient中的会话
    TcpClient::instance().clearSession();
}

bool AuthManager::loadCredentialsToClient() {
    if (m_credentialsLoaded) {
        return true;
    }
    
    QString configPath = getConfigPath();
    if (!QFile::exists(configPath)) {
        return false;
    }
    
    QFile file(configPath);
    if (!file.open(QIODevice::ReadOnly)) {
        return false;
    }
    
    QByteArray data = file.readAll();
    file.close();
    
    QJsonDocument doc = QJsonDocument::fromJson(data);
    if (doc.isNull() || !doc.isObject()) {
        return false;
    }
    
    QJsonObject obj = doc.object();
    
    m_savedUserId = obj["userId"].toString().toLongLong();
    m_savedUsername = obj["username"].toString();
    m_savedToken = decrypt(obj["token"].toString());
    m_savedRole = obj["role"].toString();
    m_savedNickname = obj["nickname"].toString();
    m_loginTime = QDateTime::fromString(obj["loginTime"].toString(), Qt::ISODate);
    m_credentialsLoaded = true;
    
    // 加载到TcpClient
    auto& tcp = TcpClient::instance();
    tcp.setCurrentUserId(m_savedUserId);
    tcp.setCurrentUsername(m_savedUsername);
    tcp.setCurrentToken(m_savedToken);
    tcp.setCurrentRole(m_savedRole);
    tcp.setNickname(m_savedNickname);
    
    return true;
}

QString AuthManager::getSavedUsername() const {
    return m_savedUsername;
}

QDateTime AuthManager::getLoginTime() const {
    return m_loginTime;
}
