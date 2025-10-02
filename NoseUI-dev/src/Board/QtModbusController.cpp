#include "QtModbusController.h"

#include <QSerialPort>
#include <QVariant>

QtModbusController::QtModbusController(QObject *parent) : IBoardController(parent) {
}

QtModbusController::~QtModbusController() {
    QtModbusController::disconnectPort();
}

bool QtModbusController::connectPort(const QString &portName, int baudRate, int timeout) {
    if (modbus.state() == QModbusDevice::ConnectedState) {
        return false;
    }

    modbus.setConnectionParameter(QModbusDevice::SerialPortNameParameter, portName);
    modbus.setConnectionParameter(QModbusDevice::SerialBaudRateParameter, baudRate);
    modbus.setConnectionParameter(QModbusDevice::SerialDataBitsParameter, QSerialPort::Data8);
    modbus.setConnectionParameter(QModbusDevice::SerialParityParameter, QSerialPort::NoParity);
    modbus.setConnectionParameter(QModbusDevice::SerialStopBitsParameter, QSerialPort::OneStop);
    modbus.setTimeout(timeout);
    modbus.setNumberOfRetries(3);

    return modbus.connectDevice();
}

void QtModbusController::disconnectPort() {
    modbus.disconnectDevice();
}

void QtModbusController::setSlaveAddress(int slaveAddress) {
    serverAddress = slaveAddress;
}

void QtModbusController::readRegisters(QModbusDataUnit::RegisterType type, int startAddress, quint16 count, ReadCallback onSuccess, ErrorCallback onError) {
    QModbusDataUnit unit(type, startAddress, count);
    auto *reply = modbus.sendReadRequest(unit, serverAddress);
    if (!reply) {
        onError(modbus.errorString());
        return;
    }

    connect(reply, &QModbusReply::finished, this, [this, type, startAddress, count, reply, onSuccess, onError]() {
        switch (reply->error()) {
            case QModbusDevice::NoError: {
                QVector<quint16> values = reply->result().values().toVector();
                onSuccess(values);

                break;
            }

            case QModbusDevice::ProtocolError: {
                auto exceptionCode = reply->rawResult().exceptionCode();
                if (exceptionCode == 21) {
                    readRegisters(type, startAddress, count, onSuccess, onError);
                } else {
                    onError(QString("Protocol error: %1 Code: %2").arg(reply->errorString()).arg(exceptionCode));
                }

                break;
            }

            default:
                onError(reply->errorString());
        }

        reply->deleteLater();
    });
}

void QtModbusController::writeRegisters(QModbusDataUnit::RegisterType type, int startAddress, quint16 count, const QVector<quint16> &values, WriteCallback onSuccess, ErrorCallback onError) {
    QModbusDataUnit unit(type, startAddress, count);
    unit.setValues(values);
    auto *reply = modbus.sendWriteRequest(unit, serverAddress);
    if (!reply) {
        onError(modbus.errorString());
        return;
    }

    connect(reply, &QModbusReply::finished, this, [this, type, startAddress, count, values, reply, onSuccess, onError]() {
        switch (reply->error()) {
            case QModbusDevice::NoError: {
                onSuccess();

                break;
            }

            case QModbusDevice::ProtocolError: {
                auto exceptionCode = reply->rawResult().exceptionCode();
                if (exceptionCode == 21) {
                    writeRegisters(type, startAddress, count, values, onSuccess, onError);
                } else {
                    onError(QString("Protocol error: %1 Code: %2").arg(reply->errorString()).arg(exceptionCode));
                }

                break;
            }

            default:
                onError(reply->errorString());
                break;
        }

        reply->deleteLater();
    });
}