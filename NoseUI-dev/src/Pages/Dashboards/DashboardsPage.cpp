#include "DashboardsPage.h"

#include "Misc/WidgetsFactory.h"
#include "Status/StatusDashboard.h"
#include "ChannelsPolar/ChannelsPolarDashboard.h"
#include "ChannelsLine/ChannelsLineDashboard.h"
#include "RecognitionPlots/RecognitionPlotsDashboard.h"

DashboardsPage::DashboardsPage(QWidget *parent): QWidget(parent) {
    auto dashboardListHeader = WidgetsFactory::getHeader("Dashboards", 1);

    dashboardListWidget = new QListWidget;
    dashboardListWidget->setObjectName("MenuList");
    dashboardListWidget->setFocusPolicy(Qt::NoFocus);
    dashboardListWidget->addItem("Status");
    dashboardListWidget->addItem("Polar");
    dashboardListWidget->addItem("2D");
    dashboardListWidget->addItem("LDA Plots");

    dashboardsWidget = new QStackedWidget;
    dashboardsWidget->addWidget(new StatusDashboard);
    dashboardsWidget->addWidget(new ChannelsPolarDashboard);
    dashboardsWidget->addWidget(new ChannelsLineDashboard);
    dashboardsWidget->addWidget(new RecognitionPlotsDashboard);
    connect(dashboardListWidget, &QListWidget::currentRowChanged, [this](int pageIndex) {
        dashboardsWidget->setCurrentIndex(pageIndex);
    });

    auto layout = WidgetsFactory::getLayout<QGridLayout>(this, Qt::AlignLeft | Qt::AlignTop, 0, 10);
    layout->addWidget(dashboardListHeader, 0, 0);
    layout->addWidget(new QWidget, 0, 1);
    layout->addWidget(dashboardListWidget, 1, 0, 2, 1);
    layout->addWidget(dashboardsWidget, 1, 1);

    dashboardListWidget->setCurrentRow(0);
}
