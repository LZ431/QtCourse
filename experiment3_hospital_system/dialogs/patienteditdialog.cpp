#include "patienteditdialog.h"

#include "ui_patienteditdialog.h"

#include <QComboBox>
#include <QDate>
#include <QDateEdit>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>

PatientEditDialog::PatientEditDialog(
    PatientRepository &repository,
    const Patient &patient,
    QWidget *parent)
    : QDialog(parent)
    , m_repository(repository)
    , m_patient(patient)
    , m_ui(std::make_unique<Ui::PatientEditDialog>())
{
    m_ui->setupUi(this);
    setWindowTitle(
        patient.id > 0 ? QStringLiteral("编辑患者信息")
                       : QStringLiteral("新增患者信息"));
    m_ui->dialogTitle->setText(
        patient.id > 0 ? QStringLiteral("修改患者资料")
                       : QStringLiteral("录入患者资料"));

    m_ui->patientIdEdit->setText(
        patient.id > 0 ? QString::number(patient.id)
                       : QStringLiteral("保存后自动生成"));
    m_ui->patientIdCardEdit->setText(patient.idCard);
    m_ui->patientNameEdit->setText(patient.name);
    const int sexIndex = m_ui->patientSexCombo->findData(patient.sex);
    m_ui->patientSexCombo->setCurrentIndex(sexIndex >= 0 ? sexIndex : 0);
    m_ui->patientBirthDateEdit->setMaximumDate(QDate::currentDate());
    m_ui->patientBirthDateEdit->setDate(
        patient.birthDate.isValid() ? patient.birthDate : QDate(2000, 1, 1));
    m_ui->patientHeightSpin->setValue(patient.height);
    m_ui->patientWeightSpin->setValue(patient.weight);
    m_ui->patientMobileEdit->setText(patient.mobilePhone);

    m_ui->buttonBox->button(QDialogButtonBox::Save)->setText(QStringLiteral("保存"));
    m_ui->buttonBox->button(QDialogButtonBox::Cancel)->setText(QStringLiteral("取消"));
    connect(m_ui->buttonBox, &QDialogButtonBox::accepted,
            this, &PatientEditDialog::accept);
    connect(m_ui->buttonBox, &QDialogButtonBox::rejected,
            this, &QDialog::reject);
    connect(m_ui->patientBirthDateEdit, &QDateEdit::dateChanged, this, [this] {
        m_ui->patientAgeLabel->setText(QString::number(
            PatientRepository::calculateAge(m_ui->patientBirthDateEdit->date())));
    });

    m_ui->patientAgeLabel->setText(QString::number(
        PatientRepository::calculateAge(m_ui->patientBirthDateEdit->date())));
}

PatientEditDialog::~PatientEditDialog() = default;

Patient PatientEditDialog::patient() const
{
    Patient result = m_patient;
    result.idCard = m_ui->patientIdCardEdit->text().trimmed().toUpper();
    result.name = m_ui->patientNameEdit->text().trimmed();
    result.sex = m_ui->patientSexCombo->currentData().toInt();
    result.birthDate = m_ui->patientBirthDateEdit->date();
    result.height = m_ui->patientHeightSpin->value();
    result.weight = m_ui->patientWeightSpin->value();
    result.mobilePhone = m_ui->patientMobileEdit->text().trimmed();
    result.age = PatientRepository::calculateAge(result.birthDate);
    return result;
}

void PatientEditDialog::accept()
{
    QString error;
    const Patient value = patient();
    if (!m_repository.validate(value, &error)) {
        m_ui->dialogErrorLabel->setText(error);
        m_ui->dialogErrorLabel->setVisible(true);
        return;
    }
    m_ui->dialogErrorLabel->setVisible(false);
    QDialog::accept();
}
