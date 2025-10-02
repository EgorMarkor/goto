#include "SettingsPage.h"

#include "App.h"
#include "Misc/WidgetsFactory.h"

SettingsPage::SettingsPage(QWidget *parent) : QWidget(parent) {
    auto complexSensorNumberWidget = WidgetsFactory::getQComboBox({"6", "7"});
    complexSensorNumberWidget->setCurrentIndex(App::data.userSettings.complexSensorIndex);
    connect(complexSensorNumberWidget, &QComboBox::currentIndexChanged, [](int index) {
        App::data.userSettings.complexSensorIndex = index;
    });

    auto dashboardsSettingsWidget = new QWidget;
    auto dashboardsSettingsWidgetLayout = WidgetsFactory::getQFormLayout(dashboardsSettingsWidget);
    dashboardsSettingsWidgetLayout->addRow("Complex sensor №", complexSensorNumberWidget);

    auto layout = WidgetsFactory::getLayout<QGridLayout>(this, Qt::AlignLeft | Qt::AlignTop, 0, 10);
    layout->addWidget(WidgetsFactory::getHeader("Dashboards", 2, Qt::AlignLeft), 0, 0);
    layout->addWidget(WidgetsFactory::setTileStyle(dashboardsSettingsWidget), 1, 0);
    layout->addItem(new QSpacerItem(0, 0, QSizePolicy::Expanding, QSizePolicy::Expanding), 2, 0);
    layout->setRowStretch(2, 1);
}
