#pragma once

#include <QByteArray>
#include <QJsonObject>
#include <QList>
#include <QString>

namespace ChatProtocol {

inline constexpr quint16 defaultPort = 45454;
inline constexpr int maximumFrameSize = 64 * 1024;
inline constexpr int maximumMessageCharacters = 1000;
inline constexpr int minimumNicknameLength = 2;
inline constexpr int maximumNicknameLength = 20;

bool encodeFrame(const QJsonObject &message, QByteArray *frame, QString *error = nullptr);
bool decodeFrames(
    QByteArray *buffer,
    const QByteArray &incoming,
    QList<QJsonObject> *messages,
    QString *error = nullptr);

bool validateNickname(const QString &nickname, QString *error = nullptr);
bool validateMessageText(const QString &text, QString *error = nullptr);

QJsonObject makeError(const QString &text);
QJsonObject makeLogin(const QString &username);
QJsonObject makeLogout(const QString &username);
QJsonObject makePublicMessage(const QString &sender, const QString &text);
QJsonObject makePrivateMessage(
    const QString &sender,
    const QString &target,
    const QString &text);

QString prettyJson(const QJsonObject &message);

}

