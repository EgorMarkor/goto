#pragma once

#include <QChart>
#include <QLineSeries>

#include "Widgets/CustomWidget.h"

class ChannelsLineDashboard: public CustomWidget {
Q_OBJECT

    QChart *lineChart = nullptr;
    std::vector<QLineSeries*> seriesList;

    void updateChartData();
    void appendChartData();
    void fixYAxis();

public:
    explicit ChannelsLineDashboard(QWidget *parent = nullptr);
};