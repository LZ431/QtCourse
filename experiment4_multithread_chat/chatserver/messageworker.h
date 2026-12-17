#pragma once

#include <QJsonObject>
#include <QObject>
#include <QStringList>

class MessageWorker final : public QObject
{
    Q_OBJECT

public:
    explicit MessageWorker(QObject *parent = nullptr);

public slots:
    void dispatch(quint64 requestId, const QJsonObject &request);

signals:
    void processed(
        quint64 requestId,
        bool success,
        const QJsonObject &outbound,
        const QStringList &targetUsers,
        bool broadcast,
        const QString &logText,
        const QString &errorText);
};

