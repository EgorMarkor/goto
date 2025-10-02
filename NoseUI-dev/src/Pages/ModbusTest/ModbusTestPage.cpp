#include "ModbusTestPage.h"

#include <QSerialPortInfo>

#include "Misc/WidgetsFactory.h"
#include "Widgets/LedWidget.h"

QWidget *ModbusTestPage::createConnectWidget() {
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
    baudRateWidget->setCurrentText("9600");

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
        auto disconnectFunction = [this, controllerLabel, controllerWidget, portsLabel, portsWidget, refreshPortsButton, baudRateLabel, baudRateWidget, timeoutLabel, timeoutWidget, connectButton, connectLedWidget]() {
            boardController->disconnectPort();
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

            App::logWidget->addMessage("Test modbus connect", "Disconnected");
        };

        if (connectButton->text() == "Connect") {
            switchController(static_cast<App::ControllerType>(controllerWidget->currentIndex()));
            if (boardController->connectPort(portsWidget->currentText(), baudRateWidget->currentText().toInt(), timeoutWidget->value())) {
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

                App::logWidget->addMessage("Test modbus connect", "Connected");
            } else {
                disconnectFunction();
            }
        } else {
            disconnectFunction();
        }
    });

    return WidgetsFactory::mergeWidgets<QHBoxLayout>({controllerLabel, controllerWidget, portsLabel, portsWidget, refreshPortsButton, baudRateLabel, baudRateWidget, timeoutLabel, timeoutWidget, connectButton, connectLedWidget});
}

QWidget *ModbusTestPage::createRequestWidget() {
    auto typeLabel = new QLabel("Type: ");
    auto typeWidget = WidgetsFactory::getQComboBox({"Read", "Write"});

    auto registerTypeLabel = new QLabel("Reg type: ");
    auto registerTypeWidget = WidgetsFactory::getQComboBox({"Holding", "Coil"});

    auto startAddressLabel = new QLabel("Start address: ");
    auto startAddressWidget = WidgetsFactory::getQLineEdit("0x0");

    auto countLabel = new QLabel("Count: ");
    auto countWidget = WidgetsFactory::getQSpinBox();
    countWidget->setRange(1, 1000);
    countWidget->setValue(1);

    auto messageLabel = new QLabel("Message: ");
    auto messageWidget = WidgetsFactory::getQLineEdit();

    auto slaveLabel = new QLabel("Slave address: ");
    auto slaveWidget = WidgetsFactory::getQSpinBox();
    slaveWidget->setMinimum(0);
    slaveWidget->setMaximum(10000);
    slaveWidget->setValue(1);

    auto sendButton = WidgetsFactory::getQPushButton("Send");

    connect(sendButton, &QPushButton::released, [this, typeWidget, registerTypeWidget, startAddressWidget, countWidget, slaveWidget, messageWidget]() {
        QModbusDataUnit::RegisterType registerType = registerTypeWidget->currentText() == "Holding" ? QModbusDataUnit::HoldingRegisters : QModbusDataUnit::Coils;
        bool ok = true;
        int startAddress = startAddressWidget->text().toInt(&ok, 16);
        if (!ok) {
            App::logWidget->addMessage("Test modbus request", "Wrong start address value");
            return;
        }

        int count = countWidget->text().toInt(&ok);
        if (!ok) {
            App::logWidget->addMessage("Test modbus request", "Wrong count value");
            return;
        }

        int slaveAddress = slaveWidget->text().toInt(&ok);
        if (!ok) {
            App::logWidget->addMessage("Test modbus request", "Wrong slave address");
            return;
        }
        boardController->setSlaveAddress(slaveAddress);

        if (typeWidget->currentText() == "Read") {
            boardController->readRegisters(registerType, startAddress, count, [=](const QVector<quint16> &vals) {
                QString msg = "Successful read: ";
                for (auto v: vals) {
                    msg += QString("%1 ").arg(v, 4, 16, QLatin1Char('0'));
                }

                App::logWidget->addMessage("Test modbus request", msg);
            }, [=](const QString &error) {
                App::logWidget->addMessage("Test modbus request", "Request failed: " + error);
            });
        } else {
            QString hexString = messageWidget->text().trimmed();

            if (hexString.startsWith("0x", Qt::CaseInsensitive))
                hexString = hexString.mid(2);

            if (hexString.length() % 4 != 0)
                hexString = QString("0").repeated(4 - (hexString.length() % 4)) + hexString;

            int availableRegisters = hexString.length() / 4;
            if (availableRegisters < count) {
                App::logWidget->addMessage("Test modbus request", QString("Not enough data in message for %1 registers").arg(count));
                return;
            }

            QVector<quint16> values;
            for (int i = 0; i < count; ++i) {
                quint16 startIndex = hexString.length() - 4 * (i + 1);
                QString part = hexString.mid(startIndex, 4);

                quint16 val = part.toUShort(&ok, 16);
                if (!ok) {
                    App::logWidget->addMessage("Test modbus request", "Invalid segment in message: " + part);
                    return;
                }
                values.prepend(val);
            }

            boardController->writeRegisters(registerType, startAddress, count, values, [=]() {
                QString msg = "Successful write: ";
                for (auto v: values) {
                    msg += QString("%1 ").arg(v, 4, 16, QLatin1Char('0'));
                }

                App::logWidget->addMessage("Test modbus request", msg);
            }, [=](const QString &error) {
                App::logWidget->addMessage("Test modbus request", "Request failed: " + error);
            });
        }
    });

    return WidgetsFactory::mergeWidgets<QHBoxLayout>({typeLabel, typeWidget, registerTypeLabel, registerTypeWidget, startAddressLabel, startAddressWidget, countLabel, countWidget, messageLabel, messageWidget, slaveLabel, slaveWidget, sendButton});
}

void ModbusTestPage::switchController(App::ControllerType type) {
    boardController = boardControllers[(int)type];
}

ModbusTestPage::ModbusTestPage(QWidget *parent) : QWidget(parent) {
    boardControllers[0] = new LibModbusController;
    boardControllers[1] = new QtModbusController;
    switchController(App::ControllerType::QtModbusController);
    auto layout = WidgetsFactory::getLayout<QGridLayout>(this, Qt::AlignLeft | Qt::AlignTop, 0, 10);
    layout->addWidget(WidgetsFactory::getHeader("Connection", 2, Qt::AlignLeft), 0, 0);
    layout->addWidget(WidgetsFactory::setTileStyle(createConnectWidget()), 1, 0);
    layout->addWidget(WidgetsFactory::getHeader("Requests", 2, Qt::AlignLeft), 2, 0);
    layout->addWidget(WidgetsFactory::setTileStyle(createRequestWidget()), 3, 0);
    layout->addItem(new QSpacerItem(0, 0, QSizePolicy::Expanding, QSizePolicy::Expanding), 4, 0);
    layout->setRowStretch(4, 1);
}
