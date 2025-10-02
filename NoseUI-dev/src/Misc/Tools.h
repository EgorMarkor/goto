#pragma once

#include <filesystem>

#include <QString>
#include <QColor>
#include <QLabel>

QString getNoseUIFolder();

bool isFolderContainSrsFiles(const QString &folderPath);

QLabel *loadIcon(const QString &filePath, int w, int h, const QColor &color);