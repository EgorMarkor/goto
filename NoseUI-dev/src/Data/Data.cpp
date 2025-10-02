#include "App.h"

#include "Data.h"

Data::Data() = default;

bool dumpJsonFile(const QString &filePath, const QJsonObject &json) {
    QFile jsonFile(filePath);
    QJsonDocument jsonDocument(json);
    if (!jsonFile.open(QIODevice::WriteOnly)) {
        qWarning("Couldn't open json file.");
        return false;
    }

    jsonFile.write(jsonDocument.toJson());
    return true;
}

QJsonObject loadJsonFile(const QString &filePath) {
    QFile jsonFile(filePath);
    if (!jsonFile.open(QIODevice::ReadOnly)) {
        qWarning("Couldn't open json file.");
        return {};
    }

    QJsonDocument jsonDocument = QJsonDocument::fromJson(jsonFile.readAll());
    return jsonDocument.object();
}

bool Data::createProject(const QString &path) {
    QDir dir(path);
    if (dir.exists()) {
        if (!dir.isEmpty()) {
            return false;
        }
    }

    dir.mkdir("LookupTables");
    dir.mkdir("Optimizations");
    dir.mkdir("Models");
    dir.mkdir("Results");

    dumpJsonFile(dir.filePath(ProgramInfo::jsonFileName), ProgramInfo().getJson());
    dumpJsonFile(dir.filePath(AIModuleInfo::jsonFileName), AIModuleInfo().getJson());

    return true;
}

bool Data::openProject(const QString &path) {
    if (path != userSettings.projectDir.path()) {
        saveProject();
    }

    userSettings.projectDir.setPath(path);
    const QStringList entries = userSettings.projectDir.entryList();
    if (!entries.contains("LookupTables") || !entries.contains("Optimizations") || !entries.contains("Models") || !entries.contains("Results")) {
        userSettings.projectDir.setPath(QDir::rootPath());
        return false;
    }

    chipInfo.loadFromJson(loadJson(ChipInfo::jsonFileName));
    programInfo.loadFromJson(loadJson(ProgramInfo::jsonFileName));
    aiModuleInfo.loadFromJson(loadJson(AIModuleInfo::jsonFileName));

    emit App::notifier.projectOpened();

    return true;
}

void Data::saveProject() const {
    if (!userSettings.projectDir.exists()) {
        return;
    }

    dumpJson(ProgramInfo::jsonFileName, programInfo.getJson());
    dumpJson(AIModuleInfo::jsonFileName, aiModuleInfo.getJson());
}

bool Data::dumpJson(const QString &fileName, const QJsonObject &json) const {
    return dumpJsonFile(userSettings.projectDir.filePath(fileName), json);
}

QJsonObject Data::loadJson(const QString &fileName) const {
    return loadJsonFile(userSettings.projectDir.filePath(fileName));
}
