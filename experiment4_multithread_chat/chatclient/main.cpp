#include "clientwindow.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication application(argc, argv);
    QApplication::setApplicationName(QStringLiteral("ChatClient"));
    QApplication::setApplicationDisplayName(QStringLiteral("多用户聊天室客户端"));
    QApplication::setOrganizationName(QStringLiteral("DGUT"));
    QApplication::setStyle(QStringLiteral("Fusion"));

    ClientWindow window;
    window.show();
    return application.exec();
}
