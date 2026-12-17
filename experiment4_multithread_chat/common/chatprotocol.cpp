#include "chatprotocol.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QRegularExpression>

namespace {
bool setError(QString *error, const QString &message)
{
    if (error) {
        *error = message;
    }
    return false;
}
}

namespace ChatProtocol {

bool encodeFrame(const QJsonObject &message, QByteArray *frame, QString *error)
{
    if (!frame) {
        return setError(error, QStringLiteral("目标缓冲区为空。"));
    }
    *frame = QJsonDocument(message).toJson(QJsonDocument::Compact);
    *frame += '\n';
    if (frame->size() > maximumFrameSize) {
        frame->clear();
        return setError(error, QStringLiteral("消息长度超过网络帧上限。"));
    }
    return true;
}

bool decodeFrames(
    QByteArray *buffer,
    const QByteArray &incoming,
    QList<QJsonObject> *messages,
    QString *error)
{
    if (!buffer || !messages) {
        return setError(error, QStringLiteral("解码参数无效。"));
    }
    if (incoming.size() > maximumFrameSize) {
        buffer->clear();
        return setError(error, QStringLiteral("收到的数据超过最大限制。"));
    }

    buffer->append(incoming);
    while (true) {
        const qsizetype delimiter = buffer->indexOf('\n');
        if (delimiter < 0) {
            break;
        }

        QByteArray line = buffer->left(delimiter).trimmed();
        buffer->remove(0, delimiter + 1);
        if (line.isEmpty()) {
            continue;
        }
        if (line.size() > maximumFrameSize) {
            buffer->clear();
            return setError(error, QStringLiteral("收到的JSON消息过长。"));
        }

        QJsonParseError parseError;
        const QJsonDocument document = QJsonDocument::fromJson(line, &parseError);
        if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
            messages->clear();
            return setError(error, QStringLiteral("JSON格式错误：%1").arg(parseError.errorString()));
        }
        messages->append(document.object());
    }

    if (buffer->size() > maximumFrameSize) {
        buffer->clear();
        return setError(error, QStringLiteral("尚未收到完整分隔符，数据长度已超出限制。"));
    }
    return true;
}

bool validateNickname(const QString &nickname, QString *error)
{
    const QString value = nickname.trimmed();
    if (value.size() < minimumNicknameLength || value.size() > maximumNicknameLength) {
        return setError(error, QStringLiteral("昵称长度应为2～20个字符。"));
    }
    if (value == QStringLiteral("所有人")) {
        return setError(error, QStringLiteral("“所有人”是系统保留名称。"));
    }
    if (value.contains(QRegularExpression(QStringLiteral("\\s")))) {
        return setError(error, QStringLiteral("昵称不能包含空白字符。"));
    }
    return true;
}

bool validateMessageText(const QString &text, QString *error)
{
    if (text.trimmed().isEmpty()) {
        return setError(error, QStringLiteral("消息内容不能为空。"));
    }
    if (text.size() > maximumMessageCharacters) {
        return setError(error, QStringLiteral("单条消息不能超过1000个字符。"));
    }
    return true;
}

QJsonObject makeError(const QString &text)
{
    return {
        {QStringLiteral("type"), QStringLiteral("error")},
        {QStringLiteral("text"), text},
    };
}

QJsonObject makeLogin(const QString &username)
{
    return {
        {QStringLiteral("type"), QStringLiteral("login")},
        {QStringLiteral("username"), username},
    };
}

QJsonObject makeLogout(const QString &username)
{
    return {
        {QStringLiteral("type"), QStringLiteral("logout")},
        {QStringLiteral("username"), username},
    };
}

QJsonObject makePublicMessage(const QString &sender, const QString &text)
{
    return {
        {QStringLiteral("type"), QStringLiteral("message")},
        {QStringLiteral("sender"), sender},
        {QStringLiteral("text"), text},
    };
}

QJsonObject makePrivateMessage(
    const QString &sender,
    const QString &target,
    const QString &text)
{
    return {
        {QStringLiteral("type"), QStringLiteral("private")},
        {QStringLiteral("sender"), sender},
        {QStringLiteral("target"), target},
        {QStringLiteral("text"), text},
    };
}

QString prettyJson(const QJsonObject &message)
{
    return QString::fromUtf8(QJsonDocument(message).toJson(QJsonDocument::Indented)).trimmed();
}

}
