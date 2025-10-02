#pragma once

#pragma once

#include <QList>
#include <QString>
#include <QJsonObject>

#include "constants.h"

struct ProgramInfo {
    static constexpr char jsonFileName[] = "Program_info.json";

    int cycleCount = 30;
    int airSamples = 40;
    int gasSamples = 20;
    int finishAirSamples = 20;
    QString gasLabel = "ammonia";

    QJsonObject getJson() const;
    void loadFromJson(const QJsonObject &json);
};