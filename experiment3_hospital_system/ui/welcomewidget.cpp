#include "welcomewidget.h"

#include "ui_welcomewidget.h"

#include <QPushButton>
#include <QStyle>
#include <QToolButton>

WelcomeWidget::WelcomeWidget(QWidget *parent)
    : QWidget(parent)
    , m_ui(std::make_unique<Ui::WelcomeWidget>())
{
    m_ui->setupUi(this);
    m_ui->backButton->setText(QString());
    m_ui->backButton->setIcon(style()->standardIcon(QStyle::SP_ArrowBack));
    m_ui->backButton->setIconSize(QSize(20, 20));

    connect(m_ui->patientButton, &QPushButton::clicked,
            this, &WelcomeWidget::patientRequested);
    connect(m_ui->backButton, &QToolButton::clicked,
            this, &WelcomeWidget::logoutRequested);
    connect(m_ui->logoutButton, &QPushButton::clicked,
            this, &WelcomeWidget::logoutRequested);
}

WelcomeWidget::~WelcomeWidget() = default;

