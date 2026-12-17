#include "chatclient/clientwindow.h"
#include "chatserver/serverwindow.h"

#include <QApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QListWidget>
#include <QTcpServer>
#include <QtTest>

namespace {
// Capture layouts after the .ui forms have been generated.
bool saveWidget(QWidget *widget, const QString &path)
{
    QApplication::processEvents();
    QTest::qWait(80);
    return widget->grab().save(path, "PNG");
}

template <typename Predicate>
bool waitUntil(Predicate predicate, int timeoutMs = 5000)
{
    QElapsedTimer timer;
    timer.start();
    while (!predicate() && timer.elapsed() < timeoutMs) {
        QApplication::processEvents(QEventLoop::AllEvents, 50);
        QTest::qWait(15);
    }
    return predicate();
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

int main(int argc, char *argv[])
{
    QApplication application(argc, argv);
    QApplication::setApplicationName(QStringLiteral("ChatScreenshots"));
    QApplication::setOrganizationName(QStringLiteral("DGUT"));
    QApplication::setStyle(QStringLiteral("Fusion"));

    const QString outputDirectory =
        application.arguments().value(1, QStringLiteral("docs/screenshots"));
    if (!QDir().mkpath(outputDirectory)) {
        return 1;
    }

    ClientWindow loginWindow;
    loginWindow.resize(920, 680);
    loginWindow.show();
    QTest::qWait(120);
    if (!saveWidget(
            &loginWindow,
            outputDirectory + QStringLiteral("/01-client-login.png"))) {
        return 2;
    }
    loginWindow.close();

    const quint16 port = findFreePort();
    if (port == 0) {
        return 3;
    }

    ServerWindow serverWindow;
    serverWindow.resize(940, 650);
    serverWindow.setPort(port);
    serverWindow.show();
    QTest::qWait(80);

    QString error;
    if (!serverWindow.startServer(QStringLiteral("127.0.0.1"), port, &error)) {
        qCritical("%s", qPrintable(error));
        return 4;
    }

    ClientWindow alice;
    ClientWindow bob;
    ClientWindow carol;
    for (ClientWindow *window : {&alice, &bob, &carol}) {
        window->resize(920, 680);
        window->show();
    }
    alice.move(20, 20);
    bob.move(90, 70);
    carol.move(160, 120);

    if (!alice.connectAs(QStringLiteral("127.0.0.1"), port, QStringLiteral("刘泽"), &error)
        || !bob.connectAs(QStringLiteral("127.0.0.1"), port, QStringLiteral("李梅"), &error)
        || !carol.connectAs(QStringLiteral("127.0.0.1"), port, QStringLiteral("王强"), &error)) {
        qCritical("%s", qPrintable(error));
        return 5;
    }
    if (!waitUntil([&] {
            return alice.isChatting() && bob.isChatting() && carol.isChatting();
        })) {
        return 6;
    }

    if (!alice.sendPublicMessage(QStringLiteral("大家好，欢迎来到聊天室"), &error)
        || !bob.sendPublicMessage(QStringLiteral("收到，实验四测试开始"), &error)
        || !alice.sendPrivateMessage(
            QStringLiteral("李梅"), QStringLiteral("私聊：请确认用户列表"), &error)) {
        qCritical("%s", qPrintable(error));
        return 7;
    }
    QTest::qWait(500);

    if (!saveWidget(
            &alice,
            outputDirectory + QStringLiteral("/02-client-group-chat.png"))) {
        return 8;
    }
    if (!saveWidget(
            &bob,
            outputDirectory + QStringLiteral("/03-client-private-chat.png"))) {
        return 9;
    }

    bob.logout();
    if (!waitUntil([&] {
            return alice.findChild<QListWidget *>(QStringLiteral("userList"))
                && alice.findChild<QListWidget *>(QStringLiteral("userList"))
                       ->count() == 2;
        })) {
        return 10;
    }
    if (!saveWidget(
            &alice,
            outputDirectory + QStringLiteral("/04-client-user-list-after-logout.png"))) {
        return 11;
    }

    if (!saveWidget(
            &serverWindow,
            outputDirectory + QStringLiteral("/05-server-json-log.png"))) {
        return 12;
    }
    serverWindow.stopServer();
    carol.logout();
    alice.logout();

    return 0;
}
