#include "databasemanager.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QSqlError>
#include <QSqlQuery>
#include <QStandardPaths>

namespace {
bool reportSqlError(QString *error, const QString &context, const QSqlError &sqlError)
{
    if (error) {
        *error = QStringLiteral("%1：%2").arg(context, sqlError.text());
    }
    return false;
}
}

DatabaseManager::DatabaseManager(QString connectionName)
    : m_connectionName(std::move(connectionName))
{
}

DatabaseManager::~DatabaseManager()
{
    close();
}

bool DatabaseManager::open(const QString &databasePath, QString *error)
{
    close();

    m_databasePath = databasePath;
    if (databasePath != QStringLiteral(":memory:")) {
        const QFileInfo databaseInfo(databasePath);
        QDir directory = databaseInfo.absoluteDir();
        if (!directory.exists() && !directory.mkpath(QStringLiteral("."))) {
            if (error) {
                *error = QStringLiteral("无法创建数据库目录：%1").arg(directory.absolutePath());
            }
            return false;
        }
        m_databasePath = databaseInfo.absoluteFilePath();
    }

    m_database = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), m_connectionName);
    m_database.setDatabaseName(m_databasePath);
    if (!m_database.open()) {
        if (error) {
            *error = QStringLiteral("数据库连接失败：%1").arg(m_database.lastError().text());
        }
        close();
        return false;
    }

    QSqlQuery pragma(m_database);
    if (!pragma.exec(QStringLiteral("PRAGMA foreign_keys = ON"))) {
        return reportSqlError(error, QStringLiteral("启用外键约束失败"), pragma.lastError());
    }

    return true;
}

bool DatabaseManager::initialize(QString *error)
{
    if (!m_database.isOpen()) {
        if (error) {
            *error = QStringLiteral("数据库尚未连接。");
        }
        return false;
    }

    if (!m_database.transaction()) {
        return reportSqlError(error, QStringLiteral("无法开始数据库初始化事务"), m_database.lastError());
    }

    if (!executeSchema(error) || !seedData(error) || !compactPatientIds(error)) {
        m_database.rollback();
        return false;
    }

    if (!m_database.commit()) {
        return reportSqlError(error, QStringLiteral("提交数据库初始化事务失败"), m_database.lastError());
    }
    return true;
}

bool DatabaseManager::isOpen() const
{
    return m_database.isOpen();
}

QString DatabaseManager::databasePath() const
{
    return m_databasePath;
}

QSqlDatabase DatabaseManager::database() const
{
    return m_database;
}

QString DatabaseManager::defaultDatabasePath()
{
    const QString environmentPath = qEnvironmentVariable("HOSPITAL_DB");
    if (!environmentPath.trimmed().isEmpty()) {
        return QFileInfo(environmentPath).absoluteFilePath();
    }

    const QString dataDirectory =
        QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    return QDir(dataDirectory).filePath(QStringLiteral("hospital.db"));
}

QString DatabaseManager::passwordHash(const QString &password)
{
    return QString::fromLatin1(
        QCryptographicHash::hash(password.toUtf8(), QCryptographicHash::Sha256).toHex());
}

bool DatabaseManager::executeSchema(QString *error)
{
    const QStringList statements = {
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS \"User\" ("
            "ID INTEGER PRIMARY KEY AUTOINCREMENT,"
            "FULLNAME TEXT NOT NULL,"
            "USERNAME TEXT NOT NULL UNIQUE,"
            "PASSWORD TEXT NOT NULL)"),
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS Patient ("
            "ID INTEGER PRIMARY KEY AUTOINCREMENT,"
            "ID_CARD TEXT NOT NULL UNIQUE,"
            "NAME TEXT NOT NULL,"
            "SEX INTEGER NOT NULL CHECK (SEX IN (0, 1, 2)),"
            "DOB TEXT NOT NULL,"
            "HEIGHT REAL NOT NULL CHECK (HEIGHT > 0 AND HEIGHT < 300),"
            "WEIGHT REAL NOT NULL CHECK (WEIGHT > 0 AND WEIGHT < 500),"
            "MOBILEPHONE TEXT NOT NULL,"
            "AGE INTEGER NOT NULL CHECK (AGE >= 0 AND AGE <= 150),"
            "CREATEDTIMESTAMP TEXT NOT NULL)"),
        QStringLiteral(
            "CREATE INDEX IF NOT EXISTS idx_patient_name ON Patient(NAME)"),
        QStringLiteral(
            "CREATE INDEX IF NOT EXISTS idx_patient_mobile ON Patient(MOBILEPHONE)"),
    };

    QSqlQuery query(m_database);
    for (const QString &statement : statements) {
        if (!query.exec(statement)) {
            return reportSqlError(error, QStringLiteral("创建数据表失败"), query.lastError());
        }
    }
    return true;
}

bool DatabaseManager::seedData(QString *error)
{
    QSqlQuery query(m_database);
    query.prepare(
        QStringLiteral("INSERT OR IGNORE INTO \"User\" "
                       "(FULLNAME, USERNAME, PASSWORD) VALUES (?, ?, ?)"));
    query.addBindValue(QStringLiteral("系统管理员"));
    query.addBindValue(QStringLiteral("admin"));
    query.addBindValue(passwordHash(QStringLiteral("123456")));
    if (!query.exec()) {
        return reportSqlError(error, QStringLiteral("初始化登录账号失败"), query.lastError());
    }

    const struct SeedPatient {
        const char *idCard;
        const char *name;
        int sex;
        const char *birthDate;
        double height;
        double weight;
        const char *mobile;
        int age;
    } seedPatients[] = {
        {"110101199001011234", "张三", 1, "1990-01-01", 175.0, 68.0, "13800000001", 36},
        {"110101199205122345", "李梅", 2, "1992-05-12", 162.0, 52.0, "13900000002", 34},
        {"110101198811083456", "王强", 1, "1988-11-08", 180.0, 78.0, "13700000003", 38},
        {"110101200002294567", "陈晨", 2, "2000-02-29", 168.0, 56.0, "13600000004", 26},
    };

    const QString timestamp = QDateTime::currentDateTime().toString(Qt::ISODate);
    query.prepare(
        QStringLiteral("INSERT OR IGNORE INTO Patient "
                       "(ID_CARD, NAME, SEX, DOB, HEIGHT, WEIGHT, MOBILEPHONE, AGE, "
                       "CREATEDTIMESTAMP) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)"));
    for (const SeedPatient &patient : seedPatients) {
        query.bindValue(0, QString::fromLatin1(patient.idCard));
        query.bindValue(1, QString::fromUtf8(patient.name));
        query.bindValue(2, patient.sex);
        query.bindValue(3, QString::fromLatin1(patient.birthDate));
        query.bindValue(4, patient.height);
        query.bindValue(5, patient.weight);
        query.bindValue(6, QString::fromLatin1(patient.mobile));
        query.bindValue(7, patient.age);
        query.bindValue(8, timestamp);
        if (!query.exec()) {
            return reportSqlError(error, QStringLiteral("初始化患者数据失败"), query.lastError());
        }
    }
    return true;
}

bool DatabaseManager::compactPatientIds(QString *error)
{
    QSqlQuery readQuery(m_database);
    if (!readQuery.exec(QStringLiteral("SELECT ID FROM Patient ORDER BY ID"))) {
        return reportSqlError(
            error, QStringLiteral("读取患者ID失败"), readQuery.lastError());
    }

    QList<int> ids;
    while (readQuery.next()) {
        ids.append(readQuery.value(0).toInt());
    }

    QSqlQuery updateQuery(m_database);
    int expectedId = 1;
    for (const int currentId : ids) {
        if (currentId != expectedId) {
            updateQuery.prepare(QStringLiteral("UPDATE Patient SET ID = ? WHERE ID = ?"));
            updateQuery.addBindValue(expectedId);
            updateQuery.addBindValue(currentId);
            if (!updateQuery.exec()) {
                return reportSqlError(
                    error, QStringLiteral("整理患者ID失败"), updateQuery.lastError());
            }
        }
        ++expectedId;
    }

    QSqlQuery sequenceQuery(m_database);
    sequenceQuery.prepare(
        QStringLiteral("UPDATE sqlite_sequence SET seq = ? WHERE name = 'Patient'"));
    sequenceQuery.addBindValue(ids.size());
    if (!sequenceQuery.exec()) {
        return reportSqlError(
            error, QStringLiteral("更新患者ID序号失败"), sequenceQuery.lastError());
    }
    return true;
}

void DatabaseManager::close()
{
    if (m_database.isValid()) {
        m_database.close();
    }
    m_database = QSqlDatabase();
    if (QSqlDatabase::contains(m_connectionName)) {
        QSqlDatabase::removeDatabase(m_connectionName);
    }
}

