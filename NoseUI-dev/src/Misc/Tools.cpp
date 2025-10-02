#include "Tools.h"

#include <QDir>
#include <QPixmap>

QString getNoseUIFolder() {
#if defined(Q_OS_WIN)
    const QString folderPath ="C:/ProgramData/NoseUI/";
#else
    const QString folderPath = QDir::homePath() + "/NoseUI";
#endif

    QDir dir(folderPath);
    if (!dir.exists()) {
        dir.mkpath(folderPath);
    }

    return folderPath;
}

bool isFolderContainSrsFiles(const QString &folderPath) {
    QDir dir(folderPath);
    QFileInfoList fileList = dir.entryInfoList(QDir::Files);
    if (fileList.isEmpty()) {
        return false;
    }

    for (const QFileInfo &fileInfo: fileList) {
        if (fileInfo.fileName().endsWith(".srs", Qt::CaseInsensitive)) {
            return true;
        }
    }

    return false;
}

QLabel *loadIcon(const QString &filePath, int w, int h, const QColor &color) {
    QImage image(filePath);
    image = image.convertToFormat(QImage::Format_ARGB32);
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            QColor pixelColor = image.pixelColor(x, y);
            if (pixelColor.red() > 200 && pixelColor.green() > 200 && pixelColor.blue() > 200) {
                image.setPixelColor(x, y, Qt::transparent);
            } else {
                image.setPixelColor(x, y, color);
            }
        }
    }

    auto iconWidget = new QLabel;
    iconWidget->setAlignment(Qt::AlignCenter);
    iconWidget->setFixedSize(w, h);
    iconWidget->setPixmap(QPixmap::fromImage(image.scaled(w, h, Qt::KeepAspectRatio, Qt::SmoothTransformation)));

    return iconWidget;
}
