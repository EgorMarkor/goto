#include "StatusDashboard.h"

#include <QDate>

#include "App.h"
#include "Misc/Tools.h"
#include "Misc/WidgetsFactory.h"
#include "Widgets/LedWidget.h"
#include "Widgets/ProgressIndicator.h"

StatusDashboard::StatusDashboard(QWidget *parent) : CustomWidget(parent) {
    auto dateHeaderWidget = new QLabel(QDate::currentDate().toString("ddd dd MMM yyyy").toUpper());
    dateHeaderWidget->setObjectName("StatusDashboardLabel");

    auto currentGasLabel = new QLabel("Current odor");
    currentGasLabel->setObjectName("StatusDashboardLabel");
    auto currentGasWidget = WidgetsFactory::getBigLabel();
    currentGasWidget->setAlignment(Qt::AlignCenter);
    currentGasWidget->setText("---");

    auto accuracyLabel = new QLabel("Accuracy");
    accuracyLabel->setObjectName("StatusDashboardLabel");
    auto accuracyWidget = WidgetsFactory::getBigLabel();
    accuracyWidget->setAlignment(Qt::AlignCenter);
    accuracyWidget->setText("N/A");

    auto temperatureIcon = loadIcon(":/resources/temperature_icon.png", 50, 90, "#5168f4");

    auto humidityIcon = loadIcon(":/resources/humidity_icon.png", 50, 90, "#5168f4");

    auto temperatureWidget = new QLabel;
    temperatureWidget->setObjectName("StatusDashboardMeasureLabel");
    temperatureWidget->setFixedWidth(120);
    temperatureWidget->setAlignment(Qt::AlignCenter);
    temperatureWidget->setText("---");

    auto humidityWidget = new QLabel;
    humidityWidget->setObjectName("StatusDashboardMeasureLabel");
    humidityWidget->setFixedWidth(120);
    humidityWidget->setAlignment(Qt::AlignCenter);
    humidityWidget->setText("---");

    connect(&App::notifier, &Notifier::timerTicked, [temperatureWidget, humidityWidget]() {
        const auto &measureOutput = App::boardData.measureOutput;
        const auto sensorIndex = App::data.userSettings.complexSensorIndex;
        if (measureOutput.complexSensors[sensorIndex].temperature == 0xFFFF) {
            temperatureWidget->setText("---");
            humidityWidget->setText("---");
        } else {
            temperatureWidget->setText(QString::number((float)measureOutput.complexSensors[sensorIndex].temperature / 100) + "°C");
            humidityWidget->setText(QString::number((float)measureOutput.complexSensors[sensorIndex].humidity / 100) + '%');
        }
    });

    connect(&App::notifier, &Notifier::lastRecognizedRow, [accuracyWidget, currentGasWidget](const QStringList &recognizedRow) {
        constexpr int gasNameIndex = 3;
        constexpr int airProbabilityIndex = 4;

        const auto &gasName = recognizedRow.value(gasNameIndex);
        currentGasWidget->setText(gasName);

        const auto gasCount = recognizedRow.size() - airProbabilityIndex - 1;
        if (gasCount <= 0) {
            accuracyWidget->setText("N/A");
            return;
        }

        double accuracy;
        if (gasName == "Air") {
            accuracy = recognizedRow.value(airProbabilityIndex).toDouble();
        } else {
            const double perfectlyUnknownValue = 1.0 / static_cast<double>(gasCount);

            double maxProbability = 0.0;
            for (int i = airProbabilityIndex + 1; i < recognizedRow.size(); ++i) {
                if (const auto probability = recognizedRow[i].toDouble(); probability > maxProbability) {
                    maxProbability = probability;
                }
            }

            if (gasName == "Unknown") {
                const auto threshold = App::data.aiModuleInfo.correctedUnknownThreshold <= perfectlyUnknownValue ? perfectlyUnknownValue : App::data.aiModuleInfo.correctedUnknownThreshold;
                accuracy = 0.5 + (threshold - maxProbability) * 0.5 / (threshold - perfectlyUnknownValue);
            } else {
                accuracy = 0.5 + (maxProbability - perfectlyUnknownValue) * 0.5 / (1.0 - perfectlyUnknownValue);
            }
        }

        accuracyWidget->setText(QString::number(accuracy * 100, 'f', 2) + " %");
    });

    auto connectionLabel = new QLabel("Connection");
    connectionLabel->setObjectName("StatusDashboardLabel");
    auto connectionLedWidget = new LedWidget;
    connectionLedWidget->setFixedWidth(30);
    connectionLedWidget->setFixedHeight(30);

    auto progressIndicatorLabel = new QLabel("Running");
    progressIndicatorLabel->setObjectName("StatusDashboardLabel");
    auto progressIndicatorWidget = new ProgressIndicator;
    progressIndicatorWidget->setFixedWidth(80);
    progressIndicatorWidget->setFixedHeight(80);
    progressIndicatorWidget->setColor("#5168f4");
    progressIndicatorWidget->setDisplayedWhenStopped(true);

    auto gasPartWidget = new QWidget;
    auto gasPartWidgetLayout = WidgetsFactory::getQFormLayout(gasPartWidget, Qt::AlignCenter, 10, 10);
    gasPartWidgetLayout->setFormAlignment(Qt::AlignVCenter);
    gasPartWidgetLayout->addRow(currentGasLabel, currentGasWidget);
    gasPartWidgetLayout->addRow(accuracyLabel, accuracyWidget);

    auto layout = WidgetsFactory::getLayout<QGridLayout>(this, Qt::AlignCenter, 10, 20);
    layout->setContentsMargins(100, 20, 100, 10);
    layout->addWidget(dateHeaderWidget, 0, 0, 1, 2, Qt::AlignCenter);
    layout->addWidget(new QWidget, 1, 0, 1, 2);
    layout->addWidget(WidgetsFactory::mergeWidgets<QHBoxLayout>({currentGasLabel, WidgetsFactory::getSpacerWidget(200), currentGasWidget}, Qt::AlignVCenter | Qt::AlignRight, 0), 2, 0, 1, 2, Qt::AlignVCenter | Qt::AlignRight);
    layout->addWidget(WidgetsFactory::mergeWidgets<QHBoxLayout>({accuracyLabel, WidgetsFactory::getSpacerWidget(200), accuracyWidget}, Qt::AlignVCenter | Qt::AlignRight, 0), 3, 0, 1, 2, Qt::AlignVCenter | Qt::AlignRight);
    layout->addWidget(new QWidget, 4, 0, 1, 2);
    layout->addWidget(WidgetsFactory::mergeWidgets<QHBoxLayout>({
        WidgetsFactory::mergeWidgets<QVBoxLayout>({temperatureIcon, WidgetsFactory::getSpacerWidget(1, 20), temperatureWidget}, Qt::AlignCenter, 0, true),
        WidgetsFactory::getSpacerWidget(100),
        WidgetsFactory::mergeWidgets<QVBoxLayout>({humidityIcon, WidgetsFactory::getSpacerWidget(1, 20), humidityWidget}, Qt::AlignCenter, 0, true),
        WidgetsFactory::getSpacerWidget(100)
    }, Qt::AlignCenter, 0), 5, 0, 1, 2, Qt::AlignVCenter | Qt::AlignRight);
    layout->addWidget(new QWidget, 6, 0, 1, 2);
    layout->addWidget(WidgetsFactory::mergeWidgets<QHBoxLayout>({connectionLabel, WidgetsFactory::getSpacerWidget(30), connectionLedWidget}), 7, 0, Qt::AlignCenter);
    layout->addWidget(WidgetsFactory::mergeWidgets<QHBoxLayout>({progressIndicatorLabel, WidgetsFactory::getSpacerWidget(30), progressIndicatorWidget}), 7, 1, Qt::AlignCenter);
    layout->setRowStretch(1, 10);
    layout->setRowStretch(4, 30);
    layout->setRowStretch(6, 30);

    connect(&App::notifier, &Notifier::connected, [connectionLedWidget]() {
        connectionLedWidget->setLight(true);
    });
    connect(&App::notifier, &Notifier::disconnected, [currentGasWidget, temperatureWidget, humidityWidget, connectionLedWidget]() {
        currentGasWidget->setText("---");
        temperatureWidget->setText("---");
        humidityWidget->setText("---");
        connectionLedWidget->setLight(false);
    });
    connect(&App::notifier, &Notifier::measureStarted, [progressIndicatorWidget]() {
        progressIndicatorWidget->startAnimation();
    });
    connect(&App::notifier, &Notifier::measureStopped, [progressIndicatorWidget]() {
        progressIndicatorWidget->stopAnimation();
    });
    connect(&App::notifier, &Notifier::tableCleared, [currentGasWidget, accuracyWidget]() {
        currentGasWidget->setText("---");
        accuracyWidget->setText("N/A");
    });
}
