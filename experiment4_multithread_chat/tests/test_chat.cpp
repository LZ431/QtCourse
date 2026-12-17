#include "chatclientcore.h"
#include "chatprotocol.h"
#include "chatservercore.h"

#include <QFile>
#include <QSignalSpy>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QtTest>

namespace {
template <typename Predicate>
bool waitUntil(Predicate predicate, int timeoutMs = 4000)
{
    QElapsedTimer timer;
    timer.start();
    while (!predicate() && timer.elapsed() < timeoutMs) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 50);
        QTest::qWait(10);
    }
    return predicate();
}

bool connectClient(
    ChatClientCore &client,
    quint16 port,
    const QString &nickname)
{
    QString error;
    return client.connectToServer(
               QStringLiteral("127.0.0.1"), port, nickname, &error)
        && waitUntil([&client] { return client.isChatting(); });
}

quint16 findFreePort()
{
    QTcpServer probe;
    if (!probe.listen(QHostAddress::LocalHost, 0)) {
        return 0;
    }
    return probe.serverPort();
}
}

class ChatTests final : public QObject
{
    Q_OBJECT

private slots:
    void protocolFramesAndValidation();
    void threeClientsBroadcastPrivateAndLogout();
    void duplicateNicknameAndMalformedJson();
    void rapidMessagesAndServerReconnect();
};

void ChatTests::protocolFramesAndValidation()
{
    QByteArray buffer;
    QList<QJsonObject> messages;
    QString error;
    QByteArray frame;
    QVERIFY(ChatProtocol::encodeFrame(
        ChatProtocol::makePublicMessage(QStringLiteral("刘泽"), QStringLiteral("你好")),
        &frame,
        &error));
    QVERIFY(frame.endsWith('\n'));
    QVERIFY(ChatProtocol::decodeFrames(
        &buffer, frame.left(5), &messages, &error));
    QCOMPARE(messages.size(), 0);
    QVERIFY(ChatProtocol::decodeFrames(
        &buffer, frame.mid(5), &messages, &error));
    QCOMPARE(messages.size(), 1);
    QCOMPARE(messages.first().value(QStringLiteral("text")).toString(), QStringLiteral("你好"));

    QVERIFY(!ChatProtocol::validateNickname(QStringLiteral("A"), &error));
    QVERIFY(!ChatProtocol::validateNickname(QStringLiteral("带 空格"), &error));
    QVERIFY(!ChatProtocol::validateNickname(QStringLiteral("所有人"), &error));
    QVERIFY(ChatProtocol::validateNickname(QStringLiteral("刘泽"), &error));
    QVERIFY(!ChatProtocol::validateMessageText(QString(), &error));
    QVERIFY(ChatProtocol::validateMessageText(QStringLiteral("正常消息"), &error));
}

void ChatTests::threeClientsBroadcastPrivateAndLogout()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());

    ChatServerCore server;
    QString error;
    QVERIFY2(server.start(
                 QStringLiteral("127.0.0.1"),
                 findFreePort(),
                 directory.filePath(QStringLiteral("server.log")),
                 &error),
             qPrintable(error));
    const quint16 port = server.serverPort();

    ChatClientCore alice;
    ChatClientCore bob;
    ChatClientCore carol;
    QSignalSpy aliceUsers(&alice, &ChatClientCore::userListChanged);
    QSignalSpy bobUsers(&bob, &ChatClientCore::userListChanged);
    QSignalSpy carolUsers(&carol, &ChatClientCore::userListChanged);
    QSignalSpy alicePublic(&alice, &ChatClientCore::publicMessageReceived);
    QSignalSpy bobPublic(&bob, &ChatClientCore::publicMessageReceived);
    QSignalSpy carolPublic(&carol, &ChatClientCore::publicMessageReceived);
    QSignalSpy alicePrivate(&alice, &ChatClientCore::privateMessageReceived);
    QSignalSpy bobPrivate(&bob, &ChatClientCore::privateMessageReceived);
    QSignalSpy carolPrivate(&carol, &ChatClientCore::privateMessageReceived);

    QVERIFY(connectClient(alice, port, QStringLiteral("刘泽")));
    QVERIFY(connectClient(bob, port, QStringLiteral("李梅")));
    QVERIFY(connectClient(carol, port, QStringLiteral("王强")));

    QVERIFY(waitUntil([&] {
        return aliceUsers.value(aliceUsers.size() - 1).at(0).toStringList().size() == 3;
    }));
    QCOMPARE(aliceUsers.last().at(0).toStringList(),
             server.onlineUsers());
    QCOMPARE(server.onlineUsers(),
             QStringList({QStringLiteral("刘泽"), QStringLiteral("李梅"), QStringLiteral("王强")}));

    QVERIFY(alice.sendPublicMessage(QStringLiteral("欢迎来到聊天室"), &error));
    QVERIFY(waitUntil([&] {
        return alicePublic.size() == 1 && bobPublic.size() == 1 && carolPublic.size() == 1;
    }));
    for (QSignalSpy *spy : {&alicePublic, &bobPublic, &carolPublic}) {
        QCOMPARE(spy->first().at(0).toString(), QStringLiteral("刘泽"));
        QCOMPARE(spy->first().at(1).toString(), QStringLiteral("欢迎来到聊天室"));
    }

    QVERIFY(alice.sendPrivateMessage(
        QStringLiteral("李梅"), QStringLiteral("私聊测试内容"), &error));
    QVERIFY(waitUntil([&] {
        return bobPrivate.size() == 1 && alicePrivate.size() == 1;
    }));
    QCOMPARE(bobPrivate.first().at(0).toString(), QStringLiteral("刘泽"));
    QCOMPARE(bobPrivate.first().at(1).toString(), QStringLiteral("李梅"));
    QCOMPARE(bobPrivate.first().at(2).toString(), QStringLiteral("私聊测试内容"));
    QCOMPARE(carolPrivate.size(), 0);

    bob.logout();
    QVERIFY(waitUntil([&] {
        return !server.onlineUsers().contains(QStringLiteral("李梅"))
            && aliceUsers.last().at(0).toStringList().size() == 2;
    }));
    QCOMPARE(carolUsers.last().at(0).toStringList().size(), 2);

    server.stop();
    QVERIFY(QFile::exists(directory.filePath(QStringLiteral("server.log"))));
}

void ChatTests::duplicateNicknameAndMalformedJson()
{
    QTemporaryDir directory;
    ChatServerCore server;
    QString error;
    QVERIFY(server.start(
        QStringLiteral("127.0.0.1"),
        findFreePort(),
        directory.filePath(QStringLiteral("server.log")),
        &error));
    const quint16 port = server.serverPort();

    ChatClientCore first;
    QVERIFY(connectClient(first, port, QStringLiteral("刘泽")));

    ChatClientCore duplicate;
    QSignalSpy loginFailures(&duplicate, &ChatClientCore::loginFailed);
    QVERIFY(duplicate.connectToServer(
        QStringLiteral("127.0.0.1"), port, QStringLiteral("刘泽"), &error));
    QVERIFY(waitUntil([&] { return loginFailures.size() == 1; }));
    QVERIFY(loginFailures.first().at(0).toString().contains(QStringLiteral("已被使用")));
    QVERIFY(!duplicate.isChatting());

    QTcpSocket malformed;
    malformed.connectToHost(QHostAddress::LocalHost, port);
    QVERIFY(malformed.waitForConnected(2000));
    malformed.write("not-json\n");
    malformed.flush();
    QVERIFY(malformed.waitForDisconnected(2000) || waitUntil([&] {
        return malformed.state() == QAbstractSocket::UnconnectedState;
    }));
    QVERIFY(server.isRunning());
    QCOMPARE(server.onlineUsers(), QStringList({QStringLiteral("刘泽")}));

    first.logout();
    server.stop();
}

void ChatTests::rapidMessagesAndServerReconnect()
{
    QTemporaryDir directory;
    ChatServerCore server;
    QString error;
    QVERIFY(server.start(
        QStringLiteral("127.0.0.1"),
        findFreePort(),
        directory.filePath(QStringLiteral("server.log")),
        &error));
    const quint16 port = server.serverPort();

    ChatClientCore sender;
    ChatClientCore receiver;
    QVERIFY(connectClient(sender, port, QStringLiteral("刘泽")));
    QVERIFY(connectClient(receiver, port, QStringLiteral("李梅")));

    QSignalSpy received(&receiver, &ChatClientCore::publicMessageReceived);
    constexpr int messageCount = 30;
    for (int index = 0; index < messageCount; ++index) {
        QVERIFY(sender.sendPublicMessage(
            QStringLiteral("快速消息-%1").arg(index), &error));
    }
    QVERIFY(waitUntil([&] { return received.size() == messageCount; }, 7000));
    QCOMPARE(received.size(), messageCount);
    for (int index = 0; index < messageCount; ++index) {
        QCOMPARE(received.at(index).at(1).toString(), QStringLiteral("快速消息-%1").arg(index));
    }

    QSignalSpy shutdownReceiver(&receiver, &ChatClientCore::serverShutdown);
    server.stop();
    QVERIFY(waitUntil([&] { return shutdownReceiver.size() == 1; }));
    QVERIFY(waitUntil([&] {
        return sender.state() == ChatClientCore::State::Disconnected
            && receiver.state() == ChatClientCore::State::Disconnected;
    }));

    QVERIFY(server.start(
        QStringLiteral("127.0.0.1"),
        port,
        directory.filePath(QStringLiteral("server.log")),
        &error));
    QVERIFY(connectClient(sender, port, QStringLiteral("刘泽")));
    QVERIFY(connectClient(receiver, port, QStringLiteral("李梅")));
    QCOMPARE(server.onlineUsers(), QStringList({QStringLiteral("刘泽"), QStringLiteral("李梅")}));

    sender.logout();
    receiver.logout();
    server.stop();
}

QTEST_GUILESS_MAIN(ChatTests)
#include "test_chat.moc"

