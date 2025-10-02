#pragma once

#include <QAbstractListModel>

class DatasetsTableModel : public QAbstractListModel {
Q_OBJECT

    static const int PATH_COLUMN = 0;
    static const int TRAIN_COLUMN = 1;
    static const int TEST_COLUMN = 2;
    static const int VALIDATION_COLUMN = 3;
    static const int DISABLED_COLUMN = 4;
    static const int COLUMNS_COUNT = 5;

public:
    explicit DatasetsTableModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &) const override;
    int columnCount(const QModelIndex &parent) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    Qt::ItemFlags flags(const QModelIndex &index) const override;
    bool setData(const QModelIndex &index, const QVariant &value, int role) override;

    void addDataset(const QString &folderPath);
    void clear();
    void reset();

signals:
    void datasetsChanged();

private:
    QString headerLabels[COLUMNS_COUNT] = {"Dataset folder", "Train", "Test", "Validation", "Disable"};
};