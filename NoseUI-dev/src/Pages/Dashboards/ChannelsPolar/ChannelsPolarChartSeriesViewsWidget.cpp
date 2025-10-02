#include "ChannelsPolarChartSeriesViewsWidget.h"

#include <QColorDialog>

#include "Misc/WidgetsFactory.h"

ChannelsPolarChartSeriesViewsWidget::ChannelsPolarChartSeriesViewsWidget(QWidget *parent) : CustomWidget(parent) {
    auto addSeriesViewButton = WidgetsFactory::getQPushButton("Add series view");
    connect(addSeriesViewButton, &QPushButton::released,  [this]() {
        addSeriesView();
    });

    layout = WidgetsFactory::getLayout<QVBoxLayout>(this);
    layout->addWidget(addSeriesViewButton, 0);
}

void ChannelsPolarChartSeriesViewsWidget::addDefaultSeriesViews() {
    lastSeriesViewWidget = addSeriesView("Last");
    lastSeriesViewWidget->switchToDefaultView();
    preLastSeriesViewWidget = addSeriesView("Pre last");
    preLastSeriesViewWidget->switchToDefaultView();
}

void ChannelsPolarChartSeriesViewsWidget::updateDefaultSeriesViews(int rowsCount) {
    if (rowsCount > 0) {
        lastSeriesViewWidget->seriesLeftIndexWidget->setValue(rowsCount - 1);
        if (rowsCount > 1) {
            preLastSeriesViewWidget->seriesLeftIndexWidget->setValue(rowsCount - 2);
        }
    }
}

SeriesViewWidget *ChannelsPolarChartSeriesViewsWidget::addSeriesView(const QString &name) {
    auto seriesViewWidget = new SeriesViewWidget(name);
    const auto newRowIndex = layout->count() - 1;
    layout->insertWidget(newRowIndex, WidgetsFactory::setTileStyle(seriesViewWidget));

    connect(seriesViewWidget->deleteButton, &QPushButton::released, [this, seriesViewWidget]() {
        layout->removeWidget(seriesViewWidget);
        emit seriesViewDeleted(&seriesViewWidget->seriesView);
        delete seriesViewWidget->seriesView.areaSeries;
        delete seriesViewWidget;
    });

    connect(seriesViewWidget, &SeriesViewWidget::seriesViewChangedName, this, &ChannelsPolarChartSeriesViewsWidget::seriesViewChangedName);
    connect(seriesViewWidget, &SeriesViewWidget::seriesViewChanged, this, &ChannelsPolarChartSeriesViewsWidget::seriesViewChanged);
    connect(seriesViewWidget, &SeriesViewWidget::seriesViewRecalculated, this, &ChannelsPolarChartSeriesViewsWidget::seriesViewRecalculated);

    emit seriesViewCreated(&seriesViewWidget->seriesView);

    return seriesViewWidget;
}

void ChannelsPolarChartSeriesViewsWidget::setViewMode(SeriesView::ViewMode viewMode) {
    for (int i = 0; i < layout->count() - 1; i++) {
        auto seriesViewWidget = (SeriesViewWidget *)layout->itemAt(i)->widget();
        seriesViewWidget->setViewMode(viewMode);
    }
}

void ChannelsPolarChartSeriesViewsWidget::updateTableRowsRanges(int maxRow) {
    for (int i = 0; i < layout->count() - 1; i++) {
        auto rowWidget = layout->itemAt(i)->widget();
        for (auto spinBox: rowWidget->findChildren<QSpinBox *>()) {
            spinBox->setMaximum(maxRow);
        }
    }
}
