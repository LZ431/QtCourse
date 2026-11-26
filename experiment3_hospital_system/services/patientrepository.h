#pragma once

#include <QDate>
#include <QString>

class DatabaseManager;

struct Patient {
    int id = 0;
    QString idCard;
    QString name;
    int sex = 0;
    QDate birthDate = QDate(2000, 1, 1);
    double height = 170.0;
    double weight = 60.0;
    QString mobilePhone;
    int age = 0;
    QString createdTimestamp;
};

class PatientRepository final
{
public:
    explicit PatientRepository(const DatabaseManager &database);

    bool add(Patient &patient, QString *error = nullptr) const;
    bool update(const Patient &patient, QString *error = nullptr) const;
    bool remove(int patientId, QString *error = nullptr) const;
    bool findById(int patientId, Patient *patient, QString *error = nullptr) const;
    bool validate(const Patient &patient, QString *error = nullptr) const;

    static QString sexText(int sex);
    static int calculateAge(const QDate &birthDate, const QDate &onDate = QDate::currentDate());

private:
    bool idCardExists(const QString &idCard, int excludedId, QString *error = nullptr) const;
    explicit operator bool() const = delete;

    const DatabaseManager &m_database;
};

