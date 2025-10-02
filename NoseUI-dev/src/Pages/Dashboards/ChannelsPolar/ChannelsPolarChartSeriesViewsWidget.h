#pragma once

#include <QVBoxLayout>
#include <QPushButton>

#include "SeriesViewWidget.h"
#include "Widgets/CustomWidget.h"

class ChannelsPolarChartSeriesViewsWidget : public CustomWidget {
Q_OBJECT

    QVBoxLayout *layout = nullptr;
    SeriesViewWidget *lastSeriesViewWidget = nullptr;
    SeriesViewWidget *preLastSeriesViewWidget = nullptr;

    SeriesViewWidget *addSeriesView(const QString &name = "");

public:
    explicit ChannelsPolarChartSeriesViewsWidget(QWidget *parent = nullptr);

    void addDefaultSeriesViews();
    void updateDefaultSeriesViews(int rowsCount);

    void setViewMode(SeriesView::ViewMode newViewMode);
    void updateTableRowsRanges(int maxRow);

signals:
    void seriesViewCreated(SeriesView *seriesView);
    void seriesViewDeleted(SeriesView *seriesView);
    void seriesViewChangedName(SeriesView *seriesView);
    void seriesViewChanged(SeriesView *seriesView);
    void seriesViewRecalculated(SeriesView *seriesView, QAreaSeries* oldAreaSeries);
};