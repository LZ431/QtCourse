#pragma once

#include "chatservercore.h"

#include <QMainWindow>
#include <memory>

QT_BEGIN_NAMESPACE
namespace Ui {
class ServerWindow;
}
QT_END_NAMESPACE

class QCloseEvent;

class ServerWindow final : public QMainWindow
{
    Q_OBJECT

public:
    explicit ServerWindow(QWidget *parent = nullptr);
    ~ServerWindow() override;

    bool startServer(
        const QString &address,
        quint16 port = 45454,
        QString *error = nullptr);
    void stopServer();
    void setPort(quint16 port);

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    void handleStartClicked();
    void handleStopClicked();
    void appendLog(const QString &line);
    void updateRunningState(bool running);
    QString logFilePath() const;

    std::unique_ptr<Ui::ServerWindow> m_ui;
    ChatServerCore m_server;
};

