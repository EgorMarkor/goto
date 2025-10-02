#include "RecognizedTableModel.h"

#include <QModelIndex>

#include "App.h"
#include "Misc/Tools.h"

RecognizedTableModel::RecognizedTableModel(QObject *parent): QAbstractListModel(parent) {
    setObjectName("TableModel");
}

QColor RecognizedTableModel::getNewLabelRowColor() const {
    return newLabelRowColor.color();
}

void RecognizedTableModel::setNewLabelRowColor(QColor value) {
    newLabelRowColor = value;
}

int RecognizedTableModel::rowCount(const QModelIndex &) const {
    return (int)App::recognizedTableData.size();
}

int RecognizedTableModel::columnCount(const QModelIndex &) const {
    return 1;
}

QVariant RecognizedTableModel::headerData(int section, Qt::Orientation orientation, int role) const {
    if (role == Qt::DisplayRole) {
        switch (orientation) {
            case Qt::Horizontal:
                return "Recognized";

            case Qt::Vertical:
                return section + 1;
        }
    }

    return {};
}

QVariant RecognizedTableModel::data(const QModelIndex &index, int role) const {
    switch (role) {
        case Qt::DisplayRole:
            return App::recognizedTableData[index.row()];

        case Qt::BackgroundRole:
            return newLabelRowColor;
    }

    return {};
}

Qt::ItemFlags RecognizedTableModel::flags(const QModelIndex &index) const {
    return Qt::ItemIsEnabled;
}

void RecognizedTableModel::clear() {
    App::recognizedTableData.clear();
    layoutChanged();
}

void RecognizedTableModel::updateOnTimer() {
    if (!App::boardData.commands.start) {
        return;
    }

    if (!App::recognizeChipData) {
        return;
    }

    if (App::data.aiModuleInfo.currentProcess) {
        if (App::data.aiModuleInfo.currentProcess->state() != QProcess::NotRunning) { //TODO: bad condition
            return;
        }
    }

    if (App::data.aiModuleInfo.chosenModel == -1) {
        return;
    }

    if (!App::dumpSRS(getNoseUIFolder() + "temp_recognition/temp.srs")) {
        return;
    }

    App::data.aiModuleInfo.processStage(App::data.aiModuleInfo.getCurrentModel().modelTypeIndex != AIModuleInfo::BinaryModel ? AIModuleConfigTemplates::MultiStage : AIModuleConfigTemplates::SingleStage, [this]() {
        QFile file(App::data.aiModuleInfo.outputFolder + "/classification_results.csv");
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            return;
        }

        QTextStream in(&file);
        in.readLine();
        App::recognizedTableData.clear();
        QDateTime dateTime;
        QStringList result;
        if (!in.atEnd()) {
            const QStringList &rowData = in.readLine().split(",");
            dateTime = QDateTime::fromString(rowData.value(1), "dd.MM.yyyy hh:mm:ss");
            result = rowData;
        }
        for (auto &rowIndex: App::tableData) {
            const QDateTime tableDateTime = QDateTime::fromString(rowIndex.stringValues[DATETIME_COLUMN_INDEX], "yyyy-MM-dd hh:mm:ss");
            if (tableDateTime == dateTime) {
                App::recognizedTableData.emplace_back(result.value(3));
                if (!in.atEnd()) {
                    const QStringList &rowData = in.readLine().split(",");
                    dateTime = QDateTime::fromString(rowData.value(1), "dd.MM.yyyy hh:mm:ss");
                    result = rowData;
                }
            } else {
                App::recognizedTableData.emplace_back("---");
            }
        }

        emit App::notifier.lastRecognizedRow(result);

        emit App::notifier.tableRecognized();
    });

    layoutChanged();
}

void RecognizedTableModel::removeRow(int rowIndex) {
    if (rowIndex < 0 || rowIndex >= rowCount({})) {
        return;
    }

    beginRemoveRows({}, rowIndex, rowIndex);
    App::tableData.erase(App::tableData.begin() + rowIndex);
    endRemoveRows();
}
