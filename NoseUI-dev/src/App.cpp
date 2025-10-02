#include "App.h"

#include "Misc/Tools.h"
#include "Board/QtModbusController.h"
#include "Board/LibModbusController.h"

IBoardController *App::boardControllers[2];
Notifier App::notifier;
LogWidget *App::logWidget;
Data App::data;
BoardData App::boardData;
IBoardController *App::boardController;
bool App::autoUpdateChipData = false;
bool App::recognizeChipData = false;
std::vector<App::TableRow> App::tableData;
std::vector<QString> App::recognizedTableData;
std::vector<App::LabelTiming> App::labelsTimings;

void App::initialize() {
    boardControllers[0] = new LibModbusController;
    boardControllers[1] = new QtModbusController;
    switchController(App::ControllerType::QtModbusController);

    QDir dir(getNoseUIFolder());
    if (!dir.exists("temp_recognition")) {
        dir.mkdir("temp_recognition");
    }

    App::data.userSettings.loadSettings();
    App::data.openProject(App::data.userSettings.projectDir.absolutePath());
}

void App::finalize() {
    App::data.dumpJson(ProgramInfo::jsonFileName, App::data.programInfo.getJson());
    App::data.dumpJson(AIModuleInfo::jsonFileName, App::data.aiModuleInfo.getJson());
    App::data.userSettings.saveSettings();
}

void App::switchController(App::ControllerType type) {
    boardController = boardControllers[(int)type];
}

void App::processReadRequest(const QString &logHeader,
                             MessageType messageType,
                             const std::function<void()> &successFunction,
                             const std::function<void()> &failFunction) {
    const MessageInfo *info = &dataMapping[messageType];
    boardController->readRegisters(info->unit, info->startAddress, info->readSize, [=](const QVector<quint16> &vals) {
        QString msg = "Successful read: ";
        for (auto v: vals) {
            msg += QString("%1 ").arg(v, 4, 16, QLatin1Char('0'));
        }

        logWidget->addMessage(logHeader, msg);
        info->parseMessage(&boardData, vals.data());
        successFunction();
    }, [=](const QString &err) {
        logWidget->addMessage(logHeader, err);
        failFunction();
    });
}

void App::processWriteRequest(const QString &logHeader,
                              MessageType messageType,
                              const std::function<void()> &successFunction,
                              const std::function<void()> &failFunction) {
    const MessageInfo *info = &dataMapping[messageType];
    info->createMessage(&boardData, boardController->requestData);
    QVector<quint16> vals(info->writeSize);
    memcpy(vals.data(), boardController->requestData, info->writeSize * sizeof(quint16));
    boardController->writeRegisters(info->unit, info->startAddress, info->writeSize, vals,
                                    [=]() {
                                        QString msg = "Successful write: ";
                                        for (auto v: vals) {
                                            msg += QString("%1 ").arg(v, 4, 16, QLatin1Char('0'));
                                        }
                                        logWidget->addMessage(logHeader, msg);
                                        successFunction();
                                    },
                                    [=](const QString &err) {
                                        logWidget->addMessage(logHeader, err);
                                        failFunction();
                                    }
    );
}

void App::processReadRequestsHelper(const QString &logHeader, const QVector<MessageType> &messageTypes, int index, const std::function<void()> &successFunction, const std::function<void()> &failFunction) {
    if (index >= messageTypes.size()) {
        successFunction();
        return;
    }

    App::processReadRequest(logHeader, messageTypes[index], [logHeader, messageTypes, index, successFunction, failFunction]() {
        App::processReadRequestsHelper(logHeader, messageTypes, index + 1, successFunction, failFunction);
    }, failFunction);
}

void App::processReadRequests(const QString &logHeader, const QVector<MessageType> &messageTypes, const std::function<void()> &successFunction, const std::function<void()> &failFunction) {
    App::processReadRequestsHelper(logHeader, messageTypes, 0, successFunction, failFunction);
}

void App::processWriteRequestsHelper(const QString &logHeader, const QVector<MessageType> &messageTypes, int index, const std::function<void()> &successFunction, const std::function<void()> &failFunction) {
    if (index >= messageTypes.size()) {
        successFunction();
        return;
    }

    App::processWriteRequest(logHeader, messageTypes[index], [logHeader, messageTypes, index, successFunction, failFunction]() {
        App::processWriteRequestsHelper(logHeader, messageTypes, index + 1, successFunction, failFunction);
    }, failFunction);
}

void App::processWriteRequests(const QString &logHeader, const QVector<MessageType> &messageTypes, const std::function<void()> &successFunction, const std::function<void()> &failFunction) {
    App::processWriteRequestsHelper(logHeader, messageTypes, 0, successFunction, failFunction);
}

std::array<float, CHANNELS_COUNT> App::getMeanChannelsValues(size_t left, size_t right) {
    std::array<float, CHANNELS_COUNT> values = {};
    for (int channelIndex = 0; channelIndex < CHANNELS_COUNT; channelIndex++) {
        values[channelIndex] = 0.0;
        for (size_t rowIndex = left; rowIndex <= right; rowIndex++) {
            values[channelIndex] += tableData[rowIndex].channelsValues[channelIndex];
        }
        values[channelIndex] /= float(right - left + 1);
    }

    return values;
}

bool App::dumpSRS(const QString &filePath) {
    QFile file(filePath);
    if (!file.open(QFile::WriteOnly | QFile::Truncate)) {
        App::logWidget->addMessage("Export SRS", "Can't open file: " + filePath);
        return false;
    }

    QTextStream textStream(&file);
    textStream.setRealNumberNotation(QTextStream::RealNumberNotation::FixedNotation);
    textStream.setRealNumberPrecision(2);
    for (auto str: {"Exp time(Sec)", "Sys time", "Gas name", "Button #", "UV stat", "R 1", "R 2", "R 3", "R 4", "R 5", "R 6", "R 7", "R 8", "R 9", "R 10",
                    "R 11", "R 12", "R 13", "R 14", "R 15", "R 16", "R 17", "R 18", "R 19", "R 20", "R 21", "R 22", "R 23", "R 24", "R 25",
                    "R 26", "R 27", "R 28", "R 29", "R 30", "R 31", "R 32", "R 33", "R 34", "R 35", "R 36", "R 37", "R 38", "Gas_name_fixed"}) {
        textStream << str << '\t';
    }
    textStream << '\n';

    auto rowCount = tableData.size();
    if (App::boardData.commands.start) {
        if (rowCount) {
            rowCount -= 1;
        }
    }

    if (!rowCount) {
        App::logWidget->addMessage("Export SRS", "No data");
        return false;
    }

    for (int rowIndex = 0; rowIndex < rowCount; rowIndex++) {
        const auto &rowData = tableData[rowIndex];
        const auto &gasName = rowData.stringValues[LABEL_COLUMN_INDEX].isEmpty() ? "dry_air" : rowData.stringValues[LABEL_COLUMN_INDEX]; //TODO: must not be so
        textStream << "---" << '\t'; // "Exp time(Sec)"
        textStream << QDateTime::fromString(rowData.stringValues[DATETIME_COLUMN_INDEX], "yyyy-MM-dd hh:mm:ss").toString("dd.MM.yyyy hh:mm:ss") << '\t'; // "Sys time"
        textStream << gasName << '\t'; // "Gas name"
        textStream << "---" << '\t'; // "Button #"
        textStream << "---" << '\t'; // "UV stat"
        for (int channelIndex = 0; channelIndex < CHANNELS_COUNT; channelIndex++) {
            textStream << rowData.channelsValues[channelIndex] << '\t';
        }
        textStream << gasName << '\t'; // "Gas_name_fixed"
        textStream << '\n';
    }

    return true;
}
