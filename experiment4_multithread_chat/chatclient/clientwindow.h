#pragma once

#include "chatclientcore.h"

#include <QMainWindow>
#include <memory>

QT_BEGIN_NAMESPACE
namespace Ui {
class ClientWindow;
}
QT_END_NAMESPACE

class QCloseEvent;

class ClientWindow final : public QMainWindow
{
    Q_OBJECT

public:
    explicit ClientWindow(QWidget *parent = nullptr);
    ~ClientWindow() override;

    bool connectAs(
        const QString &host,
        quint16 port,
        const QString &nickname,
        QString *error = nullptr);
    bool sendPublicMessage(const QString &text, QString *error = nullptr);
    bool sendPrivateMessage(
        const QString &target,
        const QString &text,
        QString *error = nullptr);
    void logout();

    bool isChatting() const;
    QString currentNickname() const;

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    void handleConnectClicked();
    void handleSendClicked();
    void handleLogoutClicked();
    void handleLoginSucceeded(const QString &nickname);
    void handleLoginFailed(const QString &reason);
    void handleConnectionFailed(const QString &reason);
    void handleConnectionLost(const QString &reason);
    void handleServerShutdown(const QString &reason);
    void handleUserList(const QStringList &users);
    void handlePublicMessage(const QString &sender, const QString &text);
    void handlePrivateMessage(
        const QString &sender,
        const QString &target,
        const QString &text);
    void handleRuntimeError(const QString &reason);
    void returnToLogin(const QString &message = {});
    void appendSystemMessage(const QString &text);

    std::unique_ptr<Ui::ClientWindow> m_ui;
    ChatClientCore m_client;
    QString m_nickname;
};

