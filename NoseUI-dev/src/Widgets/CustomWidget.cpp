#include "CustomWidget.h"

#include <QStyleOption>
#include <QPainter>

CustomWidget::CustomWidget(QWidget *parent) : QWidget(parent) {
}

void CustomWidget::paintEvent(QPaintEvent *) {
    QStyleOption opt;
    opt.initFrom(this);
    QPainter p(this);
    style()->drawPrimitive(QStyle::PE_Widget, &opt, &p, this);
}
