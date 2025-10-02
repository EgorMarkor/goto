#include "ChannelsPolarChartView.h"

#include <QValueAxis>

ChannelsPolarChartView::ChannelsPolarChartView(QChart *chart) : QChartView(chart) {
}

void ChannelsPolarChartView::enableZoom(bool isEnable) {
    zoomEnabled = isEnable;
}

void ChannelsPolarChartView::wheelEvent(QWheelEvent *event) {
    if (!zoomEnabled) {
        return;
    }

    auto radialAxis = (QValueAxis *)chart()->axes(Qt::Vertical)[0];
    qreal newRange = radialAxis->max();
    if (event->angleDelta().y() > 0) {
        newRange *= 0.9;
    } else {
        newRange *= 1.1;
    }

    radialAxis->setRange(0.0, newRange);
}