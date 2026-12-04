#include "patientrepository.h"

#include "database/databasemanager.h"

#include <QDateTime>
#include <QRegularExpression>
#include <QSqlError>
#include <QSqlQuery>

namespace {
bool setError(QString *error, const QString &message)
{
    if (error) {
        *error = message;
    }
    return false;
}
}

PatientRepository::PatientRepository(const DatabaseManager &database)
    : m_database(database)
{
}

bool PatientRepository::add(Patient &patient, QString *error) const
{
    if (!validate(patient, error)) {
        return false;
    }
    if (idCardExists(patient.idCard, 0, error)) {
        return false;
    }

    QSqlQuery query(m_database.database());
    query.prepare(
        QStringLiteral("INSERT INTO Patient "
                       "(ID_CARD, NAME, SEX, DOB, HEIGHT, WEIGHT, MOBILEPHONE, AGE, "
                       "CREATEDTIMESTAMP) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)"));
    query.addBindValue(patient.idCard);
    query.addBindValue(patient.name);
    query.addBindValue(patient.sex);
    query.addBindValue(patient.birthDate.toString(Qt::ISODate));
    query.addBindValue(patient.height);
    query.addBindValue(patient.weight);
    query.addBindValue(patient.mobilePhone);
    query.addBindValue(patient.age);
    query.addBindValue(QDateTime::currentDateTime().toString(Qt::ISODate));
    if (!query.exec()) {
        return setError(error, QStringLiteral("新增患者失败：%1").arg(query.lastError().text()));
    }

    patient.id = query.lastInsertId().toInt();
    patient.createdTimestamp = QDateTime::currentDateTime().toString(Qt::ISODate);
    return true;
}

bool PatientRepository::update(const Patient &patient, QString *error) const
{
    if (patient.id <= 0) {
        return setError(error, QStringLiteral("无效的患者ID。"));
    }
    if (!validate(patient, error)) {
        return false;
    }
    if (idCardExists(patient.idCard, patient.id, error)) {
        return false;
    }

    QSqlQuery query(m_database.database());
    query.prepare(
        QStringLiteral("UPDATE Patient SET ID_CARD = ?, NAME = ?, SEX = ?, "
                       "DOB = ?, HEIGHT = ?, WEIGHT = ?, MOBILEPHONE = ?, AGE = ? "
                       "WHERE ID = ?"));
    query.addBindValue(patient.idCard);
    query.addBindValue(patient.name);
    query.addBindValue(patient.sex);
    query.addBindValue(patient.birthDate.toString(Qt::ISODate));
    query.addBindValue(patient.height);
    query.addBindValue(patient.weight);
    query.addBindValue(patient.mobilePhone);
    query.addBindValue(patient.age);
    query.addBindValue(patient.id);
    if (!query.exec()) {
        return setError(error, QStringLiteral("修改患者失败：%1").arg(query.lastError().text()));
    }
    if (query.numRowsAffected() == 0) {
        return setError(error, QStringLiteral("未找到需要修改的患者记录。"));
    }
    return true;
}

bool PatientRepository::remove(int patientId, QString *error) const
{
    if (!m_database.database().transaction()) {
        return setError(error, QStringLiteral("无法开始删除事务。"));
    }

    QSqlQuery query(m_database.database());
    query.prepare(QStringLiteral("DELETE FROM Patient WHERE ID = ?"));
    query.addBindValue(patientId);
    if (!query.exec()) {
        m_database.database().rollback();
        return setError(error, QStringLiteral("删除患者失败：%1").arg(query.lastError().text()));
    }
    if (query.numRowsAffected() == 0) {
        m_database.database().rollback();
        return setError(error, QStringLiteral("未找到需要删除的患者记录。"));
    }

    QSqlQuery readIds(m_database.database());
    if (!readIds.exec(QStringLiteral("SELECT ID FROM Patient ORDER BY ID"))) {
        m_database.database().rollback();
        return setError(error, QStringLiteral("整理患者ID失败：%1").arg(readIds.lastError().text()));
    }
    QList<int> ids;
    while (readIds.next()) {
        ids.append(readIds.value(0).toInt());
    }

    QSqlQuery updateId(m_database.database());
    int expectedId = 1;
    for (const int currentId : ids) {
        if (currentId != expectedId) {
            updateId.prepare(QStringLiteral("UPDATE Patient SET ID = ? WHERE ID = ?"));
            updateId.addBindValue(expectedId);
            updateId.addBindValue(currentId);
            if (!updateId.exec()) {
                m_database.database().rollback();
                return setError(
                    error, QStringLiteral("整理患者ID失败：%1").arg(updateId.lastError().text()));
            }
        }
        ++expectedId;
    }

    QSqlQuery updateSequence(m_database.database());
    updateSequence.prepare(
        QStringLiteral("UPDATE sqlite_sequence SET seq = ? WHERE name = 'Patient'"));
    updateSequence.addBindValue(ids.size());
    if (!updateSequence.exec()) {
        m_database.database().rollback();
        return setError(
            error,
            QStringLiteral("更新患者ID序号失败：%1").arg(updateSequence.lastError().text()));
    }
    if (!m_database.database().commit()) {
        m_database.database().rollback();
        return setError(error, QStringLiteral("提交删除事务失败。"));
    }
    return true;
}

bool PatientRepository::findById(
    int patientId,
    Patient *patient,
    QString *error) const
{
    QSqlQuery query(m_database.database());
    query.prepare(
        QStringLiteral("SELECT ID, ID_CARD, NAME, SEX, DOB, HEIGHT, WEIGHT, "
                       "MOBILEPHONE, AGE, CREATEDTIMESTAMP FROM Patient WHERE ID = ?"));
    query.addBindValue(patientId);
    if (!query.exec()) {
        return setError(error, QStringLiteral("读取患者失败：%1").arg(query.lastError().text()));
    }
    if (!query.next()) {
        return setError(error, QStringLiteral("未找到患者记录。"));
    }

    if (patient) {
        patient->id = query.value(0).toInt();
        patient->idCard = query.value(1).toString();
        patient->name = query.value(2).toString();
        patient->sex = query.value(3).toInt();
        patient->birthDate = QDate::fromString(query.value(4).toString(), Qt::ISODate);
        patient->height = query.value(5).toDouble();
        patient->weight = query.value(6).toDouble();
        patient->mobilePhone = query.value(7).toString();
        patient->age = query.value(8).toInt();
        patient->createdTimestamp = query.value(9).toString();
    }
    return true;
}

bool PatientRepository::validate(const Patient &patient, QString *error) const
{
    const QString name = patient.name.trimmed();
    const QString idCard = patient.idCard.trimmed().toUpper();
    const QString mobile = patient.mobilePhone.trimmed();

    if (name.size() < 2 || name.size() > 50) {
        return setError(error, QStringLiteral("姓名长度应为 2～50 个字符。"));
    }
    if (!QRegularExpression(QStringLiteral("^\\d{17}[\\dX]$"))
             .match(idCard)
             .hasMatch()) {
        return setError(error, QStringLiteral("身份证号应为 18 位，末位可为数字或 X。"));
    }
    if (!QRegularExpression(QStringLiteral("^1\\d{10}$")).match(mobile).hasMatch()) {
        return setError(error, QStringLiteral("手机号应为 11 位，并以 1 开头。"));
    }
    if (patient.sex < 0 || patient.sex > 2) {
        return setError(error, QStringLiteral("请选择有效的性别。"));
    }
    if (!patient.birthDate.isValid() || patient.birthDate > QDate::currentDate()) {
        return setError(error, QStringLiteral("出生日期无效或晚于当前日期。"));
    }
    if (patient.height <= 0.0 || patient.height >= 300.0) {
        return setError(error, QStringLiteral("身高应在 0～300 厘米之间。"));
    }
    if (patient.weight <= 0.0 || patient.weight >= 500.0) {
        return setError(error, QStringLiteral("体重应在 0～500 千克之间。"));
    }
    return true;
}

QString PatientRepository::sexText(int sex)
{
    switch (sex) {
    case 1:
        return QStringLiteral("男");
    case 2:
        return QStringLiteral("女");
    default:
        return QStringLiteral("未知");
    }
}

int PatientRepository::calculateAge(const QDate &birthDate, const QDate &onDate)
{
    if (!birthDate.isValid() || birthDate > onDate) {
        return 0;
    }
    int age = onDate.year() - birthDate.year();
    if (onDate < birthDate.addYears(age)) {
        --age;
    }
    return age;
}

bool PatientRepository::idCardExists(
    const QString &idCard,
    int excludedId,
    QString *error) const
{
    QSqlQuery query(m_database.database());
    query.prepare(
        QStringLiteral("SELECT COUNT(*) FROM Patient WHERE ID_CARD = ? AND ID <> ?"));
    query.addBindValue(idCard.trimmed().toUpper());
    query.addBindValue(excludedId);
    if (!query.exec() || !query.next()) {
        return setError(error, QStringLiteral("检查身份证号失败：%1").arg(query.lastError().text()));
    }
    if (query.value(0).toInt() > 0) {
        if (error) {
            *error = QStringLiteral("该身份证号已存在，不能重复添加。");
        }
        return true;
    }
    return false;
}

