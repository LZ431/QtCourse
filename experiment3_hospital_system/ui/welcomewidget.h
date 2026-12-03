#pragma once

#include <QWidget>

#include <memory>

QT_BEGIN_NAMESPACE
namespace Ui {
class WelcomeWidget;
}
QT_END_NAMESPACE

class WelcomeWidget final : public QWidget
{
    Q_OBJECT

public:
    explicit WelcomeWidget(QWidget *parent = nullptr);
    ~WelcomeWidget() override;

signals:
    void patientRequested();
    void logoutRequested();

private:
    std::unique_ptr<Ui::WelcomeWidget> m_ui;
};

