#pragma once

#include <QMutex>
#include <QStringList>
#include <QThread>
#include <QWaitCondition>

class ServerLogThread final : public QThread
{
    Q_OBJECT

public:
    explicit ServerLogThread(const QString &filePath, QObject *parent = nullptr);
    ~ServerLogThread() override;

    void startLogging();
    void enqueue(const QString &line);
    void stopLogging();

signals:
    void fileError(const QString &message);

protected:
    void run() override;

private:
    QString m_filePath;
    QMutex m_mutex;
    QWaitCondition m_condition;
    QStringList m_pendingLines;
    bool m_accepting = true;
};

