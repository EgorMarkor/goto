#include "ListWidgetWithSpacers.h"

ListWidgetWithSpacers::ListWidgetWithSpacers(QWidget *parent) : QListWidget(parent) {
    setFocusPolicy(Qt::NoFocus);
    setSelectionMode(QAbstractItemView::SingleSelection);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    setItemDelegate(new SpacerDelegate(this));
}

void ListWidgetWithSpacers::addExpandingSpacer() {
    spacerItem = new QListWidgetItem();
    spacerItem->setFlags(Qt::NoItemFlags);
    spacerItem->setData(Qt::UserRole, true);
    spacerItem->setSizeHint(QSize(0, 0));
    addItem(spacerItem);
}

void ListWidgetWithSpacers::resizeEvent(QResizeEvent *event) {
    QListWidget::resizeEvent(event);

    if (!spacerItem) {
        return;
    }

    int totalHeight = viewport()->height();
    int usedHeight = 0;

    for (int i = 0; i < count(); ++i) {
        if (item(i) == spacerItem) {
            continue;
        }
        usedHeight += sizeHintForRow(i);
    }

    int spacerHeight = totalHeight - usedHeight;
    if (spacerHeight < 0) {
        spacerHeight = 0;
    }

    spacerItem->setSizeHint(QSize(0, spacerHeight));
}

void ListWidgetWithSpacers::SpacerDelegate::paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const {
    bool isSpacer = index.data(Qt::UserRole).toBool();
    if (isSpacer) {
        return;
    }

    QStyledItemDelegate::paint(painter, option, index);
}

QSize ListWidgetWithSpacers::SpacerDelegate::sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const {
    bool isSpacer = index.data(Qt::UserRole).toBool();
    if (isSpacer) {
        return {option.rect.width(), index.data(Qt::SizeHintRole).toSize().height()};
    }

    return QStyledItemDelegate::sizeHint(option, index);
}
