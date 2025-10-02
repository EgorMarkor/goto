#include "ChipInfo.h"

#include <QJsonArray>

bool ChipInfo::isValid() const {
    const size_t componentsSize = components.size();
    for (int i = 1; i < componentsSize; i++) {
        if (components[i].from <= components[i - 1].from) {
            return false;
        }
    }

    return true;
}

QJsonObject ChipInfo::getJson() const {
    QJsonArray array;
    for (const auto &component: components) {
        QJsonObject entry;
        entry["Derivative"] = component.derivative;
        entry["From"] = component.from;
        array.push_back(entry);
    }

    QJsonObject json;
    json["Graphene components"] = array;
    return json;
}

void ChipInfo::loadFromJson(const QJsonObject &json) {
    if (json.empty()) {
        return;
    }

    components.clear();
    for (const auto &arrayEntry: json["Graphene components"].toArray()) {
        QJsonObject componentObject = arrayEntry.toObject();
        GrapheneComponent &component = components.emplace_back();
        component.derivative = componentObject["Derivative"].toString();
        component.from = componentObject["From"].toInt();
    }
}
