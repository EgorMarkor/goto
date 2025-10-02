#include "UserSettings.h"

#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>

#include "Misc/Tools.h"

UserSettings::UserSettings() {
    projectDir.setFilter(QDir::Files | QDir::Dirs | QDir::NoSymLinks | QDir::NoDotAndDotDot);
}

void UserSettings::loadSettings() {
    const QString filePath = getNoseUIFolder();
    QFile file(filePath + "settings.json");
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return;
    }

    QByteArray data = file.readAll();
    QJsonDocument doc(QJsonDocument::fromJson(data));

    if (doc.isObject()) {
        QJsonObject json = doc.object();
        aiModulePath = json.value("aiModulePath").toString();
        projectDir = json.value("projectDir").toString();
        if (json.contains("precision")) {
            precision = json.value("precision").toInt();
        }
        if (json.contains("complexSensorIndex")) {
            complexSensorIndex = json.value("complexSensorIndex").toInt();
        }
    }
}

bool UserSettings::saveSettings() const {
    const QString filePath = getNoseUIFolder();
    QFile file(filePath + "settings.json");
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        return false;
    }

    QJsonObject json;
    json["aiModulePath"] = aiModulePath;
    json["projectDir"] = projectDir.absolutePath();
    json["precision"] = precision;
    json["complexSensorIndex"] = complexSensorIndex;

    QJsonDocument doc(json);
    file.write(doc.toJson());

    return true;
}

void UserSettings::removeSubDir(const QString &path) const {
    if (path.isEmpty()) {
        return;
    }

    QFileInfo fileInfo(path);
    QDir dir(fileInfo.absolutePath());
    if (dir.absolutePath().startsWith(projectDir.absolutePath())) {
        dir.removeRecursively();
    }
}