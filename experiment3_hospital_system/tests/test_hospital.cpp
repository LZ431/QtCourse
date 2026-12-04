#include "database/databasemanager.h"
#include "models/patientquerymodel.h"
#include "models/patienttablemodel.h"
#include "services/authservice.h"
#include "services/patientrepository.h"

#include <QSqlError>
#include <QSqlQueryModel>
#include <QTemporaryDir>
#include <QtTest>

namespace {
Patient makePatient(
    const QString &name = QStringLiteral("测试患者"),
    const QString &idCard = QStringLiteral("110101199901011234"),
    const QString &mobile = QStringLiteral("13512345678"))
{
    Patient patient;
    patient.name = name;
    patient.idCard = idCard;
    patient.sex = 1;
    patient.birthDate = QDate(1999, 1, 1);
    patient.height = 172.5;
    patient.weight = 65.0;
    patient.mobilePhone = mobile;
    patient.age = PatientRepository::calculateAge(patient.birthDate);
    return patient;
}
}

class HospitalTest final : public QObject
{
    Q_OBJECT

private slots:
    void seededLoginAndWrongPassword();
    void patientCrudKeepsDatabaseAndTableModelConsistent();
    void requiredFieldsAreRejected();
    void duplicateIdCardIsRejected();
    void queryFindsMatchesAndEmptyResult();
    void inlineTableEditPersists();
    void invalidDatabasePathIsReported();
};

void HospitalTest::seededLoginAndWrongPassword()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());

    DatabaseManager database(QStringLiteral("test_login"));
    QString error;
    QVERIFY2(database.open(
                 directory.filePath(QStringLiteral("hospital.db")), &error),
             qPrintable(error));
    QVERIFY2(database.initialize(&error), qPrintable(error));

    const AuthService auth(database);
    AuthenticatedUser user;
    QVERIFY2(auth.authenticate(
                 QStringLiteral("admin"),
                 QStringLiteral("123456"),
                 &user,
                 &error),
             qPrintable(error));
    QCOMPARE(user.username, QStringLiteral("admin"));
    QVERIFY(!auth.authenticate(
        QStringLiteral("admin"), QStringLiteral("wrong"), &user, &error));
    QCOMPARE(error, QStringLiteral("用户名或密码错误。"));
}

void HospitalTest::patientCrudKeepsDatabaseAndTableModelConsistent()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());

    DatabaseManager database(QStringLiteral("test_crud"));
    QString error;
    QVERIFY2(database.open(
                 directory.filePath(QStringLiteral("hospital.db")), &error),
             qPrintable(error));
    QVERIFY2(database.initialize(&error), qPrintable(error));

    PatientTableModel model(database.database());
    const int initialRows = model.rowCount();
    QCOMPARE(initialRows, 4);

    PatientRepository repository(database);
    Patient patient = makePatient();
    QVERIFY2(repository.add(patient, &error), qPrintable(error));
    QVERIFY(patient.id > 0);

    model.refresh();
    QCOMPARE(model.rowCount(), initialRows + 1);

    patient.name = QStringLiteral("修改后的患者");
    patient.sex = 2;
    patient.height = 168.0;
    QVERIFY2(repository.update(patient, &error), qPrintable(error));
    model.refresh();

    bool foundUpdatedRow = false;
    for (int row = 0; row < model.rowCount(); ++row) {
        if (model.index(row, 0).data().toInt() == patient.id) {
            QCOMPARE(model.index(row, 2).data().toString(), patient.name);
            QCOMPARE(model.index(row, 3).data().toString(), QStringLiteral("女"));
            QCOMPARE(model.index(row, 5).data().toString(), QStringLiteral("168.0"));
            foundUpdatedRow = true;
            break;
        }
    }
    QVERIFY(foundUpdatedRow);

    QVERIFY2(repository.remove(patient.id, &error), qPrintable(error));
    model.refresh();
    QCOMPARE(model.rowCount(), initialRows);

    Patient reusedPatient = makePatient(
        QStringLiteral("编号复用患者"),
        QStringLiteral("110101199901011235"),
        QStringLiteral("13512345679"));
    QVERIFY2(repository.add(reusedPatient, &error), qPrintable(error));
    QCOMPARE(reusedPatient.id, 5);

    QVERIFY2(repository.remove(reusedPatient.id, &error), qPrintable(error));
    model.refresh();
    model.setSort(0, Qt::AscendingOrder);
    model.select();
    for (int row = 0; row < model.rowCount(); ++row) {
        QCOMPARE(model.index(row, 0).data().toInt(), row + 1);
    }
}

void HospitalTest::requiredFieldsAreRejected()
{
    QTemporaryDir directory;
    DatabaseManager database(QStringLiteral("test_required"));
    QString error;
    QVERIFY(database.open(directory.filePath(QStringLiteral("hospital.db")), &error));
    QVERIFY(database.initialize(&error));

    PatientRepository repository(database);
    Patient patient = makePatient(QStringLiteral(""), QStringLiteral(""), QStringLiteral(""));
    QVERIFY(!repository.add(patient, &error));
    QVERIFY(!error.isEmpty());

    patient = makePatient();
    patient.mobilePhone = QStringLiteral("123");
    QVERIFY(!repository.add(patient, &error));
    QVERIFY(error.contains(QStringLiteral("手机号")));
}

void HospitalTest::duplicateIdCardIsRejected()
{
    QTemporaryDir directory;
    DatabaseManager database(QStringLiteral("test_duplicate"));
    QString error;
    QVERIFY(database.open(directory.filePath(QStringLiteral("hospital.db")), &error));
    QVERIFY(database.initialize(&error));

    PatientRepository repository(database);
    Patient patient = makePatient();
    QVERIFY2(repository.add(patient, &error), qPrintable(error));

    Patient duplicate = makePatient(
        QStringLiteral("重复身份证"), patient.idCard, QStringLiteral("13512345679"));
    QVERIFY(!repository.add(duplicate, &error));
    QCOMPARE(error, QStringLiteral("该身份证号已存在，不能重复添加。"));
}

void HospitalTest::queryFindsMatchesAndEmptyResult()
{
    QTemporaryDir directory;
    DatabaseManager database(QStringLiteral("test_query"));
    QString error;
    QVERIFY(database.open(directory.filePath(QStringLiteral("hospital.db")), &error));
    QVERIFY(database.initialize(&error));

    PatientQueryModel model;
    QVERIFY2(model.search(QStringLiteral("张"), database.database(), &error),
             qPrintable(error));
    QCOMPARE(model.rowCount(), 1);
    QCOMPARE(model.index(0, 2).data().toString(), QStringLiteral("张三"));
    QCOMPARE(model.index(0, 3).data().toString(), QStringLiteral("男"));

    QVERIFY2(model.search(QStringLiteral("不存在的患者"), database.database(), &error),
             qPrintable(error));
    QCOMPARE(model.rowCount(), 0);
}

void HospitalTest::inlineTableEditPersists()
{
    QTemporaryDir directory;
    DatabaseManager database(QStringLiteral("test_inline_delegate"));
    QString error;
    QVERIFY(database.open(directory.filePath(QStringLiteral("hospital.db")), &error));
    QVERIFY(database.initialize(&error));

    PatientTableModel model(database.database());
    QVERIFY(model.rowCount() > 0);

    int targetRow = -1;
    for (int row = 0; row < model.rowCount(); ++row) {
        if (model.index(row, 2).data().toString() == QStringLiteral("张三")) {
            targetRow = row;
            break;
        }
    }
    QVERIFY(targetRow >= 0);

    QVERIFY(model.setData(model.index(targetRow, 3), 2, Qt::EditRole));
    QVERIFY(model.setData(model.index(targetRow, 5), 176.5, Qt::EditRole));
    QVERIFY2(model.submitAll(), qPrintable(model.lastError().text()));
    model.refresh();

    for (int row = 0; row < model.rowCount(); ++row) {
        if (model.index(row, 2).data().toString() == QStringLiteral("张三")) {
            QCOMPARE(model.index(row, 3).data().toString(), QStringLiteral("女"));
            QCOMPARE(model.index(row, 5).data().toString(), QStringLiteral("176.5"));
            return;
        }
    }
    QFAIL("Cannot find updated patient row");
}

void HospitalTest::invalidDatabasePathIsReported()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());

    DatabaseManager database(QStringLiteral("test_failure"));
    QString error;
    QVERIFY(!database.open(directory.path(), &error));
    QVERIFY(!error.isEmpty());
}

QTEST_MAIN(HospitalTest)
#include "test_hospital.moc"

