#pragma once

#include <QLabel>
#include <QPushButton>

#include "Widgets/CustomWidget.h"

class AIModuleCommandsBar : public CustomWidget {
Q_OBJECT

    QPushButton *openModelFolderButton = nullptr;
    QPushButton *openResultsFolderButton = nullptr;
    QLabel *statusWidget = nullptr;
    QLabel *progressBar = nullptr;
    QPushButton *stopButton = nullptr;
    QPushButton *saveProjectSettingsButton = nullptr;

public:
    explicit AIModuleCommandsBar(QWidget *parent = nullptr);
};