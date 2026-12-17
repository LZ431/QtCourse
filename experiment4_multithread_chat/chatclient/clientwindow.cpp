#include "clientwindow.h"

#include "ui_clientwindow.h"

#include <QCloseEvent>
#include <QComboBox>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSpinBox>

ClientWindow::ClientWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_ui(std::make_unique<Ui::ClientWindow>())
{
    m_ui->setupUi(this);
    connect(m_ui->connectButton, &QPushButton::clicked,
            this, &ClientWindow::handleConnectClicked);
    connect(m_ui->nicknameEdit, &QLineEdit::returnPressed,
            this, &ClientWindow::handleConnectClicked);
    connect(m_ui->sendButton, &QPushButton::clicked,
            this, &ClientWindow::handleSendClicked);
    connect(m_ui->messageEdit, &QLineEdit::returnPressed,
            this, &ClientWindow::handleSendClicked);
    connect(m_ui->logoutButton, &QPushButton::clicked,
            this, &ClientWindow::handleLogoutClicked);

    connect(&m_client, &ChatClientCore::connecting, this, [this] {
        m_ui->loginStatusLabel->setText(QStringLiteral("正在连接服务器..."));
    });
    connect(&m_client, &ChatClientCore::loginSucceeded,
            this, &ClientWindow::handleLoginSucceeded);
    connect(&m_client, &ChatClientCore::loginFailed,
            this, &ClientWindow::handleLoginFailed);
    connect(&m_client, &ChatClientCore::connectionFailed,
            this, &ClientWindow::handleConnectionFailed);
    connect(&m_client, &ChatClientCore::connectionLost,
            this, &ClientWindow::handleConnectionLost);
    connect(&m_client, &ChatClientCore::serverShutdown,
            this, &ClientWindow::handleServerShutdown);
    connect(&m_client, &ChatClientCore::userListChanged,
            this, &ClientWindow::handleUserList);
    connect(&m_client, &ChatClientCore::publicMessageReceived,
            this, &ClientWindow::handlePublicMessage);
    connect(&m_client, &ChatClientCore::privateMessageReceived,
            this, &ClientWindow::handlePrivateMessage);
    connect(&m_client, &ChatClientCore::errorOccurred,
            this, &ClientWindow::handleRuntimeError);
    connect(&m_client, &ChatClientCore::loggedOut, this, [this] {
        returnToLogin();
    });

    m_ui->mainStack->setCurrentWidget(m_ui->loginPage);
    m_ui->loginStatusLabel->clear();
}

ClientWindow::~ClientWindow()
{
    m_client.abortConnection();
}

bool ClientWindow::connectAs(
    const QString &host,
    quint16 port,
    const QString &nickname,
    QString *error)
{
    m_ui->serverIpEdit->setText(host);
    m_ui->portSpinBox->setValue(port);
    m_ui->nicknameEdit->setText(nickname);
    m_ui->loginStatusLabel->clear();
    m_client.abortConnection();
    return m_client.connectToServer(host, port, nickname, error);
}

bool ClientWindow::sendPublicMessage(const QString &text, QString *error)
{
    return m_client.sendPublicMessage(text, error);
}

bool ClientWindow::sendPrivateMessage(
    const QString &target,
    const QString &text,
    QString *error)
{
    return m_client.sendPrivateMessage(target, text, error);
}

void ClientWindow::logout()
{
    if (m_client.state() != ChatClientCore::State::Disconnected) {
        m_client.logout();
    } else {
        returnToLogin();
    }
}

bool ClientWindow::isChatting() const
{
    return m_client.isChatting();
}

QString ClientWindow::currentNickname() const
{
    return m_nickname;
}

void ClientWindow::closeEvent(QCloseEvent *event)
{
    m_client.logout();
    QMainWindow::closeEvent(event);
}

void ClientWindow::handleConnectClicked()
{
    m_ui->loginStatusLabel->setText(QStringLiteral("正在连接服务器..."));
    QString error;
    if (!m_client.connectToServer(
            m_ui->serverIpEdit->text().trimmed(),
            static_cast<quint16>(m_ui->portSpinBox->value()),
            m_ui->nicknameEdit->text().trimmed(),
            &error)) {
        m_ui->loginStatusLabel->setText(error);
    }
}

void ClientWindow::handleSendClicked()
{
    const QString text = m_ui->messageEdit->text().trimmed();
    if (text.isEmpty()) {
        m_ui->statusLabel->setText(QStringLiteral("消息内容不能为空。"));
        return;
    }

    const QString target =
        m_ui->recipientCombo->currentData().toString();
    QString error;
    const bool sent = target == QStringLiteral("所有人")
        ? m_client.sendPublicMessage(text, &error)
        : m_client.sendPrivateMessage(target, text, &error);
    if (!sent) {
        m_ui->statusLabel->setText(error);
        appendSystemMessage(error);
        return;
    }
    m_ui->messageEdit->clear();
    m_ui->statusLabel->setText(
        target == QStringLiteral("所有人")
            ? QStringLiteral("消息已发送到聊天室。")
            : QStringLiteral("私聊消息已发送给 %1。").arg(target));
}

void ClientWindow::handleLogoutClicked()
{
    logout();
}

void ClientWindow::handleLoginSucceeded(const QString &nickname)
{
    m_nickname = nickname;
    m_ui->chatTitleLabel->setText(
        QStringLiteral("刘泽的聊天室（2024414290223） - %1").arg(nickname));
    m_ui->mainStack->setCurrentWidget(m_ui->chatPage);
    appendSystemMessage(QStringLiteral("已登录聊天室，当前昵称：%1").arg(nickname));
    m_ui->messageEdit->setFocus();
    m_ui->statusLabel->setText(QStringLiteral("已连接服务器。"));
}

void ClientWindow::handleLoginFailed(const QString &reason)
{
    m_ui->loginStatusLabel->setText(reason);
}

void ClientWindow::handleConnectionFailed(const QString &reason)
{
    m_ui->loginStatusLabel->setText(reason);
    QMessageBox::warning(this, QStringLiteral("连接失败"), reason);
}

void ClientWindow::handleConnectionLost(const QString &reason)
{
    appendSystemMessage(reason);
    QMessageBox::warning(this, QStringLiteral("连接已断开"), reason);
    returnToLogin(reason);
}

void ClientWindow::handleServerShutdown(const QString &reason)
{
    appendSystemMessage(reason);
    QMessageBox::information(this, QStringLiteral("服务器停止"), reason);
    returnToLogin(reason);
}

void ClientWindow::handleUserList(const QStringList &users)
{
    m_ui->userList->clear();
    m_ui->userList->addItems(users);

    const QString previousTarget =
        m_ui->recipientCombo->currentData().toString();
    const QSignalBlocker blocker(m_ui->recipientCombo);
    m_ui->recipientCombo->clear();
    m_ui->recipientCombo->addItem(QStringLiteral("所有人"), QStringLiteral("所有人"));
    for (const QString &user : users) {
        if (user != m_nickname) {
            m_ui->recipientCombo->addItem(user, user);
        }
    }
    const int previousIndex =
        m_ui->recipientCombo->findData(previousTarget);
    m_ui->recipientCombo->setCurrentIndex(previousIndex >= 0 ? previousIndex : 0);
    m_ui->statusLabel->setText(QStringLiteral("在线用户：%1 人").arg(users.size()));
}

void ClientWindow::handlePublicMessage(const QString &sender, const QString &text)
{
    m_ui->chatView->appendPlainText(
        QStringLiteral("%1：%2").arg(sender, text));
}

void ClientWindow::handlePrivateMessage(
    const QString &sender,
    const QString &target,
    const QString &text)
{
    if (sender == m_nickname) {
        m_ui->chatView->appendPlainText(
            QStringLiteral("【私聊】我 → %1：%2").arg(target, text));
    } else {
        m_ui->chatView->appendPlainText(
            QStringLiteral("【私聊】%1 → 我：%2").arg(sender, text));
    }
}

void ClientWindow::handleRuntimeError(const QString &reason)
{
    appendSystemMessage(QStringLiteral("服务器提示：%1").arg(reason));
    m_ui->statusLabel->setText(reason);
}

void ClientWindow::returnToLogin(const QString &message)
{
    m_nickname.clear();
    m_ui->nicknameEdit->clear();
    m_ui->messageEdit->clear();
    m_ui->recipientCombo->clear();
    m_ui->userList->clear();
    m_ui->chatView->clear();
    m_ui->mainStack->setCurrentWidget(m_ui->loginPage);
    m_ui->loginStatusLabel->setText(message);
}

void ClientWindow::appendSystemMessage(const QString &text)
{
    m_ui->chatView->appendPlainText(QStringLiteral("[系统] %1").arg(text));
}

