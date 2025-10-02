#pragma once

#include <iostream>
#include <cstring>
#include <cstdint>

#include <QModbusDataUnit>

#include "constants.h"

enum MessageType {
    OLD_MEASURE_OUTPUT = 0, //read
    R, //read
    MODULE_NAME, //read
    VERSION, //read

    OLD_COMMANDS, //read-write
    OLD_MEASURE_INPUT, //read-write
    MEASURE_INPUT_T, //read-write

    PI_COEFFICIENTS, //read-write
    R_MASK, //read-write
    COMMANDS, //read-write
    START_COMMAND, //write
    HEAT_COMMAND, //write
    HEAT_BOOST_COMMAND, //write
    HEAT_STILL_COMMAND, //write
    MOTOR_COMMAND, //write
    VALVE_COMMAND, //write
    MEASURE_INPUT, //read-write
    MEASURE_INPUT_R1, //write
    MEASURE_INPUT_R2, //write
    MEASURE_INPUT_ROTATIONS, //write
    CALIBRATION_1K, //write
    CALIBRATION_10K, //write
    CALIBRATION_100K, //write
    CALIBRATION_1M, //write
    CALIBRATION_10M, //write
    MEASURE_OUTPUT, //read

    MESSAGES_SIZE, //technical field
};

const char *getMessageTypeName(MessageType messageType);

#define WRONG_VALUE (-1)

#pragma pack(push, 1)
struct BoardData {
    struct MeasOutputParameters {
        uint16_t calculationNumber = WRONG_VALUE; //uint16_t
        uint16_t time = WRONG_VALUE; //float ( /100 )
        uint16_t t1 = WRONG_VALUE; //float ( /100 )
        uint16_t t2 = WRONG_VALUE; //float ( /100 )
        uint16_t rh1 = WRONG_VALUE; //float ( /100 )
        uint16_t rh2 = WRONG_VALUE; //float ( /100 )
        uint16_t uRef = WRONG_VALUE; //float ( /100 )
        uint16_t channelNum = WRONG_VALUE; //uint16_t
    } measOutputParameters;

    float r[CHANNELS_COUNT] = {};

    char boardName[20] = {};
    char boardVersion[16] = {};

    struct OldCommands {
        uint16_t start = 0; //bool
        uint16_t prepare = 0; //bool
    } oldCommands;

    struct TemperatureParameters {
        float t = WRONG_VALUE;
        float rt = WRONG_VALUE;
        float r0 = WRONG_VALUE;
        float a = WRONG_VALUE;
        float b = WRONG_VALUE;
    } temperatureParameters;

    struct PIParameters {
        float kp = WRONG_VALUE;
        float ki = WRONG_VALUE;
    } piParameters;

    uint64_t rMask = 0xffffffffffffffff;

    struct Commands {
        uint16_t start = 0; //bool
        uint16_t heat = 0; //bool
        uint16_t heatBoost = 0; //bool
        uint16_t heatStill = 0; //bool
        uint16_t motor = 0; //bool
        uint16_t valve = 0; //bool
        uint16_t reserve[9] = {}; //unused
        uint16_t test = 0; //bool
    } commands;

    struct MeasureInput {
        uint16_t r1 = WRONG_VALUE; //float ( /10 )
        uint16_t r2 = WRONG_VALUE; //float ( /10 )
        uint16_t rotationCount = WRONG_VALUE; //uint16_t
        float calibration1K = WRONG_VALUE; //float
        float calibration10K = WRONG_VALUE; //float
        float calibration100K = WRONG_VALUE; //float
        float calibration1M = WRONG_VALUE; //float
        float calibration10M = WRONG_VALUE; //float
        uint16_t reserve[13] = {}; //unused
    } measureInput;

    struct MeasureOutput {
        uint16_t heartbeat = WRONG_VALUE; //uint16_t
        uint16_t r1 = WRONG_VALUE; //float ( /10 )
        uint16_t r2 = WRONG_VALUE; //float ( /10 )
        uint16_t t1 = WRONG_VALUE; //float ( /10 )
        uint16_t t2 = WRONG_VALUE; //float ( /10 )
        uint16_t t0 = WRONG_VALUE; //float ( /10 )
#define SENSORS_COUNT 5
        struct Sensor {
            uint16_t temperature = WRONG_VALUE; //float ( /10 ) 0xFFFF – empty sensor, 0xFFFE – rotator
            uint16_t humidity = WRONG_VALUE; //float ( /10 ) 0x0000 – sensor without humidity
        } sensors[SENSORS_COUNT];
#define COMPLEX_SENSORS_COUNT 2
        struct ComplexSensor {
            uint16_t temperature = WRONG_VALUE; //float ( /100 ) 0xFFFF – empty sens
            uint16_t humidity = WRONG_VALUE; //float ( /100 )
            uint16_t pressure = WRONG_VALUE; //uint16_t + 50000
        } complexSensors[COMPLEX_SENSORS_COUNT];
    } measureOutput;
};
#pragma pack(pop)

void *encodeData(void *dst, const void *src, size_t size);

struct MessageInfo {
    const uint16_t startAddress = 0;
    const uint16_t readSize = 0;
    const uint16_t writeSize = 0;
    QModbusDataUnit::RegisterType unit = QModbusDataUnit::HoldingRegisters;

    void *(*const parseFunction)(void *dst, const void *src, size_t size) = nullptr;

    void *(*const writeFunction)(void *dst, const void *src, size_t size) = nullptr;

    const size_t dataOffset = 0;

    void createMessage(const BoardData *data, void *message) const;

    void parseMessage(BoardData *data, const void *message) const;
};

constexpr static MessageInfo dataMapping[MessageType::MESSAGES_SIZE] = {
        {0x0001, 8,  0,  QModbusDataUnit::HoldingRegisters, memcpy,     nullptr,    offsetof(BoardData, measOutputParameters)},
        {0x0030, 79, 0,  QModbusDataUnit::HoldingRegisters, encodeData, nullptr,    offsetof(BoardData, r)},
        {0x0100, 10, 0,  QModbusDataUnit::HoldingRegisters, encodeData, nullptr,    offsetof(BoardData, boardName)},
        {0x0200, 8,  0,  QModbusDataUnit::HoldingRegisters, encodeData, nullptr,    offsetof(BoardData, boardVersion)},
        {0x0300, 2,  2,  QModbusDataUnit::HoldingRegisters, memcpy,     encodeData, offsetof(BoardData, oldCommands)},
        {0x0302, 17, 10, QModbusDataUnit::HoldingRegisters, encodeData, memcpy,     offsetof(BoardData, temperatureParameters)},
        {0x0302, 0,  2,  QModbusDataUnit::HoldingRegisters, nullptr,    memcpy,     offsetof(BoardData, temperatureParameters.t)},
        {0x030C, 0,  4,  QModbusDataUnit::HoldingRegisters, nullptr,    encodeData, offsetof(BoardData, piParameters)},
        {0x0310, 0,  3,  QModbusDataUnit::HoldingRegisters, nullptr,    encodeData, offsetof(BoardData, rMask)},
        {0x0400, 16, 16, QModbusDataUnit::HoldingRegisters, memcpy,     memcpy,     offsetof(BoardData, commands)},
        {0x0400, 0,  1,  QModbusDataUnit::Coils,            nullptr,    memcpy,     offsetof(BoardData, commands.start)},
        {0x0401, 0,  1,  QModbusDataUnit::Coils,            nullptr,    memcpy,     offsetof(BoardData, commands.heat)},
        {0x0402, 0,  1,  QModbusDataUnit::Coils,            nullptr,    memcpy,     offsetof(BoardData, commands.heatBoost)},
        {0x0403, 0,  1,  QModbusDataUnit::Coils,            nullptr,    memcpy,     offsetof(BoardData, commands.heatStill)},
        {0x0404, 0,  1,  QModbusDataUnit::Coils,            nullptr,    memcpy,     offsetof(BoardData, commands.motor)},
        {0x0405, 0,  1,  QModbusDataUnit::Coils,            nullptr,    memcpy,     offsetof(BoardData, commands.valve)},
        {0x0410, 16, 16, QModbusDataUnit::HoldingRegisters, memcpy,     encodeData,     offsetof(BoardData, measureInput)},
        {0x0410, 0,  1,  QModbusDataUnit::HoldingRegisters, nullptr,    memcpy,     offsetof(BoardData, measureInput.r1)},
        {0x0411, 0,  1,  QModbusDataUnit::HoldingRegisters, nullptr,    memcpy,     offsetof(BoardData, measureInput.r2)},
        {0x0412, 0,  2,  QModbusDataUnit::HoldingRegisters, nullptr,    memcpy,     offsetof(BoardData, measureInput.rotationCount)},
        {0x0413, 0,  2,  QModbusDataUnit::HoldingRegisters, nullptr,    memcpy,     offsetof(BoardData, measureInput.calibration1K)},
        {0x0415, 0,  2,  QModbusDataUnit::HoldingRegisters, nullptr,    memcpy,     offsetof(BoardData, measureInput.calibration10K)},
        {0x0417, 0,  2,  QModbusDataUnit::HoldingRegisters, nullptr,    memcpy,     offsetof(BoardData, measureInput.calibration100K)},
        {0x0419, 0,  2,  QModbusDataUnit::HoldingRegisters, nullptr,    memcpy,     offsetof(BoardData, measureInput.calibration1M)},
        {0x041B, 0,  2,  QModbusDataUnit::HoldingRegisters, nullptr,    memcpy,     offsetof(BoardData, measureInput.calibration10M)},
        {0x0420, 22, 0,  QModbusDataUnit::HoldingRegisters, memcpy,     nullptr,    offsetof(BoardData, measureOutput)}
};