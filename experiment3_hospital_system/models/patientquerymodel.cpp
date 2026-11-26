#include "patientquerymodel.h"

#include "services/patientrepository.h"

#include <QDateTime>
#include <QSqlError>
#include <QSqlQuery>

PatientQueryModel::PatientQueryModel(QObject *parent)
    : QSqlQueryModel(parent)
{
    applyHeaders();
}

QVariant PatientQueryModel::data(const QModelIndex &index, int role) const
{
    if (role == Qt::DisplayRole) {
        if (index.column() == 3) {
            return PatientRepository::sexText(QSqlQueryModel::data(index, role).toInt());
        }
        if (index.column() == 5 || index.column() == 6) {
            return QString::number(QSqlQueryModel::data(index, role).toDouble(), 'f', 1);
        }
        if (index.column() == 9) {
            const QDateTime created =
                QDateTime::fromString(QSqlQueryModel::data(index, role).toString(), Qt::ISODate);
            return created.isValid() ? created.toString(QStringLiteral("yyyy-MM-dd HH:mm"))
                                     : QSqlQueryModel::data(index, role);
        }
    }
    return QSqlQueryModel::data(index, role);
}

bool PatientQueryModel::search(
    const QString &text,
    QSqlDatabase database,
    QString *error)
{
    QString escaped = text.trimmed();
    escaped.replace(QLatin1Char('\\'), QStringLiteral("\\\\"));
    escaped.replace(QLatin1Char('%'), QStringLiteral("\\%"));
    escaped.replace(QLatin1Char('_'), QStringLiteral("\\_"));
    const QString pattern = QLatin1Char('%') + escaped + QLatin1Char('%');

    QSqlQuery query(database);
    query.prepare(
        QStringLiteral("SELECT ID, ID_CARD, NAME, SEX, DOB, HEIGHT, WEIGHT, "
                       "MOBILEPHONE, AGE, CREATEDTIMESTAMP FROM Patient "
                       "WHERE NAME LIKE ? ESCAPE '\\' "
                       "OR ID_CARD LIKE ? ESCAPE '\\' "
                       "OR MOBILEPHONE LIKE ? ESCAPE '\\' "
                       "ORDER BY ID DESC"));
    query.addBindValue(pattern);
    query.addBindValue(pattern);
    query.addBindValue(pattern);
    if (!query.exec()) {
        if (error) {
            *error = QStringLiteral("查询患者失败：%1").arg(query.lastError().text());
        }
        return false;
    }

    setQuery(std::move(query));
    applyHeaders();
    return true;
}

void PatientQueryModel::applyHeaders()
{
    const QStringList headers = {
        QStringLiteral("ID"),
        QStringLiteral("身份证号"),
        QStringLiteral("姓名"),
        QStringLiteral("性别"),
        QStringLiteral("出生日期"),
        QStringLiteral("身高(cm)"),
        QStringLiteral("体重(kg)"),
        QStringLiteral("手机号"),
        QStringLiteral("年龄"),
        QStringLiteral("创建时间"),
    };
    for (int column = 0; column < headers.size(); ++column) {
        setHeaderData(column, Qt::Horizontal, headers.at(column));
    }
}

