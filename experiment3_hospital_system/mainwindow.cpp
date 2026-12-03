#include "mainwindow.h"

#include "database/databasemanager.h"
#include "services/authservice.h"
#include "ui/loginwidget.h"
#include "ui/patientwidget.h"
#include "ui/welcomewidget.h"
#include "ui_mainwindow.h"

#include <QLabel>
#include <QStatusBar>

MainWindow::MainWindow(DatabaseManager &database, QWidget *parent)
    : QMainWindow(parent)
    , m_database(database)
    , m_ui(std::make_unique<Ui::MainWindow>())
{
    m_ui->setupUi(this);

    m_loginWidget = new LoginWidget(m_ui->stackedWidget);
    m_welcomeWidget = new WelcomeWidget(m_ui->stackedWidget);
    m_patientWidget = new PatientWidget(m_database, m_ui->stackedWidget);
    m_ui->stackedWidget->addWidget(m_loginWidget);
    m_ui->stackedWidget->addWidget(m_welcomeWidget);
    m_ui->stackedWidget->addWidget(m_patientWidget);

    m_userStatusLabel = new QLabel(QStringLiteral("当前状态：未登录"), this);
    m_ui->statusbar->addWidget(m_userStatusLabel, 1);
    m_ui->statusbar->addPermanentWidget(
        new QLabel(QStringLiteral("刘泽　2024414290223"), this));

    connect(m_loginWidget, &LoginWidget::loginRequested,
            this, &MainWindow::handleLogin);
    connect(m_welcomeWidget, &WelcomeWidget::patientRequested,
            this, &MainWindow::showPatientPage);
    connect(m_welcomeWidget, &WelcomeWidget::logoutRequested,
            this, &MainWindow::handleLogout);
    connect(m_patientWidget, &PatientWidget::backRequested,
            this, &MainWindow::showWelcomePage);
    connect(m_patientWidget, &PatientWidget::logoutRequested,
            this, &MainWindow::handleLogout);

    m_ui->stackedWidget->setCurrentWidget(m_loginWidget);
}

MainWindow::~MainWindow() = default;

void MainWindow::handleLogin(const QString &username, const QString &password)
{
    m_loginWidget->setBusy(true);
    m_loginWidget->showError(QString());

    AuthenticatedUser user;
    QString error;
    const AuthService authService(m_database);
    if (!authService.authenticate(username, password, &user, &error)) {
        m_loginWidget->setBusy(false);
        m_loginWidget->showError(error);
        return;
    }

    m_loginWidget->setBusy(false);
    m_loginWidget->clearPassword();
    showWelcomePage();
    m_userStatusLabel->setText(
        QStringLiteral("当前用户：%1（%2）").arg(user.fullName, user.username));
}

void MainWindow::handleLogout()
{
    m_patientWidget->flushInlineChanges();
    m_loginWidget->clearPassword();
    m_loginWidget->setBusy(false);
    m_loginWidget->showError(QString());
    m_ui->stackedWidget->setCurrentWidget(m_loginWidget);
    m_userStatusLabel->setText(QStringLiteral("当前状态：未登录"));
}

void MainWindow::showWelcomePage()
{
    m_ui->stackedWidget->setCurrentWidget(m_welcomeWidget);
}

void MainWindow::showPatientPage()
{
    m_patientWidget->refreshData();
    m_ui->stackedWidget->setCurrentWidget(m_patientWidget);
}
