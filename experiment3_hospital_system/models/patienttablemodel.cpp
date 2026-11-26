#include "patienttablemodel.h"

#include "services/patientrepository.h"

#include <QDate>
#include <QDateTime>

PatientTableModel::PatientTableModel(QSqlDatabase database, QObject *parent)
    : QSqlTableModel(parent, std::move(database))
{
    setTable(QStringLiteral("Patient"));
    setEditStrategy(QSqlTableModel::OnManualSubmit);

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
    setSort(0, Qt::DescendingOrder);
    refresh();
}

QVariant PatientTableModel::data(const QModelIndex &index, int role) const
{
    if (role == Qt::DisplayRole) {
        if (index.column() == 3) {
            return PatientRepository::sexText(QSqlTableModel::data(index, role).toInt());
        }
        if (index.column() == 5 || index.column() == 6) {
            return QString::number(QSqlTableModel::data(index, role).toDouble(), 'f', 1);
        }
        if (index.column() == 9) {
            const QDateTime created =
                QDateTime::fromString(QSqlTableModel::data(index, role).toString(), Qt::ISODate);
            return created.isValid() ? created.toString(QStringLiteral("yyyy-MM-dd HH:mm"))
                                     : QSqlTableModel::data(index, role);
        }
    }
    return QSqlTableModel::data(index, role);
}

Qt::ItemFlags PatientTableModel::flags(const QModelIndex &index) const
{
    Qt::ItemFlags result = QSqlTableModel::flags(index);
    if (index.column() == 3 || index.column() == 5 || index.column() == 6) {
        result |= Qt::ItemIsEditable;
    } else {
        result &= ~Qt::ItemIsEditable;
    }
    return result;
}

void PatientTableModel::refresh()
{
    select();
}

