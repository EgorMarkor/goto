#pragma once

#include <QTableWidget>

class ChannelsTable : public QTableWidget {
Q_OBJECT

public:
    explicit ChannelsTable(QWidget *parent = nullptr);
    void addRow(bool isNew = true);

signals:
    void diapasonChanged();
};