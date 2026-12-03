#pragma once

#include <QMainWindow>

#include <memory>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

struct AuthenticatedUser;
class DatabaseManager;
class LoginWidget;
class PatientWidget;
class WelcomeWidget;
class QLabel;

class MainWindow final : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(DatabaseManager &database, QWidget *parent = nullptr);
    ~MainWindow() override;

private:
    void handleLogin(const QString &username, const QString &password);
    void handleLogout();
    void showWelcomePage();
    void showPatientPage();

    DatabaseManager &m_database;
    std::unique_ptr<Ui::MainWindow> m_ui;
    LoginWidget *m_loginWidget = nullptr;
    WelcomeWidget *m_welcomeWidget = nullptr;
    PatientWidget *m_patientWidget = nullptr;
    QLabel *m_userStatusLabel = nullptr;
};

