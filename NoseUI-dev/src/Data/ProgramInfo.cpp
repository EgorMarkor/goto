#include "ProgramInfo.h"

#include <QJsonArray>

QJsonObject ProgramInfo::getJson() const {
    QJsonObject json;
    json["Cycle count"] = cycleCount;
    json["Air samples"] = airSamples;
    json["Gas samples"] = gasSamples;
    json["Finish air samples"] = finishAirSamples;
    json["Gas label"] = gasLabel;

    return json;
}

void ProgramInfo::loadFromJson(const QJsonObject &json) {
    if (json.empty()) {
        return;
    }

    if (json.contains("Cycle count")) {
        cycleCount = json["Cycle count"].toInt();
    }

    if (json.contains("Air samples")) {
        airSamples = json["Air samples"].toInt();
    }

    if (json.contains("Gas samples")) {
        gasSamples = json["Gas samples"].toInt();
    }

    if (json.contains("Finish air samples")) {
        finishAirSamples = json["Finish air samples"].toInt();
    }

    if (json.contains("Gas label")) {
        gasLabel = json["Gas label"].toString();
    }
}
