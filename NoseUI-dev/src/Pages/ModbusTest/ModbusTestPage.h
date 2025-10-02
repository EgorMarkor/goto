#pragma once

#include <QWidget>
#include <QLineEdit>
#include <QPushButton>

#include "App.h"
#include "Board/QtModbusController.h"
#include "Board/LibModbusController.h"

class ModbusTestPage : public QWidget {
    IBoardController *boardControllers[2];
    IBoardController *boardController;

    QWidget *createConnectWidget();
    QWidget *createRequestWidget();

    void switchController(App::ControllerType type);

public:
    explicit ModbusTestPage(QWidget *parent = nullptr);
};