#include "BoardPage.h"

#include <QSerialPortInfo>

#include "App.h"
#include "Misc/WidgetsFactory.h"
#include "Widgets/LedWidget.h"

QWidget *BoardPage::createConnectWidget() {
    auto controllerLabel = new QLabel("Controller: ");

    auto controllerWidget = WidgetsFactory::getQComboBox({"LibModbus (LAN, Wi-Fi)", "QtModbus (LAN only)"});

    auto portsLabel = new QLabel("Port: ");

    auto portsWidget = WidgetsFactory::getQComboBox();
    for (const auto &port: QSerialPortInfo::availablePorts()) {
        portsWidget->addItem(port.portName());
    }

    auto refreshPortsButton = WidgetsFactory::getQPushButton();
    refreshPortsButton->setIcon(style()->standardIcon(QStyle::StandardPixmap::SP_BrowserReload));

    auto connectButton = WidgetsFactory::getQPushButton("Connect");

    auto baudRateLabel = new QLabel("Baud rate: ");

    auto baudRateWidget = WidgetsFactory::getQComboBox();
    for (const auto baudRate: QSerialPortInfo::standardBaudRates()) {
        baudRateWidget->addItem(QString::number(baudRate));
    }
    baudRateWidget->setCurrentText("57600");

    auto timeoutLabel = new QLabel("Timeout: ");

    auto timeoutWidget = WidgetsFactory::getQSpinBox();
    timeoutWidget->setMinimum(0);
    timeoutWidget->setMaximum(10000);
    timeoutWidget->setValue(600);

    auto connectLedWidget = new LedWidget;

    connect(refreshPortsButton, &QPushButton::released, [portsWidget]() {
        portsWidget->clear();
        for (const auto &port: QSerialPortInfo::availablePorts()) {
            portsWidget->addItem(port.portName());
        }
    });

    connect(connectButton, &QPushButton::released, [this, connectButton, controllerLabel, controllerWidget, portsLabel, portsWidget, refreshPortsButton,
                                                    baudRateLabel, baudRateWidget, timeoutLabel, timeoutWidget, connectLedWidget]() {
        auto disconnectFunction = [controllerLabel, controllerWidget, portsLabel, portsWidget, refreshPortsButton, baudRateLabel, baudRateWidget, timeoutLabel, timeoutWidget, connectButton, connectLedWidget]() {
            App::boardController->disconnectPort();
            controllerLabel->show();
            controllerWidget->show();
            portsLabel->show();
            portsWidget->show();
            refreshPortsButton->show();
            baudRateLabel->show();
            baudRateWidget->show();
            timeoutLabel->show();
            timeoutWidget->show();
            connectButton->setText("Connect");
            connectLedWidget->setLight(false);

            App::logWidget->addMessage("Board connect", "Disconnected");

            emit App::notifier.disconnected();
        };

        if (connectButton->text() == "Connect") {
            App::switchController(static_cast<App::ControllerType>(controllerWidget->currentIndex()));
            if (App::boardController->connectPort(portsWidget->currentText(), baudRateWidget->currentText().toInt(), timeoutWidget->value())) {
                controllerLabel->hide();
                controllerWidget->hide();
                portsLabel->hide();
                portsWidget->hide();
                refreshPortsButton->hide();
                baudRateLabel->hide();
                baudRateWidget->hide();
                timeoutLabel->hide();
                timeoutWidget->hide();
                connectButton->setText("Disconnect");
                connectLedWidget->setLight(true);

                App::processReadRequests("Handshake", {MessageType::MEASURE_OUTPUT,
                                                       MessageType::OLD_MEASURE_OUTPUT,
                                                       MessageType::OLD_MEASURE_INPUT,
                                                       MessageType::MEASURE_INPUT,
                                                       MessageType::COMMANDS}, [this]() {
                    const uint64_t rMaskCopy = App::boardData.rMask;
                    encodeData(&App::boardData.rMask, &rMaskCopy, sizeof(App::boardData.rMask)); //TODO: TEMP FIX

                    const float calibrationCopy[5] = {};
                    memcpy((void *)calibrationCopy, &App::boardData.measureInput.calibration1K, sizeof(float) * 5);
                    encodeData(&App::boardData.measureInput.calibration1K, &calibrationCopy, sizeof(float) * 5); //TODO: TEMP FIX

                    chipInfoWidget->updateWidgets();
                    measureInputWidget->updateWidgets();
                    chipOldInfoWidget->updateWidgets();
                    chipChannelsMaskWidget->updateWidgets();

                    emit App::notifier.connected();
                    if (App::boardData.commands.start) {
                        emit App::notifier.measureStarted();
                    }

                    App::logWidget->addMessage("Board connect", "Stage finished");
                }, [disconnectFunction]() {
                    disconnectFunction();
                });
            }
        } else {
            disconnectFunction();
        }
    });

    connect(&App::notifier, &Notifier::timerTicked, [this]() {
        chipInfoWidget->updateWidgets();
        chipOldInfoWidget->updateWidgets();
    });

    return WidgetsFactory::mergeWidgets<QHBoxLayout>({controllerLabel, controllerWidget, portsLabel, portsWidget, refreshPortsButton, baudRateLabel, baudRateWidget, timeoutLabel, timeoutWidget, connectButton, connectLedWidget});
}

ChipInfoWidget::ChipInfoWidget(QWidget *parent) : QWidget(parent) {
    heartbeatWidget = WidgetsFactory::getDataLabel();
    resistanceWidget = WidgetsFactory::getDataLabel();
    temperatureWidget = WidgetsFactory::getDataLabel();
    boardTemperatureWidget = WidgetsFactory::getDataLabel();
    for (auto &sensorsWidget: sensorsWidgets) {
        sensorsWidget = WidgetsFactory::getDataLabel();
    }
    for (auto &complexSensorsWidget: complexSensorsWidgets) {
        complexSensorsWidget = WidgetsFactory::getDataLabel();
    }

    auto layout = WidgetsFactory::getQFormLayout(this);
    layout->addRow(WidgetsFactory::getHeader("Main data", 3, Qt::AlignLeft));
    layout->addRow("Heartbeat", heartbeatWidget);
    layout->addRow("Resistance R1 / R2 [Ω]", resistanceWidget);
    layout->addRow("Temperature T1 / T2 [°C]", temperatureWidget);
    layout->addRow("Board T0 [°C]", boardTemperatureWidget);
    layout->addRow(WidgetsFactory::getHeader("Sensors data", 3, Qt::AlignLeft));
    for (int i = 0; i < SENSORS_COUNT; i++) {
        layout->addRow(QString("%1. T [°C] / RH [%]").arg(i + 1), sensorsWidgets[i]);
    }
    layout->addRow(WidgetsFactory::getHeader("Complex sensors data", 3, Qt::AlignLeft));
    for (int i = 0; i < COMPLEX_SENSORS_COUNT; i++) {
        layout->addRow(QString("%1. T [°C] / RH [%] / P [kPa]").arg(SENSORS_COUNT + i + 1), complexSensorsWidgets[i]);
    }
}

void ChipInfoWidget::updateWidgets() {
    const auto &measureOutput = App::boardData.measureOutput;
    heartbeatWidget->setText(QString::number(measureOutput.heartbeat));
    resistanceWidget->setText(QString("%1 / %2").arg((float)measureOutput.r1 / 10).arg((float)measureOutput.r2 / 10));
    temperatureWidget->setText(QString("%1 / %2").arg((float)measureOutput.t1 / 10).arg((float)measureOutput.t2 / 10));
    boardTemperatureWidget->setText(QString::number((float)measureOutput.t0 / 10));
    for (int i = 0; i < SENSORS_COUNT; i++) {
        auto &sensor = measureOutput.sensors[i];
        if (sensor.temperature == 0xFFFF) {
            sensorsWidgets[i]->setText("no sensor");
        } else {
            sensorsWidgets[i]->setText(QString::number((float)sensor.temperature / 10) +
                                       " / " +
                                       (sensor.humidity == 0 ? "---" : QString::number((float)sensor.humidity / 10)));
        }
    }
    for (int i = 0; i < COMPLEX_SENSORS_COUNT; i++) {
        if (measureOutput.complexSensors[i].temperature == 0xFFFF) {
            complexSensorsWidgets[i]->setText("no sensor");
        } else {
            complexSensorsWidgets[i]->setText(QString("%1 / %2 / %3").
                    arg((float)measureOutput.complexSensors[i].temperature / 100).
                    arg((float)measureOutput.complexSensors[i].humidity / 100).
                    arg(((float)measureOutput.complexSensors[i].pressure + 50000) / 1000));
        }
    }
}

ChipOldInfoWidget::ChipOldInfoWidget(QWidget *parent) : QWidget(parent) {
    measureNumber = WidgetsFactory::getDataLabel();
    measureTime = WidgetsFactory::getDataLabel();
    temperatureWidget = WidgetsFactory::getDataLabel();
    resistanceWidget = WidgetsFactory::getDataLabel();
    referenceVoltageWidget = WidgetsFactory::getDataLabel();
    channelNumberWidget = WidgetsFactory::getDataLabel();

    auto layout = WidgetsFactory::getQFormLayout(this);
    layout->addRow(WidgetsFactory::getHeader("Old measure data", 3, Qt::AlignLeft));
    layout->addRow("Measure number", measureNumber);
    layout->addRow("Measure time [s]", measureTime);
    layout->addRow("Temperature T1 / T2 [°C]", temperatureWidget);
    layout->addRow("Resistance R1 / R2 [Ω]", resistanceWidget);
    layout->addRow("Reference voltage [V]", referenceVoltageWidget);
    layout->addRow("Channel number", channelNumberWidget);
}

void ChipOldInfoWidget::updateWidgets() {
    const auto &measOutputParameters = App::boardData.measOutputParameters;
    measureNumber->setText(QString::number(measOutputParameters.calculationNumber));
    measureTime->setText(QString::number((float)measOutputParameters.time / 100));
    temperatureWidget->setText(QString("%1 / %2").arg((float)measOutputParameters.t1 / 100).arg((float)measOutputParameters.t2 / 100));
    resistanceWidget->setText(QString("%1 / %2").arg((float)measOutputParameters.rh1 / 100).arg((float)measOutputParameters.rh2 / 100));
    referenceVoltageWidget->setText(QString::number((float)measOutputParameters.uRef / 1000));
    channelNumberWidget->setText(QString::number(measOutputParameters.channelNum));
}

MeasureInputWidget::MeasureInputWidget(QWidget *parent) : QWidget(parent) {
    temperatureWidget = WidgetsFactory::getQLineEdit();
    r1Widget = WidgetsFactory::getQLineEdit();
    r2Widget = WidgetsFactory::getQLineEdit();
    // rotationCountWidget = WidgetsFactory::getQLineEdit();
    calibration1KWidget = WidgetsFactory::getQLineEdit();
    calibration10KWidget = WidgetsFactory::getQLineEdit();
    calibration100KWidget = WidgetsFactory::getQLineEdit();
    calibration1MWidget = WidgetsFactory::getQLineEdit();
    calibration10MWidget = WidgetsFactory::getQLineEdit();

    auto sendMeasureInputButton = WidgetsFactory::getQPushButton("Send");
    connect(sendMeasureInputButton, &QPushButton::released, [this]() {
        auto &measureInput = App::boardData.measureInput;
        bool totalOk = true;
        bool ok;
        App::boardData.temperatureParameters.t = temperatureWidget->text().toFloat(&ok);
        totalOk &= ok;
        measureInput.r1 = uint16_t(r1Widget->text().toFloat(&ok) * 10);
        totalOk &= ok;
        measureInput.r2 = uint16_t(r2Widget->text().toFloat(&ok) * 10);
        totalOk &= ok;
        // measureInput.rotationCount = rotationCountWidget->text().toInt(&ok);
        // totalOk &= ok;
        measureInput.calibration1K = calibration1KWidget->text().toFloat(&ok);
        totalOk &= ok;
        measureInput.calibration10K = calibration10KWidget->text().toFloat(&ok);
        totalOk &= ok;
        measureInput.calibration100K = calibration100KWidget->text().toFloat(&ok);
        totalOk &= ok;
        measureInput.calibration1M = calibration1MWidget->text().toFloat(&ok);
        totalOk &= ok;
        measureInput.calibration10M = calibration10MWidget->text().toFloat(&ok);
        totalOk &= ok;
        if (totalOk) {
            App::processWriteRequests("Send measure input", {
                    MessageType::MEASURE_INPUT,
                    MessageType::MEASURE_INPUT_T,
                    MessageType::MEASURE_INPUT_R1,
                    MessageType::MEASURE_INPUT_R2,
                    // MessageType::MEASURE_INPUT_ROTATIONS,
            });
        } else {
            App::logWidget->addMessage("Send measure input", "Wrong data in widgets");
        }
    });

    auto layout = WidgetsFactory::getQFormLayout(this);
    layout->addRow(WidgetsFactory::getHeader("Temperature options", 3, Qt::AlignLeft));
    layout->addRow("t [°C]", temperatureWidget);
    layout->addRow("r1 [Ω]", r1Widget);
    layout->addRow("r2 [Ω]", r2Widget);
    // layout->addRow(WidgetsFactory::getHeader("Other options", 3, Qt::AlignLeft));
    // layout->addRow("Rotation count", rotationCountWidget);
    layout->addRow(WidgetsFactory::getHeader("Calibration", 3, Qt::AlignLeft));
    layout->addRow("1K", calibration1KWidget);
    layout->addRow("10K", calibration10KWidget);
    layout->addRow("100K", calibration100KWidget);
    layout->addRow("1M", calibration1MWidget);
    layout->addRow("10M", calibration10MWidget);
    layout->addRow(sendMeasureInputButton);

    connect(&App::notifier, &Notifier::temperatureChanged, [this]() {
        temperatureWidget->setText(QString::number((float)App::boardData.temperatureParameters.t));
    });
}

void MeasureInputWidget::updateWidgets() {
    temperatureWidget->setText(QString::number((float)App::boardData.temperatureParameters.t));
    const auto &measureInput = App::boardData.measureInput;
    r1Widget->setText(QString::number((float)measureInput.r1 / 10));
    r2Widget->setText(QString::number((float)measureInput.r2 / 10));
    calibration1KWidget->setText(QString::number(measureInput.calibration1K));
    calibration10KWidget->setText(QString::number(measureInput.calibration10K));
    calibration100KWidget->setText(QString::number(measureInput.calibration100K));
    calibration1MWidget->setText(QString::number(measureInput.calibration1M));
    calibration10MWidget->setText(QString::number(measureInput.calibration10M));
}

ChipChannelsMaskWidget::ChipChannelsMaskWidget(QWidget *parent) : QWidget(parent) {
    channelsMaskWidget = new ChannelsMaskWidget(CHANNELS_COUNT);
    connect(channelsMaskWidget, &ChannelsMaskWidget::sectorReleased, [](int index, bool state) {
        if (state) {
            App::boardData.rMask |= (1ULL << index);
        } else {
            App::boardData.rMask &= ~(1ULL << index);
        }
    });

    connect(channelsMaskWidget, &ChannelsMaskWidget::centerButtonReleased, [this]() {
        App::boardData.rMask = App::boardData.rMask > 0xffffffc000000000 ? 0 : 0xffffffffffffffff;
        channelsMaskWidget->setMask(App::boardData.rMask);
    });

    auto sendButton = WidgetsFactory::getQPushButton("Send");
    sendButton->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Preferred);
    connect(sendButton, &QPushButton::released, []() {
        App::processWriteRequest("Send r mask", MessageType::R_MASK);
    });

    auto layout = new QVBoxLayout(this);
    layout->addWidget(WidgetsFactory::getHeader("Channels mask", 3, Qt::AlignLeft));
    layout->addWidget(channelsMaskWidget);
    layout->addWidget(sendButton);
}

void ChipChannelsMaskWidget::updateWidgets() {
    channelsMaskWidget->setMask(App::boardData.rMask);
}

BoardPage::BoardPage(QWidget *parent) : QWidget(parent) {
    auto autoUpdateWidget = new QCheckBox("Auto update");
    connect(autoUpdateWidget, &QCheckBox::stateChanged, [](bool state) {
        App::autoUpdateChipData = state;
    });

    chipInfoWidget = new ChipInfoWidget;
    measureInputWidget = new MeasureInputWidget;
    chipOldInfoWidget = new ChipOldInfoWidget;
    chipChannelsMaskWidget = new ChipChannelsMaskWidget;

    auto layout = WidgetsFactory::getLayout<QGridLayout>(this, Qt::AlignLeft | Qt::AlignTop, 0, 10);
    layout->addWidget(WidgetsFactory::getHeader("Connection", 2, Qt::AlignLeft), 0, 0, 1, 2);
    layout->addWidget(WidgetsFactory::setTileStyle(createConnectWidget()), 1, 0, 1, 2);
    layout->addWidget(WidgetsFactory::getHeader("Chip", 2, Qt::AlignLeft), 2, 0);
    layout->addWidget(autoUpdateWidget, 2, 1, Qt::AlignRight);
    layout->addWidget(WidgetsFactory::setTileStyle(chipInfoWidget), 3, 0);
    layout->addWidget(WidgetsFactory::setTileStyle(measureInputWidget), 3, 1);
    layout->addWidget(WidgetsFactory::setTileStyle(chipOldInfoWidget), 4, 0);
    layout->addWidget(WidgetsFactory::setTileStyle(chipChannelsMaskWidget), 4, 1);
    layout->addItem(new QSpacerItem(0, 0, QSizePolicy::Expanding, QSizePolicy::Expanding), 5, 0, 1, 2);
    layout->setRowStretch(5, 1);
}
