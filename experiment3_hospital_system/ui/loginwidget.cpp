#include "loginwidget.h"

#include <QFormLayout>
#include <QFrame>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

LoginWidget::LoginWidget(QWidget *parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("LoginWidget"));

    auto *pageLayout = new QVBoxLayout(this);
    pageLayout->setContentsMargins(40, 40, 40, 40);
    pageLayout->addStretch();

    auto *card = new QFrame(this);
    card->setObjectName(QStringLiteral("loginCard"));
    card->setFixedWidth(460);
    auto *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(42, 36, 42, 36);
    cardLayout->setSpacing(20);

    auto *title = new QLabel(QStringLiteral("医院诊疗信息系统"), card);
    title->setObjectName(QStringLiteral("loginTitle"));
    title->setAlignment(Qt::AlignCenter);
    cardLayout->addWidget(title);

    auto *subtitle = new QLabel(QStringLiteral("请输入账号和密码登录"), card);
    subtitle->setObjectName(QStringLiteral("loginSubtitle"));
    subtitle->setAlignment(Qt::AlignCenter);
    cardLayout->addWidget(subtitle);

    auto *formLayout = new QFormLayout();
    formLayout->setHorizontalSpacing(16);
    formLayout->setVerticalSpacing(14);
    formLayout->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);

    m_usernameEdit = new QLineEdit(QStringLiteral("admin"), card);
    m_usernameEdit->setObjectName(QStringLiteral("usernameEdit"));
    m_usernameEdit->setPlaceholderText(QStringLiteral("请输入用户名"));
    m_usernameEdit->setMinimumHeight(38);

    m_passwordEdit = new QLineEdit(card);
    m_passwordEdit->setObjectName(QStringLiteral("passwordEdit"));
    m_passwordEdit->setPlaceholderText(QStringLiteral("请输入密码"));
    m_passwordEdit->setEchoMode(QLineEdit::Password);
    m_passwordEdit->setMinimumHeight(38);

    formLayout->addRow(QStringLiteral("用户名："), m_usernameEdit);
    formLayout->addRow(QStringLiteral("密　码："), m_passwordEdit);
    cardLayout->addLayout(formLayout);

    m_errorLabel = new QLabel(card);
    m_errorLabel->setObjectName(QStringLiteral("loginErrorLabel"));
    m_errorLabel->setWordWrap(true);
    m_errorLabel->setVisible(false);
    cardLayout->addWidget(m_errorLabel);

    m_loginButton = new QPushButton(QStringLiteral("登  录"), card);
    m_loginButton->setObjectName(QStringLiteral("loginButton"));
    m_loginButton->setMinimumHeight(42);
    cardLayout->addWidget(m_loginButton);

    auto *hint = new QLabel(
        QStringLiteral("演示账号：admin　密码：123456"), card);
    hint->setObjectName(QStringLiteral("loginHint"));
    hint->setAlignment(Qt::AlignCenter);
    cardLayout->addWidget(hint);

    pageLayout->addWidget(card, 0, Qt::AlignHCenter);
    pageLayout->addStretch();

    connect(m_loginButton, &QPushButton::clicked, this, &LoginWidget::submit);
    connect(m_usernameEdit, &QLineEdit::returnPressed, this, [this] {
        m_passwordEdit->setFocus();
    });
    connect(m_passwordEdit, &QLineEdit::returnPressed, this, &LoginWidget::submit);
}

void LoginWidget::clearPassword()
{
    m_passwordEdit->clear();
    m_passwordEdit->setFocus();
}

void LoginWidget::showError(const QString &message)
{
    m_errorLabel->setText(message);
    m_errorLabel->setVisible(!message.isEmpty());
}

void LoginWidget::setBusy(bool busy)
{
    m_loginButton->setEnabled(!busy);
    m_usernameEdit->setEnabled(!busy);
    m_passwordEdit->setEnabled(!busy);
}

void LoginWidget::submit()
{
    showError(QString());
    emit loginRequested(m_usernameEdit->text(), m_passwordEdit->text());
}

