#pragma once

#include <QWidget>

class QLabel;
class QLineEdit;
class QPushButton;

class LoginWidget final : public QWidget
{
    Q_OBJECT

public:
    explicit LoginWidget(QWidget *parent = nullptr);

    void clearPassword();
    void showError(const QString &message);
    void setBusy(bool busy);

signals:
    void loginRequested(const QString &username, const QString &password);

private:
    void submit();

    QLineEdit *m_usernameEdit = nullptr;
    QLineEdit *m_passwordEdit = nullptr;
    QLabel *m_errorLabel = nullptr;
    QPushButton *m_loginButton = nullptr;
};

