#pragma once

#include <QSqlDatabase>
#include <QString>

class DatabaseManager final
{
public:
    explicit DatabaseManager(QString connectionName = QStringLiteral("hospital_main"));
    ~DatabaseManager();

    DatabaseManager(const DatabaseManager &) = delete;
    DatabaseManager &operator=(const DatabaseManager &) = delete;

    bool open(const QString &databasePath, QString *error = nullptr);
    bool initialize(QString *error = nullptr);
    bool isOpen() const;
    QString databasePath() const;
    QSqlDatabase database() const;

    static QString defaultDatabasePath();
    static QString passwordHash(const QString &password);

private:
    bool executeSchema(QString *error);
    bool seedData(QString *error);
    bool compactPatientIds(QString *error);
    void close();

    QString m_connectionName;
    QString m_databasePath;
    QSqlDatabase m_database;
};

