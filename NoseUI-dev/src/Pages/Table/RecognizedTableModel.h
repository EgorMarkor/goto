#pragma once

#include <QAbstractListModel>

#include <QBrush>

#include "constants.h"

class RecognizedTableModel : public QAbstractListModel {
public:
    explicit RecognizedTableModel(QObject *parent = nullptr);

    QColor getNewLabelRowColor() const;
    void setNewLabelRowColor(QColor value);

    int rowCount(const QModelIndex &) const override;
    int columnCount(const QModelIndex &parent) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    Qt::ItemFlags flags(const QModelIndex &index) const override;

    void clear();
    void updateOnTimer();

    void removeRow(int rowIndex);

private:
    QBrush newLabelRowColor;
};