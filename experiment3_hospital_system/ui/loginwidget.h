#pragma once

#include <QWidget>

#include <memory>

QT_BEGIN_NAMESPACE
namespace Ui {
class LoginWidget;
}
QT_END_NAMESPACE

class LoginWidget final : public QWidget
{
    Q_OBJECT

public:
    explicit LoginWidget(QWidget *parent = nullptr);
    ~LoginWidget() override;

    void clearPassword();
    void showError(const QString &message);
    void setBusy(bool busy);

signals:
    void loginRequested(const QString &username, const QString &password);

private:
    void submit();

    std::unique_ptr<Ui::LoginWidget> m_ui;
};

