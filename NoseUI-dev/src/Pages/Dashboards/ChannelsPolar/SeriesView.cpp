#include "SeriesView.h"

#include <QLineSeries>

#include "App.h"

static int viewNum = 1;
SeriesView::SeriesView(const QString &seriesName) : name(seriesName.isEmpty() ? "View " + QString::number(viewNum++) : seriesName) {
    referenceValues.fill(0.0);

    areaSeries = new QAreaSeries;
    areaSeries->setName(name);
    areaSeries->setPointsVisible(true);

    static const QColor colors[5] = {{252, 76,  2,   85},
                                     {2,   221, 188, 85},
                                     {45,  177, 252, 85},
                                     {81,  104, 244, 85},
                                     {51,  65,  137, 85}};
    static int currentColor = 0;
    const int colorsCount = sizeof(colors) / sizeof(QColor);
    const auto &color = colors[currentColor];
    currentColor = (currentColor + 1) % colorsCount;
    areaSeries->setPen(QPen(color, 4));
    areaSeries->setBrush(color);
}

QAreaSeries *SeriesView::updateRefDiapason(size_t left, size_t right) {
    if (left == -1 || right == -1) {
        referenceValues.fill(0.0);
    } else {
        referenceValues = App::getMeanChannelsValues(left, right);
    }
    return recalculate();
}

QAreaSeries *SeriesView::recalculate() {
    auto oldSeries = areaSeries;
    if (leftIndex == -1 || rightIndex == -1) {
        delete areaSeries->upperSeries();
        areaSeries->setUpperSeries(nullptr);
        return oldSeries;
    }

    areaSeries = new QAreaSeries;
    areaSeries->setName(name);
    areaSeries->setPointsVisible(true);
    areaSeries->setPen(oldSeries->pen());
    areaSeries->setBrush(oldSeries->brush());
    areaSeries->setVisible(oldSeries->isVisible());

    areaSeries->setUpperSeries(new QLineSeries);
    channelsValues = App::getMeanChannelsValues(leftIndex, rightIndex);
    for (int channelIndex = 0; channelIndex < CHANNELS_COUNT; channelIndex++) {
        const float rawValue = channelsValues[channelIndex];
        const float refValue = referenceValues[channelIndex] == 0.0 ? rawValue : referenceValues[channelIndex];
        const float diffValue = std::fabs(rawValue - refValue);
        const float relValue = diffValue / refValue;
        switch (mode) {
            case Diff:
                plotChannelsValues[channelIndex] = diffValue;
                break;

            case Rel:
                plotChannelsValues[channelIndex] = relValue;
                break;

            case Raw:
                plotChannelsValues[channelIndex] = rawValue;
                break;
        }

        areaSeries->upperSeries()->append(channelIndex + 1, plotChannelsValues[channelIndex]);
    }

    return oldSeries;
}
