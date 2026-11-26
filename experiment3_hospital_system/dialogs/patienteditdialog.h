#pragma once

#include "services/patientrepository.h"

#include <QDialog>

class QComboBox;
class QDateEdit;
class QDoubleSpinBox;
class QLabel;
class QLineEdit;

class PatientEditDialog final : public QDialog
{
    Q_OBJECT

public:
    explicit PatientEditDialog(
        PatientRepository &repository,
        const Patient &patient = {},
        QWidget *parent = nullptr);

    Patient patient() const;

protected:
    void accept() override;

private:
    PatientRepository &m_repository;
    Patient m_patient;
    QLineEdit *m_idEdit = nullptr;
    QLineEdit *m_idCardEdit = nullptr;
    QLineEdit *m_nameEdit = nullptr;
    QComboBox *m_sexCombo = nullptr;
    QDateEdit *m_birthDateEdit = nullptr;
    QDoubleSpinBox *m_heightSpin = nullptr;
    QDoubleSpinBox *m_weightSpin = nullptr;
    QLineEdit *m_mobileEdit = nullptr;
    QLabel *m_ageLabel = nullptr;
    QLabel *m_errorLabel = nullptr;
};

