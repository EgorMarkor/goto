#pragma once

#include <QPolarChart>
#include <QAreaSeries>
#include <QValueAxis>

#include "constants.h"
#include "SeriesView.h"

class ChannelsPolarChart: public QPolarChart {
private:
    QValueAxis *angularAxis = nullptr;
    QValueAxis *radialAxis = nullptr;
    bool fixRadial = true;

public:
    ChannelsPolarChart();

    void clearSeriesViews();

    void addSeriesView(SeriesView *seriesView);
    void redrawSeries(SeriesView *seriesView);
    void updateSeries(SeriesView *seriesView, QAreaSeries* oldAreaSeries);

    void setRadialMaximum(double value);
    void enableRadialFixing(bool state);
    void fixRadialMaximum();
};
