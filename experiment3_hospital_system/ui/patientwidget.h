#pragma once

#include <QWidget>

class DatabaseManager;
class PatientItemDelegate;
class PatientQueryModel;
class PatientRepository;
class PatientTableModel;
class QLabel;
class QLineEdit;
class QPushButton;
class QTableView;

class PatientWidget final : public QWidget
{
    Q_OBJECT

public:
    explicit PatientWidget(DatabaseManager &database, QWidget *parent = nullptr);

    void refreshData();
    void flushInlineChanges();

signals:
    void logoutRequested();

private:
    void performSearch();
    void addPatient();
    void editPatient();
    void deletePatient();
    void updateResultStatus();
    int selectedPatientId() const;

    DatabaseManager &m_database;
    PatientRepository *m_repository = nullptr;
    PatientTableModel *m_tableModel = nullptr;
    PatientQueryModel *m_queryModel = nullptr;
    PatientItemDelegate *m_delegate = nullptr;

    QLineEdit *m_searchEdit = nullptr;
    QTableView *m_tableView = nullptr;
    QLabel *m_resultLabel = nullptr;
    QPushButton *m_addButton = nullptr;
    QPushButton *m_editButton = nullptr;
    QPushButton *m_deleteButton = nullptr;
    bool m_committingInlineEdit = false;
};

