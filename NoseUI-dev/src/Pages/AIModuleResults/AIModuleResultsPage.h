#pragma once

#include <QWidget>
#include <QLabel>
#include <QListWidget>
#include <QStackedWidget>
#include <QTextEdit>

class AIModuleResultsPage : public QWidget {
    QListWidget *fileListWidget = nullptr;
    QLabel *fileNameHeader = nullptr;
    QStackedWidget *filesWidget = nullptr;
    QTextEdit *processOutput = nullptr;

    void cleanupBeforeProcess();
    void loadFilesFromProcess();

public:
    explicit AIModuleResultsPage(QWidget *parent = nullptr);
};