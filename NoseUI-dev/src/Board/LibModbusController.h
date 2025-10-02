#pragma once

#include <modbus.h>

#include <QObject>
#include <QVector>

#include "IBoardController.h"

class ModbusWorker : public QObject {
Q_OBJECT
    modbus_t *ctx = nullptr;

public:
    explicit ModbusWorker(QObject *parent = nullptr);
    ~ModbusWorker() override;

public slots:
    bool connectPort(const QString &portName, int baudRate, int timeout);
    void disconnectPort();
    void setSlaveAddress(int slaveAddress);
    void readRegistersImpl(QModbusDataUnit::RegisterType type, int startAddress, quint16 count, const ReadCallback &onSuccess, const ErrorCallback &onError, int retryNum);
    void writeRegistersImpl(QModbusDataUnit::RegisterType type, int startAddress, quint16 count, const QVector<quint16> &values, const WriteCallback &onSuccess, const ErrorCallback &onError, int retryNum);
};

class LibModbusController : public IBoardController {
Q_OBJECT
    ModbusWorker *worker;

public:
    explicit LibModbusController(QObject *parent = nullptr);
    ~LibModbusController() override;

    bool connectPort(const QString &portName, int baudRate, int timeout) override;
    void disconnectPort() override;
    void setSlaveAddress(int slaveAddress) override;
    void readRegisters(QModbusDataUnit::RegisterType type, int startAddress, quint16 count, ReadCallback onSuccess, ErrorCallback onError) override;
    void writeRegisters(QModbusDataUnit::RegisterType type, int startAddress, quint16 count, const QVector<quint16> &values, WriteCallback onSuccess, ErrorCallback onError) override;
};
