#include "mainwindow.h"

#include "database/databasemanager.h"
#include "services/authservice.h"
#include "ui/loginwidget.h"
#include "ui/patientwidget.h"

#include <QLabel>
#include <QStackedWidget>
#include <QStatusBar>

MainWindow::MainWindow(DatabaseManager &database, QWidget *parent)
    : QMainWindow(parent)
    , m_database(database)
{
    setObjectName(QStringLiteral("MainWindow"));
    setWindowTitle(QStringLiteral("医院诊疗信息系统"));
    resize(1100, 700);
    setMinimumSize(900, 600);

    setStyleSheet(QStringLiteral(R"(
        QWidget {
            background: #ffffff;
            color: #222222;
            font-family: "Microsoft YaHei UI";
            font-size: 13px;
        }
        QFrame#loginCard {
            background: #ffffff;
            border: 1px solid #bcbcbc;
        }
        QLabel#loginTitle {
            font-size: 24px;
            font-weight: 500;
        }
        QLabel#loginSubtitle, QLabel#loginHint {
            color: #666666;
        }
        QLabel#loginErrorLabel, QLabel#dialogErrorLabel {
            color: #b42318;
        }
        QLineEdit, QComboBox, QDateEdit, QDoubleSpinBox {
            background: #ffffff;
            border: 1px solid #b8b8b8;
            padding: 5px 7px;
            selection-background-color: #d6d6d6;
        }
        QLineEdit:focus, QComboBox:focus, QDateEdit:focus, QDoubleSpinBox:focus {
            border: 1px solid #777777;
        }
        QPushButton {
            background: #f1f1f1;
            border: 1px solid #b8b8b8;
            padding: 5px 16px;
        }
        QPushButton:hover {
            background: #e9e9e9;
        }
        QPushButton:pressed {
            background: #dddddd;
        }
        QTableView {
            background: #ffffff;
            alternate-background-color: #fafafa;
            border: 1px solid #b8b8b8;
            gridline-color: #dddddd;
            selection-background-color: #e5e5e5;
            selection-color: #111111;
        }
        QHeaderView::section {
            background: #f1f1f1;
            border: none;
            border-right: 1px solid #d7d7d7;
            border-bottom: 1px solid #b8b8b8;
            padding: 6px;
        }
        QLabel#pageTitle, QLabel#dialogTitle {
            font-size: 20px;
            font-weight: 500;
        }
        QLabel#studentInfoLabel, QLabel#databasePathLabel,
        QLabel#resultStatusLabel {
            color: #555555;
        }
        QStatusBar {
            background: #f5f5f5;
            border-top: 1px solid #d2d2d2;
        }
    )"));

    m_stack = new QStackedWidget(this);
    m_loginWidget = new LoginWidget(m_stack);
    m_patientWidget = new PatientWidget(m_database, m_stack);
    m_stack->addWidget(m_loginWidget);
    m_stack->addWidget(m_patientWidget);
    setCentralWidget(m_stack);

    m_userStatusLabel = new QLabel(QStringLiteral("当前状态：未登录"), this);
    statusBar()->addWidget(m_userStatusLabel, 1);
    statusBar()->addPermanentWidget(
        new QLabel(QStringLiteral("刘泽　2024414290223"), this));

    connect(m_loginWidget, &LoginWidget::loginRequested,
            this, &MainWindow::handleLogin);
    connect(m_patientWidget, &PatientWidget::logoutRequested,
            this, &MainWindow::handleLogout);

    m_stack->setCurrentWidget(m_loginWidget);
}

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
    m_patientWidget->refreshData();
    m_stack->setCurrentWidget(m_patientWidget);
    m_userStatusLabel->setText(
        QStringLiteral("当前用户：%1（%2）").arg(user.fullName, user.username));
}

void MainWindow::handleLogout()
{
    m_patientWidget->flushInlineChanges();
    m_loginWidget->clearPassword();
    m_loginWidget->setBusy(false);
    m_loginWidget->showError(QString());
    m_stack->setCurrentWidget(m_loginWidget);
    m_userStatusLabel->setText(QStringLiteral("当前状态：未登录"));
}

