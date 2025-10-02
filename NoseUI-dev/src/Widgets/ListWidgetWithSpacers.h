#pragma once

#include <QListWidget>
#include <QStyledItemDelegate>

class ListWidgetWithSpacers : public QListWidget {
Q_OBJECT

public:
    explicit ListWidgetWithSpacers(QWidget *parent = nullptr);

    void addExpandingSpacer();

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    class SpacerDelegate : public QStyledItemDelegate {
    public:
        using QStyledItemDelegate::QStyledItemDelegate;
        void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override;
        QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override;
    };

    QListWidgetItem *spacerItem = nullptr;
};