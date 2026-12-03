#pragma once

#include <QWidget>

#include <memory>

QT_BEGIN_NAMESPACE
namespace Ui {
class PatientWidget;
}
QT_END_NAMESPACE

class DatabaseManager;
class PatientItemDelegate;
class PatientQueryModel;
class PatientRepository;
class PatientTableModel;

class PatientWidget final : public QWidget
{
    Q_OBJECT

public:
    explicit PatientWidget(DatabaseManager &database, QWidget *parent = nullptr);
    ~PatientWidget() override;

    void refreshData();
    void flushInlineChanges();

signals:
    void backRequested();
    void logoutRequested();

private:
    void performSearch();
    void addPatient();
    void editPatient();
    void deletePatient();
    void updateResultStatus();
    int selectedPatientId() const;

    DatabaseManager &m_database;
    std::unique_ptr<Ui::PatientWidget> m_ui;
    std::unique_ptr<PatientRepository> m_repository;
    PatientTableModel *m_tableModel = nullptr;
    PatientQueryModel *m_queryModel = nullptr;
    PatientItemDelegate *m_delegate = nullptr;
    bool m_committingInlineEdit = false;
};

