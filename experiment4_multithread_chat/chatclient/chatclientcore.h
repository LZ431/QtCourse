#pragma once

#include <QByteArray>
#include <QAbstractSocket>
#include <QJsonObject>
#include <QObject>
#include <QStringList>
#include <QTimer>

class QTcpSocket;

class ChatClientCore final : public QObject
{
    Q_OBJECT

public:
    enum class State {
        Disconnected,
        Connecting,
        LoggingIn,
        Chatting,
    };
    Q_ENUM(State)

    explicit ChatClientCore(QObject *parent = nullptr);
    ~ChatClientCore() override;

    bool connectToServer(
        const QString &host,
        quint16 port,
        const QString &nickname,
        QString *error = nullptr);
    bool sendPublicMessage(const QString &text, QString *error = nullptr);
    bool sendPrivateMessage(
        const QString &target,
        const QString &text,
        QString *error = nullptr);
    void logout();
    void abortConnection();

    State state() const;
    bool isChatting() const;
    QString nickname() const;

signals:
    void connecting();
    void loginSucceeded(const QString &nickname);
    void loginFailed(const QString &reason);
    void connectionFailed(const QString &reason);
    void connectionLost(const QString &reason);
    void loggedOut();
    void serverShutdown(const QString &reason);
    void userListChanged(const QStringList &users);
    void publicMessageReceived(const QString &sender, const QString &text);
    void privateMessageReceived(
        const QString &sender,
        const QString &target,
        const QString &text);
    void errorOccurred(const QString &reason);

private:
    void handleConnected();
    void handleReadyRead();
    void handleDisconnected();
    void handleSocketError(QAbstractSocket::SocketError error);
    void handleMessage(const QJsonObject &message);
    bool sendObject(const QJsonObject &message, QString *error = nullptr);
    void resetSession();

    QTcpSocket *m_socket = nullptr;
    QTimer m_connectTimer;
    QByteArray m_receiveBuffer;
    QString m_nickname;
    State m_state = State::Disconnected;
    bool m_intentionalDisconnect = false;
    bool m_serverShutdown = false;
    bool m_socketFailureReported = false;
};

