#include "CSVWidget.h"

#include <QStandardItemModel>
#include <QFile>
#include <QTextStream>
#include <QHeaderView>

#define EXTRA_COLUMN_SPACE 10

QStandardItemModel *loadCsv(const QString &filePath, QVector<int> indexes) {
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return nullptr;
    }

    auto model = new QStandardItemModel;
    QTextStream in(&file);
    if (!in.atEnd()) {
        auto headersSplit = in.readLine().split(",");
        if (indexes.isEmpty()) {
            for (int i = 0; i < headersSplit.size(); ++i) {
                indexes.append(i);
            }
        }
        QStringList headers;
        for (int columnIndex: indexes) {
            if (columnIndex > headersSplit.size()) {
                qInfo() << "CSVWidget: Wrong columns set";
                return nullptr;
            }
            headers.append(headersSplit[columnIndex]);
        }
        model->setHorizontalHeaderLabels(headers);
    }

    int row = 0;
    const auto indexesCount = indexes.size();
    while (!in.atEnd()) {
        QStringList rowData = in.readLine().split(",");
        model->insertRow(row);
        for (auto i = 0; i < indexesCount; ++i) {
            model->setItem(row, i, new QStandardItem(rowData[indexes[i]]));
        }
        row++;
    }

    return model;
}

CSVWidget::CSVWidget(QWidget *parent) : QTableView(parent) {
    setObjectName("MeasureTable");
    horizontalHeader()->setSectionsClickable(false);
    verticalHeader()->setSectionsClickable(false);
}

void CSVWidget::load(const QString &filePath, const QVector<int> &indexes) {
    if (model()) {
        delete model();
        setModel(nullptr);
    }
    auto model = loadCsv(filePath, indexes);
    setModel(model);
    if (model) {
        resizeColumnsToContents();
        for (int col = 0; col < model->columnCount(); ++col) {
            setColumnWidth(col, columnWidth(col) + EXTRA_COLUMN_SPACE);
        }
    }
}

bool CSVWidget::dumpCSV(const QString &filePath, const QString &commentary) {
    const auto tableModel = model();
    if (!tableModel) {
        return false;
    }

    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        qInfo() << "Can't open file to save CSV: " << file.errorString();
        return false;
    }

    QTextStream out(&file);
    if (!commentary.isEmpty()) {
        out << commentary << ";\n;\n";
    }
    auto rowCount = tableModel->rowCount();
    auto columnCount = tableModel->columnCount();
    for (auto i = 0; i < rowCount; ++i) {
        for (auto j = 0; j < columnCount; ++j) {
            auto data = tableModel->data(tableModel->index(i, j), Qt::DisplayRole);
            out << data.toString();
            if (j != columnCount - 1) {
                out << ";";
            }
        }
        out << '\n';
    }

    return true;
}

void CSVWidget::clear() {
    if (auto model = this->model()) {
        setModel(nullptr);
        delete model;
    }
}