#pragma once

#include <QMainWindow>
#include <QTimer>

class MainWindow : public QMainWindow {
    QTimer *timer = nullptr;

    void setupTimer();

public:
    MainWindow();
    ~MainWindow() override;
};