#include "serverwindow.h"

#include "ui_serverwindow.h"

#include <QCloseEvent>
#include <QDate>
#include <QDir>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QSpinBox>
#include <QStandardPaths>

ServerWindow::ServerWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_ui(std::make_unique<Ui::ServerWindow>())
{
    m_ui->setupUi(this);
    connect(m_ui->startButton, &QPushButton::clicked,
            this, &ServerWindow::handleStartClicked);
    connect(m_ui->stopButton, &QPushButton::clicked,
            this, &ServerWindow::handleStopClicked);
    connect(&m_server, &ChatServerCore::runningChanged,
            this, &ServerWindow::updateRunningState);
    connect(&m_server, &ChatServerCore::logMessage,
            this, &ServerWindow::appendLog);
    connect(&m_server, &ChatServerCore::onlineUsersChanged,
            this, [this](const QStringList &users) {
                m_ui->userList->clear();
                m_ui->userList->addItems(users);
                m_ui->statusLabel->setText(
                    m_server.isRunning()
                        ? QStringLiteral("运行中　在线用户：%1").arg(users.size())
                        : QStringLiteral("已停止"));
            });
    updateRunningState(false);
}

ServerWindow::~ServerWindow()
{
    m_server.stop();
}

bool ServerWindow::startServer(
    const QString &address,
    quint16 port,
    QString *error)
{
    m_ui->addressEdit->setText(address);
    setPort(port);
    return m_server.start(address, port, logFilePath(), error);
}

void ServerWindow::stopServer()
{
    m_server.stop();
}

void ServerWindow::setPort(quint16 port)
{
    m_ui->portSpinBox->setValue(port);
}

void ServerWindow::closeEvent(QCloseEvent *event)
{
    m_server.stop();
    QMainWindow::closeEvent(event);
}

void ServerWindow::handleStartClicked()
{
    QString error;
    if (!m_server.start(
            m_ui->addressEdit->text().trimmed(),
            static_cast<quint16>(m_ui->portSpinBox->value()),
            logFilePath(),
            &error)) {
        QMessageBox::warning(this, QStringLiteral("启动失败"), error);
    }
}

void ServerWindow::handleStopClicked()
{
    m_server.stop();
}

void ServerWindow::appendLog(const QString &line)
{
    m_ui->logEdit->appendPlainText(line);
    if (m_ui->logEdit->document()->blockCount() > 2000) {
        QTextCursor cursor(m_ui->logEdit->document());
        cursor.movePosition(QTextCursor::Start);
        cursor.movePosition(
            QTextCursor::NextBlock,
            QTextCursor::KeepAnchor,
            m_ui->logEdit->document()->blockCount() - 2000);
        cursor.removeSelectedText();
    }
}

void ServerWindow::updateRunningState(bool running)
{
    m_ui->startButton->setEnabled(!running);
    m_ui->stopButton->setEnabled(running);
    m_ui->addressEdit->setEnabled(!running);
    m_ui->portSpinBox->setEnabled(!running);
    m_ui->statusLabel->setText(
        running ? QStringLiteral("运行中　在线用户：%1").arg(m_server.onlineUsers().size())
                : QStringLiteral("已停止"));
}

QString ServerWindow::logFilePath() const
{
    const QString directory =
        QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation)
        + QStringLiteral("/logs");
    QDir().mkpath(directory);
    return QDir(directory).filePath(
        QStringLiteral("chat-server-%1.log")
            .arg(QDate::currentDate().toString(QStringLiteral("yyyyMMdd"))));
}

