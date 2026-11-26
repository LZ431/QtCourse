#pragma once

#include <QString>

class DatabaseManager;

struct AuthenticatedUser {
    int id = 0;
    QString fullName;
    QString username;
};

class AuthService final
{
public:
    explicit AuthService(const DatabaseManager &database);

    bool authenticate(
        const QString &username,
        const QString &password,
        AuthenticatedUser *user,
        QString *error = nullptr) const;

private:
    const DatabaseManager &m_database;
};

