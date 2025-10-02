#pragma once

#include "ChipInfo.h"
#include "ProgramInfo.h"
#include "AIModuleInfo.h"
#include "UserSettings.h"

#include <QJsonDocument>

class Data {
public:
    Data();

    UserSettings userSettings;
    ChipInfo chipInfo;
    ProgramInfo programInfo;
    AIModuleInfo aiModuleInfo;

    bool createProject(const QString &path);
    bool openProject(const QString &path);
    void saveProject() const;

    bool dumpJson(const QString &fileName, const QJsonObject &json) const;
    QJsonObject loadJson(const QString &fileName) const;
};