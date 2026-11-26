#include "database/databasemanager.h"
#include "mainwindow.h"

#include <QApplication>
#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QMessageBox>

int main(int argc, char *argv[])
{
    QApplication application(argc, argv);
    QApplication::setApplicationName(QStringLiteral("HospitalSystem"));
    QApplication::setApplicationDisplayName(QStringLiteral("医院诊疗信息系统"));
    QApplication::setOrganizationName(QStringLiteral("DGUT"));
    QApplication::setStyle(QStringLiteral("Fusion"));

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("Qt SQL 实验三：医院患者信息管理"));
    parser.addHelpOption();
    const QCommandLineOption databaseOption(
        {QStringLiteral("d"), QStringLiteral("database")},
        QStringLiteral("指定 SQLite 数据库文件路径。"),
        QStringLiteral("path"));
    const QCommandLineOption initializeOnlyOption(
        QStringLiteral("initialize-only"),
        QStringLiteral("只初始化数据库，然后退出。"));
    parser.addOption(databaseOption);
    parser.addOption(initializeOnlyOption);
    parser.process(application);

    const QString databasePath =
        parser.isSet(databaseOption) ? parser.value(databaseOption)
                                     : DatabaseManager::defaultDatabasePath();

    DatabaseManager database;
    QString error;
    if (!database.open(databasePath, &error) || !database.initialize(&error)) {
        QMessageBox::critical(
            nullptr,
            QStringLiteral("数据库错误"),
            QStringLiteral("程序无法连接或初始化数据库。\n\n%1\n\n数据库路径：%2")
                .arg(error, databasePath));
        return 1;
    }

    if (parser.isSet(initializeOnlyOption)) {
        return 0;
    }

    MainWindow window(database);
    window.show();
    return application.exec();
}

