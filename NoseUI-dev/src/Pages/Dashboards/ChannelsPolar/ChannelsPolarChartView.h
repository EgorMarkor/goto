#pragma once

#include <QChartView>

class ChannelsPolarChartView : public QChartView {
    bool zoomEnabled = false;

public:
    explicit ChannelsPolarChartView(QChart *chart);

    void enableZoom(bool isEnable);

protected:
    void wheelEvent(QWheelEvent *event) override;
};