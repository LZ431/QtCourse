#pragma once

#include <QHash>
#include <QJsonObject>
#include <QObject>
#include <QQueue>
#include <QSemaphore>
#include <QStringList>

class MessageWorker;
class QTcpServer;
class QTcpSocket;
class QThread;
class ServerLogThread;

class ChatServerCore final : public QObject
{
    Q_OBJECT

public:
    explicit ChatServerCore(QObject *parent = nullptr);
    ~ChatServerCore() override;

    bool start(
        const QString &address,
        quint16 port,
        const QString &logFilePath = {},
        QString *error = nullptr);
    void stop();

    bool isRunning() const;
    quint16 serverPort() const;
    QStringList onlineUsers() const;

signals:
    void runningChanged(bool running);
    void logMessage(const QString &line);
    void onlineUsersChanged(const QStringList &users);
    void dispatchRequested(quint64 requestId, const QJsonObject &request);
    void dispatchProcessed(
        quint64 requestId,
        bool success,
        const QJsonObject &outbound,
        const QStringList &targetUsers,
        bool broadcast,
        const QString &logText,
        const QString &errorText);

private:
    struct ClientSession {
        QByteArray receiveBuffer;
        QString nickname;
        bool loggedIn = false;
    };
    struct PendingDispatch {
        quint64 requestId = 0;
        QTcpSocket *source = nullptr;
        QJsonObject request;
    };

    void acceptPendingConnections();
    void registerClient(QTcpSocket *socket);
    void handleReadyRead(QTcpSocket *socket);
    void handleMessage(QTcpSocket *socket, const QJsonObject &message);
    void pumpDispatchQueue();
    void handleLogin(QTcpSocket *socket, const QJsonObject &message);
    void handleDispatchResult(
        quint64 requestId,
        bool success,
        const QJsonObject &outbound,
        const QStringList &targetUsers,
        bool broadcast,
        const QString &logText,
        const QString &errorText);
    void removeClient(QTcpSocket *socket, const QString &reason);

    bool sendMessage(QTcpSocket *socket, const QJsonObject &message);
    void sendError(QTcpSocket *socket, const QString &text);
    void broadcastMessage(
        const QJsonObject &message,
        QTcpSocket *excludedSocket = nullptr);
    void broadcastUserList();
    void emitOnlineUsers();
    void writeLog(const QString &text);
    void stopBackgroundThreads();

    QTcpServer *m_server = nullptr;
    QThread *m_dispatchThread = nullptr;
    MessageWorker *m_worker = nullptr;
    ServerLogThread *m_logThread = nullptr;

    QHash<QTcpSocket *, ClientSession> m_sessions;
    QHash<QString, QTcpSocket *> m_userSockets;
    QHash<quint64, QTcpSocket *> m_pendingSources;
    QQueue<PendingDispatch> m_dispatchQueue;
    QSemaphore m_dispatchSlots{16};
    quint64 m_nextRequestId = 0;
    bool m_running = false;
};

