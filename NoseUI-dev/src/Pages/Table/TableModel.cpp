#include "TableModel.h"

#include <QModelIndex>
#include <QDateTime>

#include "App.h"

TableModel::TableModel(QObject *parent): QAbstractListModel(parent) {
    setObjectName("TableModel");

    for (int channelNum = 0; channelNum < CHANNELS_COUNT; channelNum++) {
        headerLabels[TABLE_MAIN_COLUMNS_COUNT + channelNum] = QString("R%1 [%2]").arg(channelNum + 1).arg(OHM_LABEL);
    }

    connect(&App::notifier, &Notifier::measureStopped, this, &TableModel::clearUnfinishedRow);
    connect(&App::notifier, &Notifier::disconnected, this, &TableModel::clearUnfinishedRow);
}

QColor TableModel::getNewLabelRowColor() const {
    return newLabelRowColor.color();
}

void TableModel::setNewLabelRowColor(QColor value) {
    newLabelRowColor = value;
}

void TableModel::setCurrentLabel(size_t fromIndex, const QString &label) {
    App::labelsTimings.back().label = label;

    for (size_t rowIndex = fromIndex; rowIndex < App::tableData.size(); rowIndex++) {
        App::tableData[rowIndex].stringValues[LABEL_COLUMN_INDEX] = label;
    }
    layoutChanged();

    currentLabel = label;
}

int TableModel::rowCount(const QModelIndex &) const {
    return (int)App::tableData.size();
}

int TableModel::columnCount(const QModelIndex &) const {
    return TABLE_COLUMNS_COUNT;
}

QVariant TableModel::headerData(int section, Qt::Orientation orientation, int role) const {
    if (role == Qt::DisplayRole) {
        switch (orientation) {
            case Qt::Horizontal:
                return headerLabels[section];

            case Qt::Vertical:
                return section + 1;
        }
    }

    return {};
}

QVariant TableModel::data(const QModelIndex &index, int role) const {
    switch (role) {
        case Qt::DisplayRole:
        case Qt::EditRole:
            return App::tableData[index.row()].stringValues[index.column()];

        case Qt::BackgroundRole:
            if (index.row() == 0 || App::tableData[index.row()].stringValues[LABEL_COLUMN_INDEX] != App::tableData[index.row() - 1].stringValues[LABEL_COLUMN_INDEX]) {
                return newLabelRowColor;
            }
    }

    return {};
}

Qt::ItemFlags TableModel::flags(const QModelIndex &index) const {
    if (index.column() == LABEL_COLUMN_INDEX) {
        return Qt::ItemIsEnabled | Qt::ItemIsEditable;
    }

    return Qt::ItemIsEnabled;
}

bool TableModel::setData(const QModelIndex &index, const QVariant &value, int role) {
    if (index.isValid() && role == Qt::EditRole) {
        App::tableData[index.row()].stringValues[index.column()] = value.toString();
        layoutChanged();
        return true;
    }

    return false;
}

void TableModel::clearColumn(int columnIndex) {
    if (columnIndex < 0 || columnIndex >= columnCount({})) {
        return;
    }

    for (auto &row: App::tableData) {
        row.stringValues[columnIndex] = "";
        if (columnIndex >= TABLE_MAIN_COLUMNS_COUNT) {
            row.stringValues[columnIndex] = "1";
            row.channelsValues[columnIndex - TABLE_MAIN_COLUMNS_COUNT] = 1;
        }
    }

    layoutChanged();
}

void TableModel::removeRow(int rowIndex) {
    if (rowIndex < 0 || rowIndex >= rowCount({})) {
        return;
    }

    beginRemoveRows({}, rowIndex, rowIndex);
    App::tableData.erase(App::tableData.begin() + rowIndex);
    endRemoveRows();
}

void TableModel::clear() {
    App::tableData.clear();
    layoutChanged();
    emit App::notifier.tableCleared();
}

void TableModel::load() {
    layoutChanged();
    emit App::notifier.tableLoaded();
}

void TableModel::prepareToFillTable() {
    curCalculationNumber = App::boardData.measOutputParameters.calculationNumber;
    curChannelNumber = 0;
    App::tableData.emplace_back();
}

void TableModel::updateOnTimer() {
    if (!App::boardData.commands.start) {
        return;
    }

    const auto &oldMeasureOutput = App::boardData.measOutputParameters;
    const auto &measureOutput = App::boardData.measureOutput;
    const auto &sixthSensor = measureOutput.complexSensors[0];
    const auto &seventhSensor = measureOutput.complexSensors[1];
    auto &row = App::tableData.back();

    int fillRowTo = oldMeasureOutput.channelNum;
    const bool isRowFinished = oldMeasureOutput.calculationNumber > curCalculationNumber;
    if (isRowFinished) {
        curCalculationNumber = oldMeasureOutput.calculationNumber;
        row.stringValues[0] = QString::asprintf("%.2lf", (float)oldMeasureOutput.time / 100);
        row.stringValues[DATETIME_COLUMN_INDEX] = QDateTime::currentDateTime().toString(datetimeMask);
        row.stringValues[LABEL_COLUMN_INDEX] = currentLabel;
        row.stringValues[3] = QString::asprintf("%.3lf", (float)oldMeasureOutput.uRef / 1000);
        row.stringValues[4] = QString::asprintf("%.1lf", (float)measureOutput.t1 / 10);
        row.stringValues[5] = QString::asprintf("%.1lf", (float)measureOutput.t2 / 10);
        row.stringValues[6] = QString::asprintf("%.1lf", (float)measureOutput.r1 / 10);
        row.stringValues[7] = QString::asprintf("%.1lf", (float)measureOutput.r2 / 10);
        row.stringValues[8] = QString::asprintf("%.2lf", (float)sixthSensor.temperature / 100);
        row.stringValues[9] = QString::asprintf("%.2lf", (float)(float)sixthSensor.humidity / 100);
        row.stringValues[10] = QString::asprintf("%.3lf", ((float)sixthSensor.pressure + 50000) / 1000);
        row.stringValues[11] = QString::asprintf("%.2lf", (float)seventhSensor.temperature / 100);
        row.stringValues[12] = QString::asprintf("%.2lf", (float)(float)seventhSensor.humidity / 100);
        row.stringValues[13] = QString::asprintf("%.3lf", ((float)seventhSensor.pressure + 50000) / 1000);
        fillRowTo = CHANNELS_COUNT;
    }

    for (; curChannelNumber < fillRowTo; curChannelNumber++) {
        const float value = App::boardData.r[curChannelNumber];
        if (value == 1.0) {
            row.stringValues[TABLE_MAIN_COLUMNS_COUNT + curChannelNumber] = "inf";
        } else {
            auto format = "%." + std::to_string(App::data.userSettings.precision) + (value < 1000 ? 'f' : 'e');
            row.stringValues[TABLE_MAIN_COLUMNS_COUNT + curChannelNumber] = QString::asprintf(format.c_str(), value);
        }
        row.channelsValues[curChannelNumber] = value;
    }

    if (isRowFinished) {
        curChannelNumber = 0;
        App::tableData.emplace_back();
        emit App::notifier.tableRowFinished();
    }

    layoutChanged();
}

void TableModel::clearUnfinishedRow() {
    if (App::tableData.empty()) {
        return;
    }

    if (!App::tableData.back().stringValues[0].isEmpty()) {
        return;
    }

    App::tableData.pop_back();
    layoutChanged();
}
