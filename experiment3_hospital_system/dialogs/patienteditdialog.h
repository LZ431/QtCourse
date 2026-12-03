#pragma once

#include "services/patientrepository.h"

#include <QDialog>

#include <memory>

QT_BEGIN_NAMESPACE
namespace Ui {
class PatientEditDialog;
}
QT_END_NAMESPACE

class PatientEditDialog final : public QDialog
{
    Q_OBJECT

public:
    explicit PatientEditDialog(
        PatientRepository &repository,
        const Patient &patient = {},
        QWidget *parent = nullptr);
    ~PatientEditDialog() override;

    Patient patient() const;

protected:
    void accept() override;

private:
    PatientRepository &m_repository;
    Patient m_patient;
    std::unique_ptr<Ui::PatientEditDialog> m_ui;
};

