#pragma once

#include <QTableView>

class CSVWidget : public QTableView {
Q_OBJECT

public:
    explicit CSVWidget(QWidget *parent = nullptr);

    void load(const QString &filePath, const QVector<int> &indexes = {});
    bool dumpCSV(const QString &filePath, const QString &commentary = "");
    void clear();
};