#include "serverwindow.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication application(argc, argv);
    QApplication::setApplicationName(QStringLiteral("ChatServer"));
    QApplication::setApplicationDisplayName(QStringLiteral("多用户聊天室服务器"));
    QApplication::setOrganizationName(QStringLiteral("DGUT"));
    QApplication::setStyle(QStringLiteral("Fusion"));

    ServerWindow window;
    window.show();
    return application.exec();
}
