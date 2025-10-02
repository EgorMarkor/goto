#pragma once

#include <QString>
#include <QAreaSeries>

#include "constants.h"

struct SeriesView {
    QString name;
    size_t leftIndex = -1;
    size_t rightIndex = -1;
    std::array<float, CHANNELS_COUNT> referenceValues = {};
    std::array<float, CHANNELS_COUNT> channelsValues = {};
    std::array<float, CHANNELS_COUNT> plotChannelsValues = {};
    enum ViewMode {
        Rel,
        Diff,
        Raw
    } mode = Rel;
    QAreaSeries *areaSeries = nullptr;

    explicit SeriesView(const QString &seriesName);

    QAreaSeries *updateRefDiapason(size_t left, size_t right);
    QAreaSeries *recalculate();
};