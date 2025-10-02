#pragma once

#include <functional>

#include <QObject>
#include <QVector>
#include <QModbusDataUnit>

#include "BoardData.h"

#define MESSAGE_MAX_SIZE 128

using ReadCallback = std::function<void(const QVector<quint16> &values)>;
using WriteCallback = std::function<void()>;
using ErrorCallback = std::function<void(const QString &)>;

class IBoardController : public QObject {
Q_OBJECT
public:
    uint16_t requestData[MESSAGE_MAX_SIZE] = {};

    explicit IBoardController(QObject *parent = nullptr) : QObject(parent) {
    }

    ~IBoardController() override = default;

    virtual bool connectPort(const QString &portName, int baudRate, int timeout) = 0;
    virtual void disconnectPort() = 0;
    virtual void setSlaveAddress(int slaveAddress) = 0;
    virtual void readRegisters(QModbusDataUnit::RegisterType type, int startAddress, quint16 count, ReadCallback onSuccess, ErrorCallback onError) = 0;
    virtual void writeRegisters(QModbusDataUnit::RegisterType type, int startAddress, quint16 count, const QVector<quint16> &values, WriteCallback onSuccess, ErrorCallback onError) = 0;
};