#ifndef AUTH_MANAGER_H
#define AUTH_MANAGER_H

#include <QObject>
#include <QString>
#include <QDateTime>

/**
 * @brief 认证管理器
 * 
 * 管理用户登录状态、Token验证和自动登录
 */
class AuthManager : public QObject {
    Q_OBJECT

public:
    static AuthManager& instance();

    /**
     * @brief 检查是否有保存的登录凭证
     * @return true 有保存的凭证
     */
    bool hasSavedCredentials() const;

    /**
     * @brief 验证当前登录状态是否有效
     * @return true 登录有效
     */
    bool isLoggedIn() const;

    /**
     * @brief 验证Token是否有效（向服务器验证）
     * @param callback 验证完成回调，参数为是否有效
     */
    void validateToken(std::function<void(bool)> callback);

    /**
     * @brief 保存登录凭证到本地
     * @param userId 用户ID
     * @param username 用户名
     * @param token 登录令牌
     * @param role 用户角色
     * @param nickname 昵称
     */
    void saveCredentials(qint64 userId, const QString& username, 
                         const QString& token, const QString& role,
                         const QString& nickname);

    /**
     * @brief 清除保存的登录凭证
     */
    void clearCredentials();

    /**
     * @brief 加载保存的凭证到TcpClient
     * @return true 加载成功
     */
    bool loadCredentialsToClient();

    /**
     * @brief 获取保存的用户名
     */
    QString getSavedUsername() const;

    /**
     * @brief 获取保存的登录时间
     */
    QDateTime getLoginTime() const;

signals:
    /**
     * @brief 验证完成信号
     * @param success 是否验证成功
     * @param message 提示信息
     */
    void validationCompleted(bool success, const QString& message);

private:
    explicit AuthManager(QObject* parent = nullptr);
    ~AuthManager() override;
    AuthManager(const AuthManager&) = delete;
    AuthManager& operator=(const AuthManager&) = delete;

    // 配置文件路径
    QString getConfigPath() const;
    
    // 加密/解密敏感数据（简单实现）
    QString encrypt(const QString& data) const;
    QString decrypt(const QString& data) const;

    // 保存的数据
    qint64 m_savedUserId = -1;
    QString m_savedUsername;
    QString m_savedToken;
    QString m_savedRole;
    QString m_savedNickname;
    QDateTime m_loginTime;
    bool m_credentialsLoaded = false;
};

#endif // AUTH_MANAGER_H
