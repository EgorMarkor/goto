#pragma once

#include <QModbusRtuSerialClient>

#include "IBoardController.h"

class QtModbusController : public IBoardController {
Q_OBJECT

    int serverAddress = 1;

public:
    explicit QtModbusController(QObject *parent = nullptr);
    ~QtModbusController() override;

    bool connectPort(const QString &portName, int baudRate, int timeout) override;
    void disconnectPort() override;
    void setSlaveAddress(int slaveAddress) override;
    void readRegisters(QModbusDataUnit::RegisterType type, int startAddress, quint16 count, ReadCallback onSuccess, ErrorCallback onError) override;
    void writeRegisters(QModbusDataUnit::RegisterType type, int startAddress, quint16 count, const QVector<quint16> &values, WriteCallback onSuccess, ErrorCallback onError) override;

private:
    QModbusRtuSerialClient modbus;
};