#pragma once

#include <QLabel>
#include <QProgressBar>
#include <QTimer>

#include "Widgets/CustomWidget.h"
#include "Widgets/ToggleButton.h"

class CommandsBar : public CustomWidget {
Q_OBJECT

    ToggleButton *startButton = nullptr;
    ToggleButton *heatButton = nullptr;
    ToggleButton *heatBoostButton = nullptr;
    ToggleButton *heatStillButton = nullptr;
    ToggleButton *motorButton = nullptr;
    ToggleButton *cleaningButton = nullptr;
    ToggleButton *valveButton = nullptr;
    ToggleButton *programButton = nullptr;
    QLabel *progressLabel = nullptr;
    QLabel *countdownLabel = nullptr;
    QProgressBar *progressBar = nullptr;

    enum class CleaningStages {
        StartHeat,
        DisableHeat,
        DisableMotor
    };
    CleaningStages cleaningStage;
    float defaultTemperature;

    enum class ProgramStages {
        AirStage,
        GasStage,
        FinishStage,
    };
    ProgramStages programStage;
    int currentStageInterval;
    int currentIteration;
    int currentCycle;
    int totalIterations;
    int stageStep;

    QMetaObject::Connection programConnection;
    QTimer *timer;
    QElapsedTimer elapsedTimer;
    qint64 startTime;
    qint64 countdownDuration;
    qint64 countdownTime;
    int elapsedTime;

    void setButtonsState(bool state);

public:
    explicit CommandsBar(QWidget *parent = nullptr);

    void updateCommandsWidgets();
    void updateProgressBar();
};