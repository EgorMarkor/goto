#include "ChannelsLineDashboard.h"

#include <QLineSeries>
#include <QValueAxis>
#include <QChartView>

#include "App.h"
#include "Misc/WidgetsFactory.h"
#include "Widgets/ChannelsMaskWidget.h"

ChannelsLineDashboard::ChannelsLineDashboard(QWidget *parent) : CustomWidget(parent) {
    lineChart = new QChart;
    lineChart->setMargins({0, 0, 0, 0});
    lineChart->setBackgroundRoundness(0);
    lineChart->setBackgroundVisible(false);
    lineChart->legend()->setLabelBrush(QBrush("#98a1b7"));

    QStringList lineColors = {
            "#5168f4", "#bdc6cc", "#98a1b7", "#d0d9f6", "#f4c542", "#ff6b6b", "#32a852", "#ff8c42"
    };
    for (int channel = 0; channel < CHANNELS_COUNT; ++channel) {
        auto series = new QLineSeries(lineChart);
        series->setName(QString("Channel %1").arg(channel + 1));
        series->setColor(lineColors[channel % lineColors.size()]);
        seriesList.push_back(series);
        lineChart->addSeries(series);
    }

    lineChart->createDefaultAxes();
    auto axisX = qobject_cast<QValueAxis *>(lineChart->axes(Qt::Horizontal).first());
    axisX->setTitleText("Measurement Index");
    axisX->setLabelFormat("%d");
    axisX->setTickInterval(1);
    axisX->setMinorTickCount(0);
    axisX->setGridLinePen(QPen(QColor("#4e5363"), 1));
    axisX->setLabelsBrush(QBrush("#98a1b7"));
    axisX->setTitleBrush(QBrush("#98a1b7"));

    auto axisY = qobject_cast<QValueAxis *>(lineChart->axes(Qt::Vertical).first());
    axisY->setTitleText("Resistance");
    axisY->setLabelFormat("%.2f  ");
    axisY->setGridLinePen(QPen(QColor("#4e5363"), 1));
    axisY->setLabelsBrush(QBrush("#98a1b7"));
    axisY->setTitleBrush(QBrush("#98a1b7"));

    auto lineChartView = new QChartView(lineChart);
    lineChartView->setRenderHint(QPainter::Antialiasing);
    lineChartView->setRubberBand(QChartView::RectangleRubberBand);
    lineChartView->setInteractive(true);
//    lineChartView->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOn);
    lineChartView->setBackgroundBrush(QBrush("#293239"));

    auto channelsWidget = new ChannelsMaskWidget(CHANNELS_COUNT);
    channelsWidget->setMask(0x0000003fffffffff);
    connect(channelsWidget, &ChannelsMaskWidget::sectorReleased, [this](int index, bool state) {
        seriesList[index]->setVisible(state);
        fixYAxis();
    });

    connect(channelsWidget, &ChannelsMaskWidget::centerButtonReleased, [this, channelsWidget]() {
        bool isAnyChannelEnabled = false;
        for (auto series: seriesList) {
            if (series->isVisible()) {
                isAnyChannelEnabled = true;
                break;
            }
        }

        for (auto series: seriesList) {
            series->setVisible(!isAnyChannelEnabled);
        }

        channelsWidget->setMask(isAnyChannelEnabled ? 0 : 0x0000003fffffffff);

        fixYAxis();
    });

    auto resetZoomButton = new QPushButton("Reset Zoom");
    connect(resetZoomButton, &QPushButton::clicked, this, [lineChartView]() {
        lineChartView->chart()->zoomReset();
    });

    auto layout = WidgetsFactory::getLayout<QGridLayout>(this, Qt::AlignCenter, 0, 10);
    layout->addWidget(WidgetsFactory::getHeader("Chart", 2), 0, 0);
    layout->addWidget(WidgetsFactory::wrapWithTile(lineChartView, 10), 1, 0);
    layout->addWidget(WidgetsFactory::getHeader("Tools", 2), 0, 1);
    layout->addWidget(WidgetsFactory::mergeWidgets<QVBoxLayout>({WidgetsFactory::getHeader("Channels visibility", 2),
                                                                 WidgetsFactory::wrapWithTile(channelsWidget, 10),
                                                                 WidgetsFactory::getHeader("Other options", 2),
                                                                 resetZoomButton,
                                                                 nullptr}), 1, 1);
    layout->setColumnStretch(0, 8);
    layout->setColumnStretch(1, 2);

    connect(&App::notifier, &Notifier::tableCleared, [this]() {
        for (auto series: seriesList) {
            series->clear();
        }

        auto axisX = qobject_cast<QValueAxis *>(lineChart->axes(Qt::Horizontal).first());
        axisX->setRange(0, 0);
        auto axisY = qobject_cast<QValueAxis *>(lineChart->axes(Qt::Vertical).first());
        axisY->setRange(0.0, 1.0);
    });
    connect(&App::notifier, &Notifier::tableLoaded, this, &ChannelsLineDashboard::updateChartData);
    connect(&App::notifier, &Notifier::tableUpdated, this, &ChannelsLineDashboard::updateChartData);
    connect(&App::notifier, &Notifier::tableRowFinished, this, &ChannelsLineDashboard::appendChartData);
}

void ChannelsLineDashboard::updateChartData() {
    for (size_t channelIndex = 0; channelIndex < CHANNELS_COUNT; ++channelIndex) {
        const auto &series = seriesList[channelIndex];
        series->clear();
        for (size_t rowIndex = 0; rowIndex < App::tableData.size(); ++rowIndex) {
            series->append(rowIndex, App::tableData[rowIndex].channelsValues[channelIndex]);
        }
    }

    auto axisX = qobject_cast<QValueAxis *>(lineChart->axes(Qt::Horizontal).first());
    axisX->setRange(0, App::tableData.size());

    fixYAxis();
}

void ChannelsLineDashboard::appendChartData() {
    if (App::tableData.empty()) {
        return;
    }

    const size_t newRowIndex = App::tableData.size() - 2;

    for (size_t channelIndex = 0; channelIndex < CHANNELS_COUNT; ++channelIndex) {
        seriesList[channelIndex]->append(newRowIndex, App::tableData[newRowIndex].channelsValues[channelIndex]);
    }

    auto axisX = qobject_cast<QValueAxis *>(lineChart->axes(Qt::Horizontal).first());
    axisX->setRange(0, newRowIndex);

    float newMinY = std::numeric_limits<float>::max();
    float newMaxY = std::numeric_limits<float>::lowest();
    for (int channelIndex = 0; channelIndex < CHANNELS_COUNT; channelIndex++) {
        const float value = App::tableData[newRowIndex].channelsValues[channelIndex];
        if (seriesList[channelIndex]->isVisible()) {
            newMinY = std::min(newMinY, value);
            newMaxY = std::max(newMaxY, value);
        }
    }

    auto axisY = qobject_cast<QValueAxis *>(lineChart->axes(Qt::Vertical).first());
    if (newMinY < axisY->min() || newMaxY > axisY->max()) {
        qreal updatedMinY = std::min<qreal>(newMinY, axisY->min());
        qreal updatedMaxY = std::max<qreal>(newMaxY, axisY->max());
        axisY->setRange(updatedMinY, updatedMaxY);
    }
}

void ChannelsLineDashboard::fixYAxis() {
    float minY = std::numeric_limits<float>::max();
    float maxY = std::numeric_limits<float>::lowest();
    for (const auto &tableRow: App::tableData) {
        for (int channelIndex = 0; channelIndex < CHANNELS_COUNT; channelIndex++) {
            const float value = tableRow.channelsValues[channelIndex];
            if (seriesList[channelIndex]->isVisible()) {
                minY = std::min(minY, value);
                maxY = std::max(maxY, value);
            }
        }
    }

    if (minY < maxY) {
        auto axisY = qobject_cast<QValueAxis *>(lineChart->axes(Qt::Vertical).first());
        axisY->setRange(minY, maxY);
    }
}
