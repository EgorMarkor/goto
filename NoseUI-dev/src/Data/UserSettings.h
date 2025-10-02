#pragma once

#include <QString>
#include <QDir>

class UserSettings {
public:
    QString aiModulePath;
    QDir projectDir;
    int precision = 2;
    int complexSensorIndex = 0;

    UserSettings();

    void loadSettings();
    bool saveSettings() const;

    void removeSubDir(const QString &path) const;
};