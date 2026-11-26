#include "patientitemdelegate.h"

#include <QComboBox>
#include <QDoubleSpinBox>

PatientItemDelegate::PatientItemDelegate(QObject *parent)
    : QStyledItemDelegate(parent)
{
}

QWidget *PatientItemDelegate::createEditor(
    QWidget *parent,
    const QStyleOptionViewItem &,
    const QModelIndex &index) const
{
    if (index.column() == 3) {
        auto *editor = new QComboBox(parent);
        editor->addItem(QStringLiteral("未知"), 0);
        editor->addItem(QStringLiteral("男"), 1);
        editor->addItem(QStringLiteral("女"), 2);
        return editor;
    }
    if (index.column() == 5) {
        auto *editor = new QDoubleSpinBox(parent);
        editor->setRange(0.1, 299.9);
        editor->setDecimals(1);
        editor->setSuffix(QStringLiteral(" cm"));
        return editor;
    }
    if (index.column() == 6) {
        auto *editor = new QDoubleSpinBox(parent);
        editor->setRange(0.1, 499.9);
        editor->setDecimals(1);
        editor->setSuffix(QStringLiteral(" kg"));
        return editor;
    }
    return QStyledItemDelegate::createEditor(parent, {}, index);
}

void PatientItemDelegate::setEditorData(QWidget *editor, const QModelIndex &index) const
{
    if (auto *comboBox = qobject_cast<QComboBox *>(editor)) {
        const int position = comboBox->findData(index.data(Qt::EditRole).toInt());
        comboBox->setCurrentIndex(position < 0 ? 0 : position);
        return;
    }
    if (auto *spinBox = qobject_cast<QDoubleSpinBox *>(editor)) {
        spinBox->setValue(index.data(Qt::EditRole).toDouble());
        return;
    }
    QStyledItemDelegate::setEditorData(editor, index);
}

void PatientItemDelegate::setModelData(
    QWidget *editor,
    QAbstractItemModel *model,
    const QModelIndex &index) const
{
    if (auto *comboBox = qobject_cast<QComboBox *>(editor)) {
        model->setData(index, comboBox->currentData().toInt(), Qt::EditRole);
        return;
    }
    if (auto *spinBox = qobject_cast<QDoubleSpinBox *>(editor)) {
        model->setData(index, spinBox->value(), Qt::EditRole);
        return;
    }
    QStyledItemDelegate::setModelData(editor, model, index);
}

void PatientItemDelegate::updateEditorGeometry(
    QWidget *editor,
    const QStyleOptionViewItem &option,
    const QModelIndex &) const
{
    editor->setGeometry(option.rect);
}

