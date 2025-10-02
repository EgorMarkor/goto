#pragma once

#include <QAbstractListModel>

#include <QBrush>

#include "constants.h"

#if defined(Q_OS_WIN)
#define OHM_LABEL "ohm"
#else
#define OHM_LABEL "Ω"
#endif

class TableModel : public QAbstractListModel {
public:
    explicit TableModel(QObject *parent = nullptr);

    QColor getNewLabelRowColor() const;
    void setNewLabelRowColor(QColor value);
    void setCurrentLabel(size_t fromIndex, const QString &label);

    int rowCount(const QModelIndex &) const override;
    int columnCount(const QModelIndex &parent) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    Qt::ItemFlags flags(const QModelIndex &index) const override;
    bool setData(const QModelIndex &index, const QVariant &value, int role) override;

    void clearColumn(int columnIndex);
    void removeRow(int rowIndex);

    void clear();
    void load();
    void prepareToFillTable();
    void updateOnTimer();
    void clearUnfinishedRow();

    const QString datetimeMask = "yyyy-MM-dd hh:mm:ss";

private:
    QBrush newLabelRowColor;
    int curCalculationNumber = 0;
    int curChannelNumber = 0;

    QString currentLabel;

    QString headerLabels[TABLE_COLUMNS_COUNT] = {
            "Time [s]",
            "Datetime",
            "Label",
            "U ref [V]",
            "T1 [°C]",
            "T2 [°C]",
            "Rt1 [" + QString(OHM_LABEL) + "]",
            "Rt2 [" + QString(OHM_LABEL) + "]",
            "Ts6 [°C]",
            "Hs6 [%]",
            "Ps6 [kPa]",
            "Ts7 [°C]",
            "Hs7 [%]",
            "Ps7 [kPa]"
    };
};