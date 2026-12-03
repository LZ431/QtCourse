#include "loginwidget.h"

#include "ui_loginwidget.h"

#include <QLineEdit>
#include <QPushButton>

// The login form is defined in loginwidget.ui.
LoginWidget::LoginWidget(QWidget *parent)
    : QWidget(parent)
    , m_ui(std::make_unique<Ui::LoginWidget>())
{
    m_ui->setupUi(this);

    connect(m_ui->loginButton, &QPushButton::clicked,
            this, &LoginWidget::submit);
    connect(m_ui->usernameEdit, &QLineEdit::returnPressed, this, [this] {
        m_ui->passwordEdit->setFocus();
    });
    connect(m_ui->passwordEdit, &QLineEdit::returnPressed,
            this, &LoginWidget::submit);
}

LoginWidget::~LoginWidget() = default;

void LoginWidget::clearPassword()
{
    m_ui->passwordEdit->clear();
    m_ui->passwordEdit->setFocus();
}

void LoginWidget::showError(const QString &message)
{
    m_ui->loginErrorLabel->setText(message);
    m_ui->loginErrorLabel->setVisible(!message.isEmpty());
}

void LoginWidget::setBusy(bool busy)
{
    m_ui->loginButton->setEnabled(!busy);
    m_ui->usernameEdit->setEnabled(!busy);
    m_ui->passwordEdit->setEnabled(!busy);
}

void LoginWidget::submit()
{
    showError(QString());
    emit loginRequested(m_ui->usernameEdit->text(), m_ui->passwordEdit->text());
}
