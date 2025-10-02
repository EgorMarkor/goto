#include "LibModbusController.h"

#include <QMetaObject>

#include "App.h"

ModbusWorker::ModbusWorker(QObject *parent) : QObject(parent) {
}

ModbusWorker::~ModbusWorker() {
    disconnectPort();
}

bool ModbusWorker::connectPort(const QString &portName, int baudRate, int timeoutMs) {
    if (ctx) {
        modbus_close(ctx);
        modbus_free(ctx);
        ctx = nullptr;
    }

    QString pn = portName;
#ifdef Q_OS_WIN
    if (pn.startsWith("COM") && pn.mid(3).toInt() > 9) {
        pn = R"(\\.\)" + pn;
    }
#endif
    ctx = modbus_new_rtu(pn.toStdString().c_str(), baudRate, 'N', 8, 1);
    if (!ctx) {
        App::logWidget->addMessage("Connect", "Unable to create the libmodbus context");
        return false;
    }

    modbus_set_error_recovery(ctx, static_cast<modbus_error_recovery_mode>(MODBUS_ERROR_RECOVERY_LINK | MODBUS_ERROR_RECOVERY_PROTOCOL));
    modbus_set_indication_timeout(ctx, timeoutMs / 1000, (timeoutMs % 1000) * 1000);
    modbus_set_byte_timeout(ctx, timeoutMs / 1000, (timeoutMs % 1000) * 1000);
    modbus_set_response_timeout(ctx, timeoutMs / 1000, (timeoutMs % 1000) * 1000);

    if (modbus_connect(ctx) == -1) {
        App::logWidget->addMessage("Connect", QString("Connection failed: ") + modbus_strerror(errno));
        modbus_free(ctx);
        ctx = nullptr;
        return false;
    }

    modbus_set_slave(ctx, 1);

    return true;
}

void ModbusWorker::disconnectPort() {
    if (ctx) {
        modbus_close(ctx);
        modbus_free(ctx);
        ctx = nullptr;
    }
}

void ModbusWorker::setSlaveAddress(int slaveAddress) {
    if (!ctx) {
        return;
    }

    modbus_set_slave(ctx, slaveAddress);
}

void ModbusWorker::readRegistersImpl(QModbusDataUnit::RegisterType type, int startAddress, quint16 count, const ReadCallback &onSuccess, const ErrorCallback &onError, int retryNum) {
    if (!ctx) {
        onError("Not connected");
        return;
    }

    QVector<quint16> values(count);
    int rc;
    if (type == QModbusDataUnit::HoldingRegisters) {
        rc = modbus_read_registers(ctx, startAddress, count, reinterpret_cast<uint16_t *>(values.data()));
    } else {
        onError("Read type not supported");
        return;
    }

    if (rc < 0) {
        const int err = errno;
        const QString errMsg = QString::fromLatin1(modbus_strerror(err));
        bool shouldRetry = false;
        QString errorMessage;

        if (errMsg.contains("Unknown error")) {
            if (err == 138 && retryNum < 5) {
                shouldRetry = true;
            } else {
                errorMessage = QString("Unknown error: errno=%1 msg=%2").arg(err).arg(errMsg);
            }
        } else if (err >= MODBUS_ENOBASE) {
            const int ex = err - MODBUS_ENOBASE;
            if (ex == 14 || ex == 21) {
                shouldRetry = true;
            } else {
                errorMessage = QString("Protocol error: %1 Code: %2").arg(errMsg).arg(ex);
            }
        } else {
            errorMessage = QString("Unknown error: errno=%1 msg=%2").arg(err).arg(errMsg);
        }

        if (shouldRetry) {
            readRegistersImpl(type, startAddress, count, onSuccess, onError, retryNum + 1);
        } else {
            onError(errorMessage);
        }

        return;
    }

    onSuccess(values);
}

void ModbusWorker::writeRegistersImpl(QModbusDataUnit::RegisterType type, int startAddress, quint16 count, const QVector<quint16> &values, const WriteCallback &onSuccess, const ErrorCallback &onError, int retryNum) {
    if (!ctx) {
        onError("Not connected");
        return;
    }

    int rc;
    if (type == QModbusDataUnit::Coils) {
        if (count != 1) {
            onError("Coil size >1 not supported");
            return;
        }
        rc = modbus_write_bit(ctx, startAddress, values[0]);
    } else if (type == QModbusDataUnit::HoldingRegisters) {
        if (count == 1) {
            rc = modbus_write_register(ctx, startAddress, values[0]);
        } else {
            rc = modbus_write_registers(ctx, startAddress, count, reinterpret_cast<const uint16_t *>(values.data()));
        }
    } else {
        onError("Write type not supported");
        return;
    }

    if (rc < 0) {
        const int err = errno;
        const QString errMsg = QString::fromLatin1(modbus_strerror(err));
        bool shouldRetry = false;
        QString errorMessage;

        if (errMsg.contains("Unknown error")) {
            if (err == 138 && retryNum < 5) {
                shouldRetry = true;
            } else {
                errorMessage = QString("Unknown error: errno=%1 msg=%2").arg(err).arg(errMsg);
            }
        } else if (err >= MODBUS_ENOBASE) {
            const int ex = err - MODBUS_ENOBASE;
            if (ex == 14 || ex == 21) {
                shouldRetry = true;
            } else {
                errorMessage = QString("Protocol error: %1 Code: %2").arg(errMsg).arg(ex);
            }
        } else {
            errorMessage = QString("Unknown error: errno=%1 msg=%2").arg(err).arg(errMsg);
        }

        if (shouldRetry) {
            writeRegistersImpl(type, startAddress, count, values, onSuccess, onError, retryNum + 1);
        } else {
            onError(errorMessage);
        }

        return;
    }

    onSuccess();
}

LibModbusController::LibModbusController(QObject *parent) : IBoardController(parent), worker(new ModbusWorker) {
    qRegisterMetaType<ReadCallback>("ReadCallback");
    qRegisterMetaType<ErrorCallback>("ErrorCallback");
    qRegisterMetaType<WriteCallback>("WriteCallback");
}

LibModbusController::~LibModbusController() {
    LibModbusController::disconnectPort();
}

bool LibModbusController::connectPort(const QString &portName, int baudRate, int timeout) {
    return worker->connectPort(portName, baudRate, timeout);
}

void LibModbusController::disconnectPort() {
    worker->disconnectPort();
}

void LibModbusController::setSlaveAddress(int slaveAddress) {
    worker->setSlaveAddress(slaveAddress);
}

void LibModbusController::readRegisters(QModbusDataUnit::RegisterType type, int startAddress, quint16 count, ReadCallback onSuccess, ErrorCallback onError) {
    QMetaObject::invokeMethod(worker, "readRegistersImpl",
                              Qt::QueuedConnection,
                              Q_ARG(QModbusDataUnit::RegisterType, type),
                              Q_ARG(int, startAddress),
                              Q_ARG(quint16, count),
                              Q_ARG(ReadCallback, onSuccess),
                              Q_ARG(ErrorCallback, onError),
                              Q_ARG(int, 0));
}

void LibModbusController::writeRegisters(QModbusDataUnit::RegisterType type, int startAddress, quint16 count, const QVector<quint16> &values, WriteCallback onSuccess, ErrorCallback onError) {
    QMetaObject::invokeMethod(worker, "writeRegistersImpl",
                              Qt::QueuedConnection,
                              Q_ARG(QModbusDataUnit::RegisterType, type),
                              Q_ARG(int, startAddress),
                              Q_ARG(quint16, count),
                              Q_ARG(QVector<quint16>, values),
                              Q_ARG(WriteCallback, onSuccess),
                              Q_ARG(ErrorCallback, onError),
                              Q_ARG(int, 0));
}