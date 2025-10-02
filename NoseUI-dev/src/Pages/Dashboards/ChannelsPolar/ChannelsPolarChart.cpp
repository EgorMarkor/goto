#include "ChannelsPolarChart.h"

#include <QGraphicsLayout>
#include <QLineSeries>

#include "App.h"

ChannelsPolarChart::ChannelsPolarChart() {
    setObjectName("ChannelsPolarChart");

    // Customize chart background
    setMargins({0, 0, 0, 0});
    setBackgroundRoundness(0);
    setBackgroundVisible(false);
    layout()->setContentsMargins(0, 0, 0, 0);
    connect(this, &QChart::plotAreaChanged, [this](const QRectF &plotArea) {
        QTransform transform;
        transform.translate(-plotArea.left() + 30, 0); //TODO: add scale from labels size
        setTransform(transform);
        legend()->setTransform(transform);
    });

    // Customize chart background
    //    QLinearGradient backgroundGradient;
    //    backgroundGradient.setStart(QPointF(0, 0));
    //    backgroundGradient.setFinalStop(QPointF(0, 1));
    //    backgroundGradient.setColorAt(0.0, QRgb(0xd2d0d1));
    //    backgroundGradient.setColorAt(1.0, QRgb(0x4c4547));
    //    backgroundGradient.setCoordinateMode(QGradient::ObjectBoundingMode);
    //    setBackgroundBrush(backgroundGradient);

    // Customize legend
    legend()->setLabelBrush(QBrush("#98a1b7"));
    legend()->setAlignment(Qt::AlignRight);

    // Setup axes
    angularAxis = new QValueAxis();
    angularAxis->setGridLinePen(QPen(QColor("#4e5363"), 1));
    angularAxis->setTickCount(CHANNELS_COUNT + 1);
    angularAxis->setRange(1, CHANNELS_COUNT + 1);
    angularAxis->setLabelsBrush(QBrush("#98a1b7"));
    angularAxis->setLabelFormat("%d");
    addAxis(angularAxis, QPolarChart::PolarOrientationAngular);

    radialAxis = new QValueAxis();
    radialAxis->setGridLinePen(QPen(QColor("#4e5363"), 1));
    radialAxis->setTickCount(20);
    radialAxis->setRange(0.0, 1.0e-10);
    radialAxis->setLabelsVisible(false);
    addAxis(radialAxis, QPolarChart::PolarOrientationRadial);

    connect(radialAxis, &QValueAxis::rangeChanged, [this]() {
        update(plotArea());
    });
}

void ChannelsPolarChart::clearSeriesViews() {
    for (auto seriesEntry: series()) {
        auto areaSeries = (QAreaSeries *)seriesEntry;
        delete areaSeries->upperSeries();
        areaSeries->setUpperSeries(nullptr);
    }
}

void ChannelsPolarChart::addSeriesView(SeriesView *seriesView) {
    addSeries(seriesView->areaSeries);
    update(plotArea());
}

void ChannelsPolarChart::redrawSeries(SeriesView *seriesView) {
    (void)seriesView;
    update(plotArea());
}

void ChannelsPolarChart::updateSeries(SeriesView *seriesView, QAreaSeries* oldAreaSeries) {
    removeSeries(oldAreaSeries);
    addSeries(seriesView->areaSeries);
    seriesView->areaSeries->attachAxis(angularAxis);
    seriesView->areaSeries->attachAxis(radialAxis);
    fixRadialMaximum();
    update(plotArea());
}

void ChannelsPolarChart::setRadialMaximum(double value) {
    radialAxis->setMax(value);
}

void ChannelsPolarChart::enableRadialFixing(bool state) {
    fixRadial = state;
    if (fixRadial) {
        fixRadialMaximum();
    }
}

void ChannelsPolarChart::fixRadialMaximum() {
    if (!fixRadial) {
        return;
    }

    double max = 0.0;
    for (auto seriesEntry: series()) {
        if (!seriesEntry->isVisible()) {
            continue;
        }

        auto upperSeries = ((QAreaSeries *)seriesEntry)->upperSeries();
        if (!upperSeries) {
            continue;
        }

        for (const auto &point: upperSeries->points()) {
            const double value = point.y();
            if (value > max) {
                max = value;
            }
        }
    }

    if (max != 0.0) {
        radialAxis->setMax(max);
    }
}
