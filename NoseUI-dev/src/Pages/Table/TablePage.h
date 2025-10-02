#pragma once

#include <QWidget>
#include <QTableView>
#include <QLabel>

#include "RecognizedTableModel.h"
#include "TableModel.h"

class TablePage : public QWidget {
Q_OBJECT

    Q_PROPERTY(QColor newLabelRowColor READ getNewLabelRowColor WRITE setNewLabelRowColor);

    RecognizedTableModel *recognizedTableModel = nullptr;
    QTableView *recognizedTableWidget = nullptr;
    TableModel *tableModel = nullptr;
    QTableView *tableWidget = nullptr;

    QLabel *fixRowWidget = nullptr;
    size_t fixedRowIndex = 0;

    void fixRow();

    void dumpCSV();
    void dumpSRS();
    void saveTable();
    void loadTable();

    QColor getNewLabelRowColor() const;
    void setNewLabelRowColor(QColor value);

public:
    explicit TablePage(QWidget *parent = nullptr);
};