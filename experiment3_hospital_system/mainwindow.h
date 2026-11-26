#pragma once

#include <QMainWindow>

struct AuthenticatedUser;
class DatabaseManager;
class LoginWidget;
class PatientWidget;
class QLabel;
class QStackedWidget;

class MainWindow final : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(DatabaseManager &database, QWidget *parent = nullptr);

private:
    void handleLogin(const QString &username, const QString &password);
    void handleLogout();

    DatabaseManager &m_database;
    QStackedWidget *m_stack = nullptr;
    LoginWidget *m_loginWidget = nullptr;
    PatientWidget *m_patientWidget = nullptr;
    QLabel *m_userStatusLabel = nullptr;
};

