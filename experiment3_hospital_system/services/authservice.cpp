#include "authservice.h"

#include "database/databasemanager.h"

#include <QSqlError>
#include <QSqlQuery>

AuthService::AuthService(const DatabaseManager &database)
    : m_database(database)
{
}

bool AuthService::authenticate(
    const QString &username,
    const QString &password,
    AuthenticatedUser *user,
    QString *error) const
{
    const QString trimmedUsername = username.trimmed();
    if (trimmedUsername.isEmpty() || password.isEmpty()) {
        if (error) {
            *error = QStringLiteral("用户名和密码不能为空。");
        }
        return false;
    }

    QSqlQuery query(m_database.database());
    query.prepare(
        QStringLiteral("SELECT ID, FULLNAME, USERNAME, PASSWORD "
                       "FROM \"User\" WHERE USERNAME = ?"));
    query.addBindValue(trimmedUsername);
    if (!query.exec()) {
        if (error) {
            *error = QStringLiteral("查询登录账号失败：%1").arg(query.lastError().text());
        }
        return false;
    }

    if (!query.next()) {
        if (error) {
            *error = QStringLiteral("用户名或密码错误。");
        }
        return false;
    }

    const QString storedHash = query.value(3).toString();
    if (storedHash != DatabaseManager::passwordHash(password)) {
        if (error) {
            *error = QStringLiteral("用户名或密码错误。");
        }
        return false;
    }

    if (user) {
        user->id = query.value(0).toInt();
        user->fullName = query.value(1).toString();
        user->username = query.value(2).toString();
    }
    return true;
}

