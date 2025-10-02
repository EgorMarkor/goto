#pragma once

#include <QListWidget>
#include <QLabel>
#include <QStackedWidget>

#include "Widgets/CustomWidget.h"

class RecognitionPlotsDashboard : public CustomWidget {
    QListWidget *fileListWidget = nullptr;
    QLabel *fileNameHeader = nullptr;
    QStackedWidget *filesWidget = nullptr;

    void clear();

public:
    explicit RecognitionPlotsDashboard(QWidget *parent = nullptr);
};