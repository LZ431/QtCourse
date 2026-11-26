#include "patientwidget.h"

#include "database/databasemanager.h"
#include "delegates/patientitemdelegate.h"
#include "dialogs/patienteditdialog.h"
#include "models/patientquerymodel.h"
#include "models/patienttablemodel.h"
#include "services/patientrepository.h"

#include <QAbstractItemView>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSqlError>
#include <QTableView>
#include <QTimer>
#include <QVBoxLayout>

PatientWidget::PatientWidget(DatabaseManager &database, QWidget *parent)
    : QWidget(parent)
    , m_database(database)
    , m_repository(new PatientRepository(database))
    , m_tableModel(new PatientTableModel(database.database(), this))
    , m_queryModel(new PatientQueryModel(this))
    , m_delegate(new PatientItemDelegate(this))
{
    setObjectName(QStringLiteral("PatientWidget"));

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(18, 16, 18, 14);
    layout->setSpacing(12);

    auto *titleBar = new QHBoxLayout();
    auto *title = new QLabel(QStringLiteral("患者管理"), this);
    title->setObjectName(QStringLiteral("pageTitle"));
    titleBar->addWidget(title);
    titleBar->addStretch();

    auto *logoutButton = new QPushButton(QStringLiteral("退出登录"), this);
    logoutButton->setObjectName(QStringLiteral("logoutButton"));
    titleBar->addWidget(logoutButton);
    layout->addLayout(titleBar);

    auto *toolbar = new QHBoxLayout();
    toolbar->setSpacing(8);
    m_searchEdit = new QLineEdit(this);
    m_searchEdit->setObjectName(QStringLiteral("patientSearchEdit"));
    m_searchEdit->setPlaceholderText(QStringLiteral("按姓名、身份证号或手机号查询"));
    m_searchEdit->setMinimumHeight(34);
    toolbar->addWidget(m_searchEdit, 1);

    auto *searchButton = new QPushButton(QStringLiteral("查找"), this);
    searchButton->setObjectName(QStringLiteral("searchButton"));
    m_addButton = new QPushButton(QStringLiteral("添加"), this);
    m_addButton->setObjectName(QStringLiteral("addPatientButton"));
    m_editButton = new QPushButton(QStringLiteral("修改"), this);
    m_editButton->setObjectName(QStringLiteral("editPatientButton"));
    m_deleteButton = new QPushButton(QStringLiteral("删除"), this);
    m_deleteButton->setObjectName(QStringLiteral("deletePatientButton"));
    for (QPushButton *button : {searchButton, m_addButton, m_editButton, m_deleteButton}) {
        button->setMinimumSize(88, 34);
        toolbar->addWidget(button);
    }
    layout->addLayout(toolbar);

    m_tableView = new QTableView(this);
    m_tableView->setObjectName(QStringLiteral("patientTableView"));
    m_tableView->setModel(m_tableModel);
    m_tableView->setItemDelegate(m_delegate);
    m_tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tableView->setSelectionMode(QAbstractItemView::SingleSelection);
    m_tableView->setAlternatingRowColors(true);
    m_tableView->setSortingEnabled(false);
    m_tableView->verticalHeader()->setVisible(false);
    m_tableView->horizontalHeader()->setStretchLastSection(true);
    m_tableView->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_tableView->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    layout->addWidget(m_tableView, 1);

    m_resultLabel = new QLabel(this);
    m_resultLabel->setObjectName(QStringLiteral("resultStatusLabel"));
    layout->addWidget(m_resultLabel);

    auto *footer = new QHBoxLayout();
    footer->addStretch();
    auto *databaseLabel = new QLabel(
        QStringLiteral("数据库：%1").arg(m_database.databasePath()), this);
    databaseLabel->setObjectName(QStringLiteral("databasePathLabel"));
    footer->addWidget(databaseLabel);
    layout->addLayout(footer);

    connect(searchButton, &QPushButton::clicked, this, &PatientWidget::performSearch);
    connect(m_searchEdit, &QLineEdit::returnPressed, this, &PatientWidget::performSearch);
    connect(m_addButton, &QPushButton::clicked, this, &PatientWidget::addPatient);
    connect(m_editButton, &QPushButton::clicked, this, &PatientWidget::editPatient);
    connect(m_deleteButton, &QPushButton::clicked, this, &PatientWidget::deletePatient);
    connect(logoutButton, &QPushButton::clicked, this, &PatientWidget::logoutRequested);
    connect(m_tableModel, &QAbstractItemModel::dataChanged, this, [this] {
        if (!m_committingInlineEdit) {
            QTimer::singleShot(0, this, &PatientWidget::flushInlineChanges);
        }
    });

    updateResultStatus();
}

void PatientWidget::refreshData()
{
    flushInlineChanges();
    m_tableModel->refresh();

    const QString searchText = m_searchEdit->text().trimmed();
    if (searchText.isEmpty()) {
        m_tableView->setModel(m_tableModel);
        m_tableView->setEditTriggers(
            QAbstractItemView::DoubleClicked | QAbstractItemView::EditKeyPressed);
    } else {
        QString error;
        if (!m_queryModel->search(searchText, m_database.database(), &error)) {
            QMessageBox::warning(this, QStringLiteral("查询失败"), error);
        }
        m_tableView->setModel(m_queryModel);
        m_tableView->setEditTriggers(QAbstractItemView::NoEditTriggers);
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

    m_searchEdit->clear();
    refreshData();
    m_resultLabel->setText(QStringLiteral("患者“%1”已新增，列表已刷新。").arg(patient.name));
}

void PatientWidget::editPatient()
{
    flushInlineChanges();
    const int patientId = selectedPatientId();
    if (patientId <= 0) {
        QMessageBox::information(this, QStringLiteral("修改患者"), QStringLiteral("请先选择一条患者记录。"));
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
    m_resultLabel->setText(QStringLiteral("患者“%1”已修改，列表已刷新。").arg(patient.name));
}

void PatientWidget::deletePatient()
{
    flushInlineChanges();
    const int patientId = selectedPatientId();
    if (patientId <= 0) {
        QMessageBox::information(this, QStringLiteral("删除患者"), QStringLiteral("请先选择一条患者记录。"));
        return;
    }

    const QString name =
        m_tableView->currentIndex().siblingAtColumn(2).data().toString();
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
    m_resultLabel->setText(QStringLiteral("患者“%1”已删除。").arg(name));
}

void PatientWidget::updateResultStatus()
{
    const int rows = m_tableView->model() ? m_tableView->model()->rowCount() : 0;
    if (rows == 0) {
        m_resultLabel->setText(QStringLiteral("未找到符合条件的患者记录。"));
    } else if (m_searchEdit->text().trimmed().isEmpty()) {
        m_resultLabel->setText(QStringLiteral("共 %1 条患者记录。").arg(rows));
    } else {
        m_resultLabel->setText(QStringLiteral("查询到 %1 条患者记录。").arg(rows));
    }
}

int PatientWidget::selectedPatientId() const
{
    const QModelIndex current = m_tableView->currentIndex();
    if (!current.isValid()) {
        return 0;
    }
    return m_tableView->model()->index(current.row(), 0).data().toInt();
}

