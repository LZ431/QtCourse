#include "chatclientcore.h"

#include "chatprotocol.h"

#include <QJsonArray>
#include <QMetaEnum>
#include <QTcpSocket>

namespace {
bool setError(QString *error, const QString &message)
{
    if (error) {
        *error = message;
    }
    return false;
}
}

ChatClientCore::ChatClientCore(QObject *parent)
    : QObject(parent)
    , m_socket(new QTcpSocket(this))
{
    setObjectName(QStringLiteral("ChatClientCore"));
    m_connectTimer.setSingleShot(true);
    m_connectTimer.setInterval(5000);

    connect(m_socket, &QTcpSocket::connected,
            this, &ChatClientCore::handleConnected);
    connect(m_socket, &QTcpSocket::readyRead,
            this, &ChatClientCore::handleReadyRead);
    connect(m_socket, &QTcpSocket::disconnected,
            this, &ChatClientCore::handleDisconnected);
    connect(m_socket, &QTcpSocket::errorOccurred,
            this, &ChatClientCore::handleSocketError);
    connect(&m_connectTimer, &QTimer::timeout, this, [this] {
        if (m_state == State::Connecting || m_state == State::LoggingIn) {
            if (!m_socketFailureReported) {
                emit loginFailed(QStringLiteral("连接服务器超时。"));
            }
            abortConnection();
        }
    });
}

ChatClientCore::~ChatClientCore()
{
    abortConnection();
}

bool ChatClientCore::connectToServer(
    const QString &host,
    quint16 port,
    const QString &nickname,
    QString *error)
{
    if (m_state != State::Disconnected) {
        return setError(error, QStringLiteral("当前客户端已经连接。"));
    }
    if (host.trimmed().isEmpty()) {
        return setError(error, QStringLiteral("服务器IP地址不能为空。"));
    }
    if (port == 0) {
        return setError(error, QStringLiteral("服务器端口无效。"));
    }
    if (!ChatProtocol::validateNickname(nickname, error)) {
        return false;
    }

    resetSession();
    m_nickname = nickname.trimmed();
    m_state = State::Connecting;
    m_connectTimer.start();
    emit connecting();
    m_socket->connectToHost(host.trimmed(), port);
    return true;
}

bool ChatClientCore::sendPublicMessage(const QString &text, QString *error)
{
    if (!isChatting()) {
        return setError(error, QStringLiteral("尚未连接聊天室。"));
    }
    if (!ChatProtocol::validateMessageText(text, error)) {
        return false;
    }
    return sendObject(
        ChatProtocol::makePublicMessage(m_nickname, text.trimmed()), error);
}

bool ChatClientCore::sendPrivateMessage(
    const QString &target,
    const QString &text,
    QString *error)
{
    if (!isChatting()) {
        return setError(error, QStringLiteral("尚未连接聊天室。"));
    }
    if (target.trimmed().isEmpty() || target == QStringLiteral("所有人")) {
        return setError(error, QStringLiteral("请选择私聊对象。"));
    }
    if (!ChatProtocol::validateMessageText(text, error)) {
        return false;
    }
    return sendObject(
        ChatProtocol::makePrivateMessage(m_nickname, target.trimmed(), text.trimmed()),
        error);
}

void ChatClientCore::logout()
{
    if (m_state == State::Chatting && m_socket->state() == QAbstractSocket::ConnectedState) {
        sendObject(ChatProtocol::makeLogout(m_nickname));
        m_socket->flush();
    }
    m_intentionalDisconnect = true;
    m_connectTimer.stop();
    m_socket->disconnectFromHost();
    m_state = State::Disconnected;
    m_receiveBuffer.clear();
    emit loggedOut();
}

void ChatClientCore::abortConnection()
{
    m_intentionalDisconnect = true;
    m_connectTimer.stop();
    if (m_socket->state() != QAbstractSocket::UnconnectedState) {
        m_socket->abort();
    }
    m_state = State::Disconnected;
    m_receiveBuffer.clear();
}

ChatClientCore::State ChatClientCore::state() const
{
    return m_state;
}

bool ChatClientCore::isChatting() const
{
    return m_state == State::Chatting
        && m_socket->state() == QAbstractSocket::ConnectedState;
}

QString ChatClientCore::nickname() const
{
    return m_nickname;
}

void ChatClientCore::handleConnected()
{
    if (m_state != State::Connecting) {
        return;
    }
    m_state = State::LoggingIn;
    if (!sendObject(ChatProtocol::makeLogin(m_nickname))) {
        emit loginFailed(QStringLiteral("发送登录请求失败。"));
        abortConnection();
    }
}

void ChatClientCore::handleReadyRead()
{
    QList<QJsonObject> messages;
    QString error;
    if (!ChatProtocol::decodeFrames(
            &m_receiveBuffer, m_socket->readAll(), &messages, &error)) {
        emit errorOccurred(error);
        abortConnection();
        return;
    }
    for (const QJsonObject &message : messages) {
        handleMessage(message);
    }
}

void ChatClientCore::handleDisconnected()
{
    m_connectTimer.stop();
    const State previousState = m_state;
    m_state = State::Disconnected;
    m_receiveBuffer.clear();
    if (m_intentionalDisconnect) {
        m_intentionalDisconnect = false;
        return;
    }
    if (m_serverShutdown) {
        m_serverShutdown = false;
        return;
    }
    if (previousState == State::Connecting || previousState == State::LoggingIn) {
        if (!m_socketFailureReported) {
            emit connectionFailed(QStringLiteral("服务器连接已断开。"));
        }
    } else if (previousState == State::Chatting) {
        emit connectionLost(QStringLiteral("与服务器的连接已断开。"));
    }
    m_socketFailureReported = false;
}

void ChatClientCore::handleSocketError(QAbstractSocket::SocketError)
{
    if (m_state == State::Connecting || m_state == State::LoggingIn) {
        m_socketFailureReported = true;
        emit connectionFailed(
            QStringLiteral("无法连接服务器：%1").arg(m_socket->errorString()));
    } else if (m_state == State::Chatting && !m_intentionalDisconnect) {
        emit connectionLost(
            QStringLiteral("网络错误：%1").arg(m_socket->errorString()));
    }
}

void ChatClientCore::handleMessage(const QJsonObject &message)
{
    const QString type = message.value(QStringLiteral("type")).toString();
    if (type == QStringLiteral("login_ok")) {
        if (m_state != State::LoggingIn) {
            return;
        }
        m_state = State::Chatting;
        m_connectTimer.stop();
        emit loginSucceeded(m_nickname);
        return;
    }
    if (type == QStringLiteral("error")) {
        const QString text = message.value(QStringLiteral("text")).toString(
            QStringLiteral("服务器返回未知错误。"));
        if (m_state == State::Connecting || m_state == State::LoggingIn) {
            m_intentionalDisconnect = true;
            emit loginFailed(text);
            abortConnection();
        } else {
            emit errorOccurred(text);
        }
        return;
    }
    if (type == QStringLiteral("userlist")) {
        QStringList users;
        const QJsonArray array = message.value(QStringLiteral("userlist")).toArray();
        for (const QJsonValue &value : array) {
            if (value.isString()) {
                users.append(value.toString());
            }
        }
        users.sort();
        emit userListChanged(users);
        return;
    }
    if (type == QStringLiteral("message")) {
        emit publicMessageReceived(
            message.value(QStringLiteral("sender")).toString(),
            message.value(QStringLiteral("text")).toString());
        return;
    }
    if (type == QStringLiteral("private")) {
        emit privateMessageReceived(
            message.value(QStringLiteral("sender")).toString(),
            message.value(QStringLiteral("target")).toString(),
            message.value(QStringLiteral("text")).toString());
        return;
    }
    if (type == QStringLiteral("server_shutdown")) {
        m_serverShutdown = true;
        emit serverShutdown(
            message.value(QStringLiteral("text")).toString(
                QStringLiteral("服务器已停止。")));
        return;
    }
    // newuser is informational; the authoritative state is delivered by userlist.
}

bool ChatClientCore::sendObject(const QJsonObject &message, QString *error)
{
    QByteArray frame;
    if (!ChatProtocol::encodeFrame(message, &frame, error)) {
        return false;
    }
    if (m_socket->state() != QAbstractSocket::ConnectedState
        || m_socket->write(frame) != frame.size()) {
        return setError(error, QStringLiteral("消息发送失败：%1").arg(m_socket->errorString()));
    }
    m_socket->flush();
    return true;
}

void ChatClientCore::resetSession()
{
    m_intentionalDisconnect = false;
    m_serverShutdown = false;
    m_socketFailureReported = false;
    m_receiveBuffer.clear();
    m_nickname.clear();
}
