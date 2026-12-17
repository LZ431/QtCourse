#include "chatservercore.h"

#include "chatprotocol.h"
#include "messageworker.h"
#include "serverlogthread.h"

#include <QDateTime>
#include <QHostAddress>
#include <QJsonArray>
#include <QMetaObject>
#include <QPointer>
#include <QTcpServer>
#include <QTcpSocket>
#include <QThread>

namespace {
bool setError(QString *error, const QString &message)
{
    if (error) {
        *error = message;
    }
    return false;
}
}

ChatServerCore::ChatServerCore(QObject *parent)
    : QObject(parent)
    , m_server(new QTcpServer(this))
{
    setObjectName(QStringLiteral("ChatServerCore"));
    connect(m_server, &QTcpServer::newConnection,
            this, &ChatServerCore::acceptPendingConnections);
    connect(this, &ChatServerCore::dispatchRequested,
            this, [this](quint64 requestId, const QJsonObject &request) {
                if (!m_worker) {
                    m_dispatchSlots.release();
                    m_pendingSources.remove(requestId);
                    return;
                }
                QMetaObject::invokeMethod(
                    m_worker,
                    "dispatch",
                    Qt::QueuedConnection,
                    Q_ARG(quint64, requestId),
                    Q_ARG(QJsonObject, request));
            });
    connect(this, &ChatServerCore::dispatchProcessed,
            this, &ChatServerCore::handleDispatchResult,
            Qt::QueuedConnection);
}

ChatServerCore::~ChatServerCore()
{
    stop();
}

bool ChatServerCore::start(
    const QString &address,
    quint16 port,
    const QString &logFilePath,
    QString *error)
{
    if (m_running) {
        return true;
    }
    if (address.trimmed().isEmpty()) {
        return setError(error, QStringLiteral("监听地址不能为空。"));
    }

    if (!logFilePath.isEmpty()) {
        m_logThread = new ServerLogThread(logFilePath, this);
        connect(m_logThread, &ServerLogThread::fileError,
                this, &ChatServerCore::logMessage);
        m_logThread->startLogging();
    }

    m_dispatchThread = new QThread(this);
    m_dispatchThread->setObjectName(QStringLiteral("MessageDispatchThread"));
    m_worker = new MessageWorker();
    m_worker->moveToThread(m_dispatchThread);
    connect(m_worker, &MessageWorker::processed,
            this, &ChatServerCore::dispatchProcessed,
            Qt::QueuedConnection);
    connect(m_dispatchThread, &QThread::finished,
            m_worker, &QObject::deleteLater);
    m_dispatchThread->start();

    QHostAddress hostAddress;
    if (address.trimmed() == QStringLiteral("localhost")) {
        hostAddress = QHostAddress::LocalHost;
    } else if (!hostAddress.setAddress(address.trimmed())) {
        stopBackgroundThreads();
        return setError(error, QStringLiteral("监听IP地址格式错误。"));
    }

    if (!m_server->listen(hostAddress, port)) {
        const QString listenError = m_server->errorString();
        stopBackgroundThreads();
        return setError(error, QStringLiteral("服务器启动失败：%1").arg(listenError));
    }

    m_running = true;
    emit runningChanged(true);
    writeLog(
        QStringLiteral("[server-thread=%1] 服务器启动，监听 %2:%3，消息并发许可=%4")
            .arg(reinterpret_cast<quintptr>(QThread::currentThreadId()))
            .arg(hostAddress.toString())
            .arg(m_server->serverPort())
            .arg(16));
    return true;
}

void ChatServerCore::stop()
{
    if (!m_running && !m_dispatchThread && !m_logThread) {
        return;
    }

    if (m_running) {
        const QJsonObject shutdown{
            {QStringLiteral("type"), QStringLiteral("server_shutdown")},
            {QStringLiteral("text"), QStringLiteral("服务器已停止。")},
        };
        broadcastMessage(shutdown);
        for (auto it = m_sessions.cbegin(); it != m_sessions.cend(); ++it) {
            it.key()->flush();
            it.key()->disconnectFromHost();
        }
        writeLog(QStringLiteral("服务器停止，已通知 %1 个连接").arg(m_sessions.size()));
    }

    m_server->close();
    m_sessions.clear();
    m_userSockets.clear();
    m_pendingSources.clear();
    m_dispatchQueue.clear();
    m_running = false;
    emit onlineUsersChanged({});
    emit runningChanged(false);
    stopBackgroundThreads();
}

bool ChatServerCore::isRunning() const
{
    return m_running;
}

quint16 ChatServerCore::serverPort() const
{
    return m_server->isListening() ? m_server->serverPort() : 0;
}

QStringList ChatServerCore::onlineUsers() const
{
    QStringList users = m_userSockets.keys();
    users.sort();
    return users;
}

void ChatServerCore::acceptPendingConnections()
{
    while (m_server->hasPendingConnections()) {
        registerClient(m_server->nextPendingConnection());
    }
}

void ChatServerCore::registerClient(QTcpSocket *socket)
{
    socket->setParent(this);
    m_sessions.insert(socket, {});
    connect(socket, &QTcpSocket::readyRead, this, [this, socket] {
        handleReadyRead(socket);
    });
    connect(socket, &QTcpSocket::disconnected, this, [this, socket] {
        removeClient(socket, QStringLiteral("连接断开"));
    });
    connect(socket, &QTcpSocket::errorOccurred, this,
            [this, socket](QAbstractSocket::SocketError) {
                if (m_sessions.contains(socket)) {
                    writeLog(QStringLiteral("Socket错误：%1").arg(socket->errorString()));
                }
            });
    writeLog(QStringLiteral("新的客户端连接：%1:%2")
                 .arg(socket->peerAddress().toString())
                 .arg(socket->peerPort()));
}

void ChatServerCore::handleReadyRead(QTcpSocket *socket)
{
    auto sessionIt = m_sessions.find(socket);
    if (sessionIt == m_sessions.end()) {
        return;
    }

    const QByteArray incoming = socket->readAll();
    QList<QJsonObject> messages;
    QString error;
    if (!ChatProtocol::decodeFrames(
            &sessionIt->receiveBuffer, incoming, &messages, &error)) {
        writeLog(QStringLiteral("拒绝无效JSON：%1").arg(error));
        sendError(socket, error);
        socket->disconnectFromHost();
        return;
    }

    for (const QJsonObject &message : messages) {
        handleMessage(socket, message);
    }
}

void ChatServerCore::handleMessage(QTcpSocket *socket, const QJsonObject &message)
{
    auto sessionIt = m_sessions.find(socket);
    if (sessionIt == m_sessions.end()) {
        return;
    }

    const QString type = message.value(QStringLiteral("type")).toString();
    writeLog(
        QStringLiteral("JSON received [connection-thread=%1]\n%2")
            .arg(reinterpret_cast<quintptr>(QThread::currentThreadId()))
            .arg(ChatProtocol::prettyJson(message)));

    if (!sessionIt->loggedIn) {
        if (type == QStringLiteral("login")) {
            handleLogin(socket, message);
        } else {
            sendError(socket, QStringLiteral("请先登录。"));
        }
        return;
    }

    if (type == QStringLiteral("login")) {
        sendError(socket, QStringLiteral("当前连接已经登录。"));
        return;
    }
    if (type == QStringLiteral("logout")) {
        removeClient(socket, QStringLiteral("客户端主动退出"));
        socket->disconnectFromHost();
        return;
    }
    if (type == QStringLiteral("message") || type == QStringLiteral("private")) {
        QJsonObject normalized = message;
        normalized.insert(QStringLiteral("sender"), sessionIt->nickname);
        const quint64 requestId = ++m_nextRequestId;
        m_dispatchQueue.enqueue({requestId, socket, normalized});
        pumpDispatchQueue();
        return;
    }

    sendError(socket, QStringLiteral("未知消息类型：%1").arg(type));
}

void ChatServerCore::pumpDispatchQueue()
{
    while (!m_dispatchQueue.isEmpty() && m_dispatchSlots.tryAcquire(1)) {
        const PendingDispatch pending = m_dispatchQueue.dequeue();
        m_pendingSources.insert(pending.requestId, pending.source);
        emit dispatchRequested(pending.requestId, pending.request);
    }
}

void ChatServerCore::handleLogin(QTcpSocket *socket, const QJsonObject &message)
{
    auto sessionIt = m_sessions.find(socket);
    if (sessionIt == m_sessions.end()) {
        return;
    }

    const QString nickname =
        message.value(QStringLiteral("username")).toString().trimmed();
    QString error;
    if (!ChatProtocol::validateNickname(nickname, &error)) {
        sendError(socket, error);
        return;
    }
    if (m_userSockets.contains(nickname)) {
        sendError(socket, QStringLiteral("昵称“%1”已被使用。").arg(nickname));
        return;
    }

    sessionIt->nickname = nickname;
    sessionIt->loggedIn = true;
    m_userSockets.insert(nickname, socket);
    sendMessage(
        socket,
        {
            {QStringLiteral("type"), QStringLiteral("login_ok")},
            {QStringLiteral("username"), nickname},
        });
    broadcastMessage(
        {
            {QStringLiteral("type"), QStringLiteral("newuser")},
            {QStringLiteral("username"), nickname},
        },
        socket);
    broadcastUserList();
    emitOnlineUsers();
    writeLog(QStringLiteral("用户 %1 登录成功，当前在线 %2 人")
                 .arg(nickname)
                 .arg(m_userSockets.size()));
}

void ChatServerCore::handleDispatchResult(
    quint64 requestId,
    bool success,
    const QJsonObject &outbound,
    const QStringList &targetUsers,
    bool broadcast,
    const QString &logText,
    const QString &errorText)
{
    m_dispatchSlots.release();
    QTcpSocket *sourceSocket = m_pendingSources.take(requestId);
    if (!logText.isEmpty()) {
        writeLog(logText);
    }

    if (!success) {
        if (sourceSocket) {
            sendError(sourceSocket, errorText);
        }
        pumpDispatchQueue();
        return;
    }

    if (broadcast) {
        broadcastMessage(outbound);
        pumpDispatchQueue();
        return;
    }

    if (targetUsers.isEmpty()) {
        if (sourceSocket) {
            sendError(sourceSocket, QStringLiteral("私聊目标无效。"));
        }
        pumpDispatchQueue();
        return;
    }

    const QString target = targetUsers.first();
    QTcpSocket *targetSocket = m_userSockets.value(target, nullptr);
    if (!targetSocket) {
        if (sourceSocket) {
            sendError(sourceSocket, QStringLiteral("用户“%1”不在线。").arg(target));
        }
        writeLog(QStringLiteral("私聊失败：目标用户 %1 不在线").arg(target));
        pumpDispatchQueue();
        return;
    }

    sendMessage(targetSocket, outbound);
    if (sourceSocket && sourceSocket != targetSocket) {
        sendMessage(sourceSocket, outbound);
    }
    pumpDispatchQueue();
}

void ChatServerCore::removeClient(QTcpSocket *socket, const QString &reason)
{
    auto sessionIt = m_sessions.find(socket);
    if (sessionIt == m_sessions.end()) {
        return;
    }

    const bool wasLoggedIn = sessionIt->loggedIn;
    const QString nickname = sessionIt->nickname;
    m_sessions.erase(sessionIt);
    if (wasLoggedIn && m_userSockets.value(nickname) == socket) {
        m_userSockets.remove(nickname);
        writeLog(QStringLiteral("用户 %1 退出：%2").arg(nickname, reason));
        broadcastUserList();
        emitOnlineUsers();
    } else {
        writeLog(QStringLiteral("未登录连接关闭：%1").arg(reason));
    }
    socket->deleteLater();
}

bool ChatServerCore::sendMessage(QTcpSocket *socket, const QJsonObject &message)
{
    if (!socket || socket->state() != QAbstractSocket::ConnectedState) {
        return false;
    }
    QByteArray frame;
    QString error;
    if (!ChatProtocol::encodeFrame(message, &frame, &error)
        || socket->write(frame) != frame.size()) {
        writeLog(QStringLiteral("发送JSON失败：%1").arg(error));
        return false;
    }
    socket->flush();
    return true;
}

void ChatServerCore::sendError(QTcpSocket *socket, const QString &text)
{
    sendMessage(socket, ChatProtocol::makeError(text));
    writeLog(QStringLiteral("向客户端发送错误：%1").arg(text));
}

void ChatServerCore::broadcastMessage(
    const QJsonObject &message,
    QTcpSocket *excludedSocket)
{
    for (auto it = m_sessions.cbegin(); it != m_sessions.cend(); ++it) {
        if (!it->loggedIn || it.key() == excludedSocket) {
            continue;
        }
        sendMessage(it.key(), message);
    }
}

void ChatServerCore::broadcastUserList()
{
    QJsonArray array;
    const QStringList users = onlineUsers();
    for (const QString &user : users) {
        array.append(user);
    }
    const QJsonObject userList{
        {QStringLiteral("type"), QStringLiteral("userlist")},
        {QStringLiteral("userlist"), array},
    };
    broadcastMessage(userList);
}

void ChatServerCore::emitOnlineUsers()
{
    emit onlineUsersChanged(onlineUsers());
}

void ChatServerCore::writeLog(const QString &text)
{
    const QString line =
        QStringLiteral("%1  %2")
            .arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss.zzz")), text);
    emit logMessage(line);
    if (m_logThread) {
        m_logThread->enqueue(line);
    }
}

void ChatServerCore::stopBackgroundThreads()
{
    for (auto it = m_pendingSources.cbegin(); it != m_pendingSources.cend(); ++it) {
        m_dispatchSlots.release();
    }
    m_pendingSources.clear();
    m_dispatchQueue.clear();

    if (m_dispatchThread) {
        m_dispatchThread->quit();
        m_dispatchThread->wait();
        m_dispatchThread->deleteLater();
        m_dispatchThread = nullptr;
        m_worker = nullptr;
    }
    if (m_logThread) {
        m_logThread->stopLogging();
        m_logThread->deleteLater();
        m_logThread = nullptr;
    }
}
