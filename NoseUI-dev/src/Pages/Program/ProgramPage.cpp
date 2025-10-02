#include "ProgramPage.h"

#include "App.h"
#include "Misc/WidgetsFactory.h"

ProgramPage::ProgramPage(QWidget *parent) : QWidget(parent) {
    cycleWidget = WidgetsFactory::getQSpinBox();
    cycleWidget->setRange(1, 999);
    connect(cycleWidget, &QSpinBox::valueChanged, [](int value) {
        App::data.programInfo.cycleCount = value;
    });

    airSamplesWidget = WidgetsFactory::getQSpinBox();
    airSamplesWidget->setRange(1, 999);
    connect(airSamplesWidget, &QSpinBox::valueChanged, [](int value) {
        App::data.programInfo.airSamples = value;
    });

    gasSamplesWidget = WidgetsFactory::getQSpinBox();
    gasSamplesWidget->setRange(1, 999);
    connect(gasSamplesWidget, &QSpinBox::valueChanged, [](int value) {
        App::data.programInfo.gasSamples = value;
    });

    finishAirSamplesWidget = WidgetsFactory::getQSpinBox();
    finishAirSamplesWidget->setRange(1, 999);
    connect(finishAirSamplesWidget, &QSpinBox::valueChanged, [](int value) {
        App::data.programInfo.finishAirSamples = value;
    });

    gasNameWidget = WidgetsFactory::getQLineEdit();
    connect(gasNameWidget, &QLineEdit::textChanged, [](const QString &text) {
        App::data.programInfo.gasLabel = text;
    });

    auto parametersWidget = new QWidget;
    auto parametersWidgetLayout = WidgetsFactory::getQFormLayout(parametersWidget);
    parametersWidgetLayout->addRow("Cycle count", cycleWidget);
    parametersWidgetLayout->addRow("Air samples", airSamplesWidget);
    parametersWidgetLayout->addRow("Gas samples", gasSamplesWidget);
    parametersWidgetLayout->addRow("Finish air samples", finishAirSamplesWidget);
    parametersWidgetLayout->addRow("Gas label", gasNameWidget);

    auto layout = WidgetsFactory::getLayout<QGridLayout>(this, Qt::AlignLeft | Qt::AlignTop, 0, 10);
    layout->addWidget(WidgetsFactory::getHeader("Parameters", 3, Qt::AlignCenter), 0, 0);
    layout->addWidget(WidgetsFactory::setTileStyle(parametersWidget), 1, 0);

    setFromProject();
    connect(&App::notifier, &Notifier::projectOpened, this, &ProgramPage::setFromProject);
}

void ProgramPage::setFromProject() {
    cycleWidget->setValue(App::data.programInfo.cycleCount);
    airSamplesWidget->setValue(App::data.programInfo.airSamples);
    gasSamplesWidget->setValue(App::data.programInfo.gasSamples);
    finishAirSamplesWidget->setValue(App::data.programInfo.finishAirSamples);
    gasNameWidget->setText(App::data.programInfo.gasLabel);
}
