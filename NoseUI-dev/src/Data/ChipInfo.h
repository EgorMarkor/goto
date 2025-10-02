#pragma once

#include <QList>
#include <QString>
#include <QJsonObject>

#include "constants.h"

struct GrapheneComponent {
    QString derivative = "";
    int from = 0;
};

struct ChipInfo {
    static constexpr char jsonFileName[] = "Chip_info.json";
    QList<GrapheneComponent> components;
    bool channelsStatus[CHANNELS_COUNT] = {};

    bool isValid() const;
    QJsonObject getJson() const;
    void loadFromJson(const QJsonObject &json);
};