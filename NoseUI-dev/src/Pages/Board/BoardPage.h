#pragma once

#include <QWidget>
#include <QLineEdit>
#include <QPushButton>

#include "Widgets/ChannelsMaskWidget.h"
#include "Widgets/ClickableLabel.h"
#include "Widgets/ToggleButton.h"
#include "Board/BoardData.h"

class ChipInfoWidget : public QWidget {
    ClickableLabel *heartbeatWidget = nullptr;
    ClickableLabel *resistanceWidget = nullptr;
    ClickableLabel *temperatureWidget = nullptr;
    ClickableLabel *boardTemperatureWidget = nullptr;
    ClickableLabel *sensorsWidgets[SENSORS_COUNT] = {};
    ClickableLabel *complexSensorsWidgets[COMPLEX_SENSORS_COUNT] = {};

public:
    explicit ChipInfoWidget(QWidget *parent = nullptr);

    void updateWidgets();
};

class ChipOldInfoWidget : public QWidget {
    ClickableLabel *measureNumber = nullptr;
    ClickableLabel *measureTime = nullptr;
    ClickableLabel *temperatureWidget = nullptr;
    ClickableLabel *resistanceWidget = nullptr;
    ClickableLabel *referenceVoltageWidget = nullptr;
    ClickableLabel *channelNumberWidget = nullptr;

public:
    explicit ChipOldInfoWidget(QWidget *parent = nullptr);

    void updateWidgets();
};

class MeasureInputWidget : public QWidget {
    QLineEdit *temperatureWidget = nullptr;
    QLineEdit *r1Widget = nullptr;
    QLineEdit *r2Widget = nullptr;
    // QLineEdit *rotationCountWidget = nullptr;
    QLineEdit *calibration1KWidget = nullptr;
    QLineEdit *calibration10KWidget = nullptr;
    QLineEdit *calibration100KWidget = nullptr;
    QLineEdit *calibration1MWidget = nullptr;
    QLineEdit *calibration10MWidget = nullptr;

public:
    explicit MeasureInputWidget(QWidget *parent = nullptr);

    void updateWidgets();
};

class ChipChannelsMaskWidget : public QWidget {
    ChannelsMaskWidget *channelsMaskWidget = nullptr;

public:
    explicit ChipChannelsMaskWidget(QWidget *parent = nullptr);

    void updateWidgets();
};

class BoardPage : public QWidget {
    ChipInfoWidget *chipInfoWidget = nullptr;
    ChipOldInfoWidget *chipOldInfoWidget = nullptr;
    MeasureInputWidget *measureInputWidget = nullptr;
    ChipChannelsMaskWidget *chipChannelsMaskWidget = nullptr;

    QWidget *createConnectWidget();

public:
    explicit BoardPage(QWidget *parent = nullptr);
};