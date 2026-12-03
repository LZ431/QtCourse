#include "patientwidget.h"

#include "database/databasemanager.h"
#include "delegates/patientitemdelegate.h"
#include "dialogs/patienteditdialog.h"
#include "models/patientquerymodel.h"
#include "models/patienttablemodel.h"
#include "services/patientrepository.h"
#include "ui_patientwidget.h"

#include <QAbstractItemView>
#include <QHeaderView>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSqlError>
#include <QStyle>
#include <QTableView>
#include <QTimer>
#include <QToolButton>

PatientWidget::PatientWidget(DatabaseManager &database, QWidget *parent)
    : QWidget(parent)
    , m_database(database)
    , m_ui(std::make_unique<Ui::PatientWidget>())
    , m_repository(std::make_unique<PatientRepository>(database))
    , m_tableModel(new PatientTableModel(database.database(), this))
    , m_queryModel(new PatientQueryModel(this))
    , m_delegate(new PatientItemDelegate(this))
{
    m_ui->setupUi(this);
    m_ui->backButton->setText(QString());
    m_ui->backButton->setIcon(style()->standardIcon(QStyle::SP_ArrowBack));
    m_ui->backButton->setIconSize(QSize(20, 20));
    m_ui->databasePathLabel->setText(
        QStringLiteral("数据库：%1").arg(m_database.databasePath()));

    m_ui->patientTableView->setModel(m_tableModel);
    m_ui->patientTableView->setItemDelegate(m_delegate);
    m_ui->patientTableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_ui->patientTableView->setSelectionMode(QAbstractItemView::SingleSelection);
    m_ui->patientTableView->setAlternatingRowColors(true);
    m_ui->patientTableView->setSortingEnabled(false);
    m_ui->patientTableView->verticalHeader()->setVisible(false);
    m_ui->patientTableView->horizontalHeader()->setStretchLastSection(true);
    m_ui->patientTableView->horizontalHeader()->setSectionResizeMode(
        QHeaderView::ResizeToContents);
    m_ui->patientTableView->horizontalHeader()->setSectionResizeMode(
        1, QHeaderView::Stretch);
    m_ui->titleBar->setColumnStretch(0, 1);
    m_ui->titleBar->setColumnStretch(1, 0);
    m_ui->titleBar->setColumnStretch(2, 1);

    connect(m_ui->searchButton, &QPushButton::clicked,
            this, &PatientWidget::performSearch);
    connect(m_ui->patientSearchEdit, &QLineEdit::returnPressed,
            this, &PatientWidget::performSearch);
    connect(m_ui->addPatientButton, &QPushButton::clicked,
            this, &PatientWidget::addPatient);
    connect(m_ui->editPatientButton, &QPushButton::clicked,
            this, &PatientWidget::editPatient);
    connect(m_ui->deletePatientButton, &QPushButton::clicked,
            this, &PatientWidget::deletePatient);
    connect(m_ui->backButton, &QToolButton::clicked,
            this, &PatientWidget::backRequested);
    connect(m_ui->logoutButton, &QPushButton::clicked,
            this, &PatientWidget::logoutRequested);
    connect(m_tableModel, &QAbstractItemModel::dataChanged, this, [this] {
        if (!m_committingInlineEdit) {
            QTimer::singleShot(0, this, &PatientWidget::flushInlineChanges);
        }
    });

    updateResultStatus();
}

PatientWidget::~PatientWidget() = default;

void PatientWidget::refreshData()
{
    flushInlineChanges();
    m_tableModel->refresh();

    const QString searchText = m_ui->patientSearchEdit->text().trimmed();
    if (searchText.isEmpty()) {
        m_ui->patientTableView->setModel(m_tableModel);
        m_ui->patientTableView->setEditTriggers(
            QAbstractItemView::DoubleClicked | QAbstractItemView::EditKeyPressed);
    } else {
        QString error;
        if (!m_queryModel->search(searchText, m_database.database(), &error)) {
            QMessageBox::warning(this, QStringLiteral("查询失败"), error);
        }
        m_ui->patientTableView->setModel(m_queryModel);
        m_ui->patientTableView->setEditTriggers(QAbstractItemView::NoEditTriggers);
    }
    updateResultStatus();
}

void PatientWidget::flushInlineChanges()
{
    if (m_committingInlineEdit || !m_tableModel->isDirty()) {
        return;
    }

    m_committingInlineEdit = true;
    if (!m_tableModel->submitAll()) {
        const QString error = m_tableModel->lastError().text();
        m_tableModel->revertAll();
        QMessageBox::warning(
            this,
            QStringLiteral("保存失败"),
            QStringLiteral("表格修改未保存：%1").arg(error));
    }
    m_committingInlineEdit = false;
    m_tableModel->select();
    updateResultStatus();
}

void PatientWidget::performSearch()
{
    flushInlineChanges();
    refreshData();
}

void PatientWidget::addPatient()
{
    flushInlineChanges();
    PatientEditDialog dialog(*m_repository, {}, this);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    Patient patient = dialog.patient();
    QString error;
    if (!m_repository->add(patient, &error)) {
        QMessageBox::warning(this, QStringLiteral("新增失败"), error);
        return;
    }

    m_ui->patientSearchEdit->clear();
    refreshData();
    m_ui->resultStatusLabel->setText(
        QStringLiteral("患者“%1”已新增，列表已刷新。").arg(patient.name));
}

void PatientWidget::editPatient()
{
    flushInlineChanges();
    const int patientId = selectedPatientId();
    if (patientId <= 0) {
        QMessageBox::information(
            this, QStringLiteral("修改患者"), QStringLiteral("请先选择一条患者记录。"));
        return;
    }

    Patient patient;
    QString error;
    if (!m_repository->findById(patientId, &patient, &error)) {
        QMessageBox::warning(this, QStringLiteral("读取失败"), error);
        return;
    }

    PatientEditDialog dialog(*m_repository, patient, this);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    patient = dialog.patient();
    if (!m_repository->update(patient, &error)) {
        QMessageBox::warning(this, QStringLiteral("修改失败"), error);
        return;
    }

    refreshData();
    m_ui->resultStatusLabel->setText(
        QStringLiteral("患者“%1”已修改，列表已刷新。").arg(patient.name));
}

void PatientWidget::deletePatient()
{
    flushInlineChanges();
    const int patientId = selectedPatientId();
    if (patientId <= 0) {
        QMessageBox::information(
            this, QStringLiteral("删除患者"), QStringLiteral("请先选择一条患者记录。"));
        return;
    }

    const QString name =
        m_ui->patientTableView->currentIndex().siblingAtColumn(2).data().toString();
    QMessageBox confirmation(this);
    confirmation.setWindowTitle(QStringLiteral("确认删除"));
    confirmation.setIcon(QMessageBox::Question);
    confirmation.setText(
        QStringLiteral("确定删除患者“%1”吗？此操作不可恢复。").arg(name));
    QPushButton *confirmButton =
        confirmation.addButton(QStringLiteral("确认删除"), QMessageBox::AcceptRole);
    confirmation.addButton(QStringLiteral("取消"), QMessageBox::RejectRole);
    confirmation.exec();
    if (confirmation.clickedButton() != confirmButton) {
        return;
    }

    QString error;
    if (!m_repository->remove(patientId, &error)) {
        QMessageBox::warning(this, QStringLiteral("删除失败"), error);
        return;
    }
    refreshData();
    m_ui->resultStatusLabel->setText(
        QStringLiteral("患者“%1”已删除。").arg(name));
}

void PatientWidget::updateResultStatus()
{
    const int rows =
        m_ui->patientTableView->model()
            ? m_ui->patientTableView->model()->rowCount()
            : 0;
    if (rows == 0) {
        m_ui->resultStatusLabel->setText(
            QStringLiteral("未找到符合条件的患者记录。"));
    } else if (m_ui->patientSearchEdit->text().trimmed().isEmpty()) {
        m_ui->resultStatusLabel->setText(
            QStringLiteral("共 %1 条患者记录。").arg(rows));
    } else {
        m_ui->resultStatusLabel->setText(
            QStringLiteral("查询到 %1 条患者记录。").arg(rows));
    }
}

int PatientWidget::selectedPatientId() const
{
    const QModelIndex current = m_ui->patientTableView->currentIndex();
    if (!current.isValid()) {
        return 0;
    }
    return m_ui->patientTableView->model()->index(current.row(), 0).data().toInt();
}
