#include "patienteditdialog.h"

#include <QComboBox>
#include <QDateEdit>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

PatientEditDialog::PatientEditDialog(
    PatientRepository &repository,
    const Patient &patient,
    QWidget *parent)
    : QDialog(parent)
    , m_repository(repository)
    , m_patient(patient)
{
    setObjectName(QStringLiteral("patientEditDialog"));
    setWindowTitle(patient.id > 0 ? QStringLiteral("编辑患者信息")
                                  : QStringLiteral("新增患者信息"));
    setModal(true);
    setMinimumWidth(520);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 22, 24, 20);
    layout->setSpacing(14);

    auto *title = new QLabel(
        patient.id > 0 ? QStringLiteral("修改患者资料") : QStringLiteral("录入患者资料"),
        this);
    title->setObjectName(QStringLiteral("dialogTitle"));
    layout->addWidget(title);

    auto *formLayout = new QFormLayout();
    formLayout->setHorizontalSpacing(16);
    formLayout->setVerticalSpacing(10);
    formLayout->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);

    m_idEdit = new QLineEdit(this);
    m_idEdit->setObjectName(QStringLiteral("patientIdEdit"));
    m_idEdit->setReadOnly(true);
    m_idEdit->setText(patient.id > 0 ? QString::number(patient.id)
                                    : QStringLiteral("保存后自动生成"));

    m_nameEdit = new QLineEdit(patient.name, this);
    m_nameEdit->setObjectName(QStringLiteral("patientNameEdit"));
    m_nameEdit->setMaxLength(50);

    m_idCardEdit = new QLineEdit(patient.idCard, this);
    m_idCardEdit->setObjectName(QStringLiteral("patientIdCardEdit"));
    m_idCardEdit->setMaxLength(18);

    m_sexCombo = new QComboBox(this);
    m_sexCombo->setObjectName(QStringLiteral("patientSexCombo"));
    m_sexCombo->addItem(QStringLiteral("未知"), 0);
    m_sexCombo->addItem(QStringLiteral("男"), 1);
    m_sexCombo->addItem(QStringLiteral("女"), 2);
    m_sexCombo->setCurrentIndex(m_sexCombo->findData(patient.sex));

    m_birthDateEdit = new QDateEdit(
        patient.birthDate.isValid() ? patient.birthDate : QDate(2000, 1, 1),
        this);
    m_birthDateEdit->setObjectName(QStringLiteral("patientBirthDateEdit"));
    m_birthDateEdit->setCalendarPopup(true);
    m_birthDateEdit->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));
    m_birthDateEdit->setMaximumDate(QDate::currentDate());

    m_heightSpin = new QDoubleSpinBox(this);
    m_heightSpin->setObjectName(QStringLiteral("patientHeightSpin"));
    m_heightSpin->setRange(0.1, 299.9);
    m_heightSpin->setDecimals(1);
    m_heightSpin->setSuffix(QStringLiteral(" cm"));
    m_heightSpin->setValue(patient.height);

    m_weightSpin = new QDoubleSpinBox(this);
    m_weightSpin->setObjectName(QStringLiteral("patientWeightSpin"));
    m_weightSpin->setRange(0.1, 499.9);
    m_weightSpin->setDecimals(1);
    m_weightSpin->setSuffix(QStringLiteral(" kg"));
    m_weightSpin->setValue(patient.weight);

    m_mobileEdit = new QLineEdit(patient.mobilePhone, this);
    m_mobileEdit->setObjectName(QStringLiteral("patientMobileEdit"));
    m_mobileEdit->setMaxLength(11);

    m_ageLabel = new QLabel(this);
    m_ageLabel->setObjectName(QStringLiteral("patientAgeLabel"));

    formLayout->addRow(QStringLiteral("ID："), m_idEdit);
    formLayout->addRow(QStringLiteral("姓名："), m_nameEdit);
    formLayout->addRow(QStringLiteral("身份证号："), m_idCardEdit);
    formLayout->addRow(QStringLiteral("性别："), m_sexCombo);
    formLayout->addRow(QStringLiteral("出生日期："), m_birthDateEdit);
    formLayout->addRow(QStringLiteral("身高："), m_heightSpin);
    formLayout->addRow(QStringLiteral("体重："), m_weightSpin);
    formLayout->addRow(QStringLiteral("手机号："), m_mobileEdit);
    formLayout->addRow(QStringLiteral("年龄："), m_ageLabel);
    layout->addLayout(formLayout);

    m_errorLabel = new QLabel(this);
    m_errorLabel->setObjectName(QStringLiteral("dialogErrorLabel"));
    m_errorLabel->setWordWrap(true);
    m_errorLabel->setVisible(false);
    layout->addWidget(m_errorLabel);

    auto *buttons = new QDialogButtonBox(
        QDialogButtonBox::Save | QDialogButtonBox::Cancel, this);
    buttons->button(QDialogButtonBox::Save)->setText(QStringLiteral("保存"));
    buttons->button(QDialogButtonBox::Cancel)->setText(QStringLiteral("取消"));
    layout->addWidget(buttons);

    connect(buttons, &QDialogButtonBox::accepted, this, &PatientEditDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(m_birthDateEdit, &QDateEdit::dateChanged, this, [this] {
        m_ageLabel->setText(QString::number(
            PatientRepository::calculateAge(m_birthDateEdit->date())));
    });

    m_ageLabel->setText(QString::number(
        PatientRepository::calculateAge(m_birthDateEdit->date())));
}

Patient PatientEditDialog::patient() const
{
    Patient result = m_patient;
    result.idCard = m_idCardEdit->text().trimmed().toUpper();
    result.name = m_nameEdit->text().trimmed();
    result.sex = m_sexCombo->currentData().toInt();
    result.birthDate = m_birthDateEdit->date();
    result.height = m_heightSpin->value();
    result.weight = m_weightSpin->value();
    result.mobilePhone = m_mobileEdit->text().trimmed();
    result.age = PatientRepository::calculateAge(result.birthDate);
    return result;
}

void PatientEditDialog::accept()
{
    QString error;
    const Patient value = patient();
    if (!m_repository.validate(value, &error)) {
        m_errorLabel->setText(error);
        m_errorLabel->setVisible(true);
        return;
    }
    m_errorLabel->setVisible(false);
    QDialog::accept();
}

