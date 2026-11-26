#pragma once

#include <QSqlTableModel>

class PatientTableModel final : public QSqlTableModel
{
    Q_OBJECT

public:
    explicit PatientTableModel(QSqlDatabase database, QObject *parent = nullptr);

    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    Qt::ItemFlags flags(const QModelIndex &index) const override;

    void refresh();
};

