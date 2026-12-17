#include "serverlogthread.h"

#include <QFile>
#include <QFileInfo>
#include <QMutexLocker>
#include <QTextStream>

ServerLogThread::ServerLogThread(const QString &filePath, QObject *parent)
    : QThread(parent)
    , m_filePath(filePath)
{
    setObjectName(QStringLiteral("ServerLogThread"));
}

ServerLogThread::~ServerLogThread()
{
    stopLogging();
}

void ServerLogThread::startLogging()
{
    {
        QMutexLocker locker(&m_mutex);
        m_accepting = true;
    }
    start();
}

void ServerLogThread::enqueue(const QString &line)
{
    QMutexLocker locker(&m_mutex);
    if (!m_accepting) {
        return;
    }
    m_pendingLines.append(line);
    m_condition.wakeOne();
}

void ServerLogThread::stopLogging()
{
    if (!isRunning()) {
        return;
    }
    {
        QMutexLocker locker(&m_mutex);
        m_accepting = false;
        m_condition.wakeAll();
    }
    wait();
}

void ServerLogThread::run()
{
    QFile file(m_filePath);
    const QFileInfo fileInfo(file);
    if (fileInfo.absolutePath().isEmpty()) {
        file.setFileName(QStringLiteral("server.log"));
    }

    const bool opened = file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text);
    if (!opened) {
        emit fileError(QStringLiteral("无法打开服务器日志文件：%1").arg(file.fileName()));
    }

    QTextStream stream(&file);
    stream.setEncoding(QStringConverter::Utf8);

    while (true) {
        QStringList lines;
        bool accepting = true;
        {
            QMutexLocker locker(&m_mutex);
            while (m_pendingLines.isEmpty() && m_accepting) {
                m_condition.wait(&m_mutex);
            }
            lines.swap(m_pendingLines);
            accepting = m_accepting;
        }

        if (opened) {
            for (const QString &line : lines) {
                stream << line << Qt::endl;
            }
            stream.flush();
        }

        if (!accepting && lines.isEmpty()) {
            break;
        }
    }

    if (opened) {
        file.close();
    }
}

