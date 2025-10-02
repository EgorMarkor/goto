#pragma once

#include <QWidget>
#include <QListWidget>
#include <QLabel>
#include <QStackedWidget>

class AIModulePage : public QWidget {
    QListWidget *stageListWidget = nullptr;
    QLabel *stageNameHeader = nullptr;
    QStackedWidget *stagesWidget = nullptr;

public:
    explicit AIModulePage(QWidget *parent = nullptr);
};