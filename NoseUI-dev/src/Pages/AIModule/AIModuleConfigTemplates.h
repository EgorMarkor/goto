#pragma once

#include <map>

#include <QStringList>
#include <QJsonObject>
#include <QJsonArray>

class AIModuleConfigTemplates {
public:
    static QStringList featuresList;
    enum Types {
        LookupTable,
        LookupTableMixed,
        BaseMulti,
        Binary,
        BinaryLookup,
        MultiStage,
        SingleStage,
        OptFullFixedChannels,
        OptGreedy,
        OptGreedyMulticlass
    };
    static QString typesString[10];
    static std::map<AIModuleConfigTemplates::Types, QJsonObject> configs;
};
