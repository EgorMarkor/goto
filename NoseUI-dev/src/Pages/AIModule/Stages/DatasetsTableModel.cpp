#include "DatasetsTableModel.h"

#include <QModelIndex>

#include "App.h"

DatasetsTableModel::DatasetsTableModel(QObject *parent) : QAbstractListModel(parent) {
    setObjectName("TableModel");
}

int DatasetsTableModel::rowCount(const QModelIndex &) const {
    return (int)App::data.aiModuleInfo.datasets.size();
}

int DatasetsTableModel::columnCount(const QModelIndex &) const {
    return COLUMNS_COUNT;
}

QVariant DatasetsTableModel::headerData(int section, Qt::Orientation orientation, int role) const {
    if (role == Qt::DisplayRole && orientation == Qt::Horizontal) {
        return headerLabels[section];
    }
    return {};
}

QVariant DatasetsTableModel::data(const QModelIndex &index, int role) const {
    if (!index.isValid() || index.row() >= App::data.aiModuleInfo.datasets.size() || index.column() >= columnCount(index)) {
        return {};
    }

    switch (role) {
        case Qt::DisplayRole:
            switch (index.column()) {
                case PATH_COLUMN:
                    return App::data.aiModuleInfo.datasets[index.row()].folderPath;
                default:
                    return {};
            }
        case Qt::CheckStateRole:
            switch (index.column()) {
                case TRAIN_COLUMN:
                    return App::data.aiModuleInfo.datasets[index.row()].isTrain ? Qt::Checked : Qt::Unchecked;
                case TEST_COLUMN:
                    return App::data.aiModuleInfo.datasets[index.row()].isTest ? Qt::Checked : Qt::Unchecked;
                case VALIDATION_COLUMN:
                    return App::data.aiModuleInfo.datasets[index.row()].isValidation ? Qt::Checked : Qt::Unchecked;
                case DISABLED_COLUMN:
                    return App::data.aiModuleInfo.datasets[index.row()].isDisabled ? Qt::Checked : Qt::Unchecked;
                default:
                    return {};
            }
        default:
            return {};
    }
}

Qt::ItemFlags DatasetsTableModel::flags(const QModelIndex &index) const {
    if (!index.isValid()) {
        return Qt::NoItemFlags;
    }

    switch (index.column()) {
        case PATH_COLUMN:
            return Qt::ItemIsEnabled;
        case TRAIN_COLUMN:
        case TEST_COLUMN:
        case VALIDATION_COLUMN:
        case DISABLED_COLUMN:
            return Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsUserCheckable;
        default:
            return Qt::NoItemFlags;
    }
}

bool DatasetsTableModel::setData(const QModelIndex &index, const QVariant &value, int role) {
    if (!index.isValid() || role != Qt::CheckStateRole) {
        return false;
    }

    auto &dataset = App::data.aiModuleInfo.datasets[index.row()];
    auto resetFlags = [&]() {
        dataset.isTrain = false;
        dataset.isTest = false;
        dataset.isValidation = false;
        dataset.isDisabled = false;
    };

    switch (index.column()) {
        case TRAIN_COLUMN:
            resetFlags();
            dataset.isTrain = true;
            break;
        case TEST_COLUMN:
            resetFlags();
            dataset.isTest = true;
            break;
        case VALIDATION_COLUMN:
            resetFlags();
            dataset.isValidation = true;
            break;
        case DISABLED_COLUMN:
            resetFlags();
            dataset.isDisabled = true;
            break;
        default:
            return false;
    }

    layoutChanged();

    App::data.aiModuleInfo.isDatasetsPreprocessed = false;
    emit datasetsChanged();

    return true;
}

void DatasetsTableModel::addDataset(const QString &folderPath) {
    if (App::data.aiModuleInfo.datasets.contains(folderPath)) {
        return;
    }
    App::data.aiModuleInfo.datasets.append({folderPath});
    layoutChanged();
}

void DatasetsTableModel::clear() {
    App::data.aiModuleInfo.datasets.clear();
    layoutChanged();

    App::data.aiModuleInfo.isDatasetsPreprocessed = false;
    emit datasetsChanged();
}

void DatasetsTableModel::reset() {
    layoutChanged();
    App::data.aiModuleInfo.isDatasetsPreprocessed = false;
    emit datasetsChanged();
}
