#pragma once

#include "Notifier.h"
#include "Widgets/LogWidget.h"
#include "Data/Data.h"
#include "Board/BoardData.h"
#include "Board/IBoardController.h"

class App {
    static IBoardController *boardControllers[2];

public:
    static Notifier notifier;

    //widgets
    static LogWidget *logWidget;

    //data classes
    static Data data;
    static BoardData boardData;

    enum class ControllerType {
        LibModbusController,
        QtModbusController
    };
    static IBoardController *boardController;

    static bool autoUpdateChipData;
    static bool recognizeChipData;

    struct TableRow {
        std::array<QString, TABLE_COLUMNS_COUNT> stringValues = {};
        std::array<float, CHANNELS_COUNT> channelsValues = {};
    };
    static std::vector<TableRow> tableData;
    static std::vector<QString> recognizedTableData;
    struct LabelTiming {
        QString label;
        QString timing;
    };
    static std::vector<LabelTiming> labelsTimings;

    static void initialize();
    static void finalize();

    static std::array<float, CHANNELS_COUNT> getMeanChannelsValues(size_t left, size_t right);
    static bool dumpSRS(const QString &filePath);

    static void switchController(ControllerType type);

    static void processReadRequest(const QString &logHeader, MessageType messageType, const std::function<void()> &successFunction = [](){}, const std::function<void()> &failFunction = [](){});
    static void processWriteRequest(const QString &logHeader, MessageType messageType, const std::function<void()> &successFunction = [](){}, const std::function<void()> &failFunction = [](){});

    static void processReadRequestsHelper(const QString &logHeader, const QVector<MessageType> &messageTypes, int index, const std::function<void()> &successFunction, const std::function<void()> &failFunction);
    static void processReadRequests(const QString &logHeader, const QVector<MessageType> &messageTypes, const std::function<void()> &successFunction = [](){}, const std::function<void()> &failFunction = [](){});
    static void processWriteRequestsHelper(const QString &logHeader, const QVector<MessageType> &messageTypes, int index, const std::function<void()> &successFunction, const std::function<void()> &failFunction);
    static void processWriteRequests(const QString &logHeader, const QVector<MessageType> &messageTypes, const std::function<void()> &successFunction = [](){}, const std::function<void()> &failFunction = [](){});
};