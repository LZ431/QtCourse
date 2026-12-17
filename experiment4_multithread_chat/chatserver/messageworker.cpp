#include "messageworker.h"

#include "chatprotocol.h"

#include <QThread>

namespace {
QString workerThreadText()
{
    return QString::number(
        reinterpret_cast<quintptr>(QThread::currentThreadId()));
}

void emitFailure(
    MessageWorker *worker,
    quint64 requestId,
    const QString &type,
    const QString &errorText)
{
    emit worker->processed(
        requestId,
        false,
        {},
        {},
        false,
        QStringLiteral("dispatch[worker-thread=%1] reject type=%2")
            .arg(workerThreadText(), type),
        errorText);
}
}

MessageWorker::MessageWorker(QObject *parent)
    : QObject(parent)
{
}

void MessageWorker::dispatch(quint64 requestId, const QJsonObject &request)
{
    const QString type = request.value(QStringLiteral("type")).toString();
    const QString sender = request.value(QStringLiteral("sender")).toString();
    const QString text = request.value(QStringLiteral("text")).toString();

    if (sender.isEmpty()) {
        emitFailure(this, requestId, type, QStringLiteral("发送者信息不完整。"));
        return;
    }
    if (type != QStringLiteral("message") && type != QStringLiteral("private")) {
        emitFailure(this, requestId, type, QStringLiteral("不支持的消息类型。"));
        return;
    }

    QString error;
    if (!ChatProtocol::validateMessageText(text, &error)) {
        emitFailure(this, requestId, type, error);
        return;
    }

    if (type == QStringLiteral("message")) {
        const QJsonObject outbound = ChatProtocol::makePublicMessage(sender, text);
        emit processed(
            requestId,
            true,
            outbound,
            {},
            true,
            QStringLiteral("dispatch[worker-thread=%1] broadcast sender=%2 chars=%3")
                .arg(workerThreadText()).arg(sender).arg(text.size()),
            {});
        return;
    }

    const QString target = request.value(QStringLiteral("target")).toString().trimmed();
    if (target.isEmpty()) {
        emitFailure(this, requestId, type, QStringLiteral("请选择私聊对象。"));
        return;
    }
    if (target == sender) {
        emitFailure(this, requestId, type, QStringLiteral("不能给自己发送私聊消息。"));
        return;
    }

    const QJsonObject outbound =
        ChatProtocol::makePrivateMessage(sender, target, text);
    emit processed(
        requestId,
        true,
        outbound,
        {target},
        false,
        QStringLiteral("dispatch[worker-thread=%1] private sender=%2 target=%3 chars=%4")
            .arg(workerThreadText(), sender, target).arg(text.size()),
        {});
}

