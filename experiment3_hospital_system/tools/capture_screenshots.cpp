#include "database/databasemanager.h"
#include "dialogs/patienteditdialog.h"
#include "mainwindow.h"
#include "services/patientrepository.h"
#include "ui/patientwidget.h"
#include "ui/welcomewidget.h"

#include <QApplication>
#include <QDir>
#include <QFileInfo>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSqlError>
#include <QSqlQuery>
#include <QTableView>
#include <QTimer>
#include <QToolButton>
#include <QtTest>

namespace {
bool saveWidget(QWidget *widget, const QString &path)
{
    QApplication::processEvents();
    QTest::qWait(80);
    return widget->grab().save(path, "PNG");
}

void setText(QWidget &root, const QString &objectName, const QString &text)
{
    auto *edit = root.findChild<QLineEdit *>(objectName);
    if (!edit) {
        qFatal("Cannot find line edit %s", qPrintable(objectName));
    }
    edit->setText(text);
}

void click(QWidget &root, const QString &objectName)
{
    auto *button = root.findChild<QPushButton *>(objectName);
    if (!button) {
        qFatal("Cannot find button %s", qPrintable(objectName));
    }
    QTest::mouseClick(button, Qt::LeftButton);
    QApplication::processEvents();
}
}

int main(int argc, char *argv[])
{
    QApplication application(argc, argv);
    QApplication::setApplicationName(QStringLiteral("HospitalSystemScreenshots"));
    QApplication::setOrganizationName(QStringLiteral("DGUT"));
    QApplication::setStyle(QStringLiteral("Fusion"));

    const QString outputDirectory =
        application.arguments().value(1, QStringLiteral("docs/screenshots"));
    if (!QDir().mkpath(outputDirectory)) {
        qCritical("Cannot create output directory: %s", qPrintable(outputDirectory));
        return 1;
    }

    const QString databasePath =
        application.arguments().value(2, QStringLiteral("database/hospital.db"));
    if (!QFileInfo::exists(databasePath)) {
        qCritical("Database does not exist: %s", qPrintable(databasePath));
        return 2;
    }

    DatabaseManager database(QStringLiteral("capture_database"));
    QString error;
    if (!database.open(databasePath, &error)
        || !database.initialize(&error)) {
        qCritical("%s", qPrintable(error));
        return 3;
    }

    QSqlQuery cleanupQuery(database.database());
    cleanupQuery.prepare(QStringLiteral("DELETE FROM Patient WHERE ID_CARD = ?"));
    cleanupQuery.addBindValue(QStringLiteral("110101199505061234"));
    if (!cleanupQuery.exec()) {
        qCritical("%s", qPrintable(cleanupQuery.lastError().text()));
        return 4;
    }

    MainWindow window(database);
    window.resize(1100, 700);
    window.show();
    QTest::qWait(150);

    if (!saveWidget(
            &window,
            outputDirectory + QStringLiteral("/01-login.png"))) {
        return 5;
    }

    setText(window, QStringLiteral("passwordEdit"), QStringLiteral("wrong"));
    click(window, QStringLiteral("loginButton"));
    if (!saveWidget(
            &window,
            outputDirectory + QStringLiteral("/02-login-error.png"))) {
        return 6;
    }

    setText(window, QStringLiteral("passwordEdit"), QStringLiteral("123456"));
    click(window, QStringLiteral("loginButton"));
    QTest::qWait(100);
    if (!saveWidget(
            &window,
            outputDirectory + QStringLiteral("/03-welcome.png"))) {
        return 7;
    }

    click(window, QStringLiteral("patientButton"));
    if (!saveWidget(
            &window,
            outputDirectory + QStringLiteral("/03-patient-list.png"))) {
        return 8;
    }

    setText(window, QStringLiteral("patientSearchEdit"), QStringLiteral("张"));
    click(window, QStringLiteral("searchButton"));
    if (!saveWidget(
            &window,
            outputDirectory + QStringLiteral("/04-query-result.png"))) {
        return 9;
    }

    setText(window, QStringLiteral("patientSearchEdit"), QStringLiteral("不存在的患者"));
    click(window, QStringLiteral("searchButton"));
    if (!saveWidget(
            &window,
            outputDirectory + QStringLiteral("/05-query-empty.png"))) {
        return 10;
    }

    setText(window, QStringLiteral("patientSearchEdit"), QString());
    click(window, QStringLiteral("searchButton"));

    PatientRepository repository(database);
    PatientEditDialog addDialog(repository, {}, &window);
    addDialog.show();
    QTest::qWait(80);
    if (!saveWidget(
            &addDialog,
            outputDirectory + QStringLiteral("/06-add-patient.png"))) {
        return 11;
    }
    addDialog.close();

    Patient addedPatient;
    addedPatient.name = QStringLiteral("赵敏");
    addedPatient.idCard = QStringLiteral("110101199505061234");
    addedPatient.sex = 2;
    addedPatient.birthDate = QDate(1995, 6, 6);
    addedPatient.height = 165.5;
    addedPatient.weight = 55.0;
    addedPatient.mobilePhone = QStringLiteral("13500000005");
    addedPatient.age = PatientRepository::calculateAge(addedPatient.birthDate);
    if (!repository.add(addedPatient, &error)) {
        qCritical("%s", qPrintable(error));
        return 12;
    }
    auto *patientPage =
        window.findChild<PatientWidget *>(QStringLiteral("PatientWidget"));
    if (!patientPage) {
        return 13;
    }
    patientPage->refreshData();
    if (!saveWidget(
            &window,
            outputDirectory + QStringLiteral("/07-add-result.png"))) {
        return 14;
    }

    Patient samplePatient;
    if (!repository.findById(1, &samplePatient, &error)) {
        qCritical("%s", qPrintable(error));
        return 15;
    }
    PatientEditDialog editDialog(repository, samplePatient, &window);
    editDialog.show();
    QTest::qWait(80);
    if (!saveWidget(
            &editDialog,
            outputDirectory + QStringLiteral("/08-edit-patient.png"))) {
        return 16;
    }
    editDialog.close();

    addedPatient.name = QStringLiteral("赵敏（修改后）");
    addedPatient.height = 166.0;
    if (!repository.update(addedPatient, &error)) {
        qCritical("%s", qPrintable(error));
        return 17;
    }
    patientPage->refreshData();
    if (!saveWidget(
            &window,
            outputDirectory + QStringLiteral("/09-edit-result.png"))) {
        return 18;
    }

    auto *table = window.findChild<QTableView *>(QStringLiteral("patientTableView"));
    if (!table || table->model()->rowCount() == 0) {
        return 19;
    }
    for (int row = 0; row < table->model()->rowCount(); ++row) {
        if (table->model()->index(row, 0).data().toInt() == addedPatient.id) {
            table->selectRow(row);
            break;
        }
    }
    bool confirmationSaved = false;
    QTimer::singleShot(150, &window, [&confirmationSaved, &outputDirectory] {
        auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
        if (box) {
            confirmationSaved = box->grab().save(
                outputDirectory + QStringLiteral("/10-delete-confirm.png"), "PNG");
            box->done(QMessageBox::No);
        }
    });
    click(window, QStringLiteral("deletePatientButton"));

    if (!confirmationSaved) {
        return 20;
    }
    if (!repository.remove(addedPatient.id, &error)) {
        qCritical("%s", qPrintable(error));
        return 21;
    }
    patientPage->refreshData();
    if (!saveWidget(
            &window,
            outputDirectory + QStringLiteral("/11-delete-result.png"))) {
        return 22;
    }

    auto *backButton =
        patientPage->findChild<QToolButton *>(QStringLiteral("backButton"));
    auto *welcomePage =
        window.findChild<WelcomeWidget *>(QStringLiteral("WelcomeWidget"));
    if (!backButton || !welcomePage) {
        return 23;
    }
    QTest::mouseClick(backButton, Qt::LeftButton);
    QApplication::processEvents();
    if (!welcomePage->isVisible()) {
        return 24;
    }
    if (!saveWidget(
            &window,
            outputDirectory + QStringLiteral("/12-back-to-welcome.png"))) {
        return 25;
    }

    return 0;
}

