#pragma once

#include <QSqlQueryModel>

class PatientQueryModel final : public QSqlQueryModel
{
    Q_OBJECT

public:
    explicit PatientQueryModel(QObject *parent = nullptr);

    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    bool search(const QString &text, QSqlDatabase database, QString *error = nullptr);

private:
    void applyHeaders();
};

