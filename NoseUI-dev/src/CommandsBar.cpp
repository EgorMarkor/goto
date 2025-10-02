#include "CommandsBar.h"

#include "App.h"
#include "Misc/WidgetsFactory.h"

#include <QPainter>

void handleCommandButtonPress(ToggleButton *button, uint16_t &commandFlag, MessageType messageType, const QString &logMessage, const std::function<void()> &successFunction) {
    commandFlag = !commandFlag;
    App::processWriteRequest(logMessage, messageType, successFunction, [&commandFlag, button]() {
        commandFlag = !commandFlag;
        button->setChecked(commandFlag);
    });
}

CommandsBar::CommandsBar(QWidget *parent) : CustomWidget(parent) {
    setObjectName("CommandsBar");

    startButton = WidgetsFactory::getToggleButton();
    connect(startButton, &ToggleButton::toggled, [this]() {
        handleCommandButtonPress(startButton, App::boardData.commands.start, MessageType::START_COMMAND, "Send start command", [this]() {
            if (App::boardData.commands.start) {
                emit App::notifier.measureStarted();
            } else {
                emit App::notifier.measureStopped();
            }
        });
    });

    heatButton = WidgetsFactory::getToggleButton();
    connect(heatButton, &ToggleButton::toggled, [this]() {
        handleCommandButtonPress(heatButton, App::boardData.commands.heat, MessageType::HEAT_COMMAND, "Send heat command", []() {});
    });

    heatBoostButton = WidgetsFactory::getToggleButton();
    connect(heatBoostButton, &ToggleButton::toggled, [this]() {
        handleCommandButtonPress(heatBoostButton, App::boardData.commands.heatBoost, MessageType::HEAT_BOOST_COMMAND, "Send heat boost command", []() {});
    });

    heatStillButton = WidgetsFactory::getToggleButton();
    connect(heatStillButton, &ToggleButton::toggled, [this]() {
        // Disable boost if enabled
        const int boostValue = App::boardData.commands.heatBoost;
        App::boardData.commands.heatBoost = false;
        App::processWriteRequest("Disable boost command", HEAT_BOOST_COMMAND, [this]() {
            heatBoostButton->setChecked(App::boardData.commands.heatBoost);
            handleCommandButtonPress(heatStillButton, App::boardData.commands.heatStill, MessageType::HEAT_STILL_COMMAND, "Send heat still command", []() {});
        }, [this, boostValue]() {
            App::boardData.commands.heatBoost = boostValue;
            heatBoostButton->setChecked(boostValue);
            heatStillButton->setChecked(App::boardData.commands.heatBoost);
            App::logWidget->addMessage("Warning", "Failed to disable boost command");
        });
    });

    motorButton = WidgetsFactory::getToggleButton();
    connect(motorButton, &ToggleButton::toggled, [this]() {
        handleCommandButtonPress(motorButton, App::boardData.commands.motor, MessageType::MOTOR_COMMAND, "Send motor command", []() {});
    });

    cleaningButton = WidgetsFactory::getToggleButton();
    connect(cleaningButton, &ToggleButton::toggled, [this]() {
        if (cleaningButton->isChecked() == 0) {
            App::boardData.temperatureParameters.t = defaultTemperature;
            App::processWriteRequests("Send measure input", {MessageType::MEASURE_INPUT_T});
            emit App::notifier.temperatureChanged();

            if (App::boardData.commands.motor) {
                motorButton->toggle();
            }
            if (App::boardData.commands.heat) {
                heatButton->toggle();
            }

            // Enable all buttons
            setButtonsState(true);
            countdownLabel->hide();

            App::logWidget->addMessage("Cleaning", "Canceled, all buttons available");
            timer->stop();
            timer->deleteLater();
            return;
        }

        timer = new QTimer(this);
        timer->setTimerType(Qt::PreciseTimer);
        countdownDuration = 900000;
        timer->setInterval(1000);

        countdownTime = countdownDuration / 1000;
        elapsedTime = 0;
        cleaningStage = CleaningStages::StartHeat;
        currentStageInterval = 300000;

        startTime = QDateTime::currentMSecsSinceEpoch();
        elapsedTimer.start();

        connect(timer, &QTimer::timeout, [this]() {
            auto elapsedMs = QDateTime::currentMSecsSinceEpoch() - startTime;
            auto remainingTime = (countdownDuration - elapsedMs) / 1000;

            if (remainingTime < 0) {
                remainingTime = 0;
            }

            countdownLabel->setText(QString("%1:%2")
                                            .arg(remainingTime / 60, 2, 10, QChar('0'))
                                            .arg(remainingTime % 60, 2, 10, QChar('0')));

            if (elapsedMs >= elapsedTime + currentStageInterval) {
                elapsedTime += currentStageInterval;
                switch (cleaningStage) {
                    case CleaningStages::StartHeat:
                        App::boardData.temperatureParameters.t = CLEANING_TEMPERATURE;
                        App::processWriteRequests("Send measure input", {MessageType::MEASURE_INPUT_T});
                        emit App::notifier.temperatureChanged();

                        heatButton->toggle();
                        App::logWidget->addMessage("Cleaning", "Heat started");
                        cleaningStage = CleaningStages::DisableHeat;
                        break;

                    case CleaningStages::DisableHeat:
                        heatButton->toggle();

                        App::boardData.temperatureParameters.t = defaultTemperature;
                        App::processWriteRequests("Send measure input", {MessageType::MEASURE_INPUT_T});
                        emit App::notifier.temperatureChanged();

                        App::logWidget->addMessage("Cleaning", "Heat finished");
                        cleaningStage = CleaningStages::DisableMotor;
                        break;

                    case CleaningStages::DisableMotor:
                        motorButton->toggle();
                        cleaningButton->setChecked(false);

                        // Enable all buttons
                        setButtonsState(true);
                        countdownLabel->hide();

                        App::logWidget->addMessage("Cleaning", "Finished, all buttons available");
                        timer->stop();
                        timer->deleteLater();
                        break;
                }
            }
        });

        setButtonsState(false);
        countdownLabel->setText(QString("%1:%2")
                                        .arg(countdownTime / 60, 2, 10, QChar('0'))
                                        .arg(countdownTime % 60, 2, 10, QChar('0')));
        countdownLabel->show();
        motorButton->toggle();
        defaultTemperature = App::boardData.temperatureParameters.t;

        App::logWidget->addMessage("Cleaning", "Started, all other buttons disabled");
        timer->start();
    });

    valveButton = WidgetsFactory::getToggleButton();
    connect(valveButton, &ToggleButton::toggled, [this]() {
        handleCommandButtonPress(valveButton, App::boardData.commands.valve, MessageType::VALVE_COMMAND, "Send valve command", []() {
            emit App::notifier.valveStateChanged();
        });
    });

    programButton = WidgetsFactory::getToggleButton();
    connect(programButton, &ToggleButton::toggled, [this]() {
        if (programButton->isChecked() == 0) {
            if (App::boardData.commands.start) {
                startButton->toggle();
            }

            if (App::boardData.commands.valve) {
                valveButton->toggle();
            }

            // Enable all buttons
            setButtonsState(true);
            countdownLabel->hide();

            App::logWidget->addMessage("Program", "Canceled, all buttons available");

            if (programConnection) {
                disconnect(programConnection);
            }

            return;
        }

        programStage = ProgramStages::AirStage;
        currentCycle = 0;
        stageStep = 0;

        programConnection = connect(&App::notifier, &Notifier::tableRowFinished, [this]() {
            switch (programStage) {
                case ProgramStages::AirStage:
                    stageStep++;
                    if (stageStep >= App::data.programInfo.airSamples) {
                        emit App::notifier.programStageFinished("dry_air");
                        valveButton->toggle();
                        App::logWidget->addMessage("Program", "Air stage finished");

                        programStage = ProgramStages::GasStage;
                        stageStep = 0;
                    }
                    break;

                case ProgramStages::GasStage:
                    stageStep++;
                    if (stageStep >= App::data.programInfo.gasSamples) {
                        emit App::notifier.programStageFinished(App::data.programInfo.gasLabel);
                        valveButton->toggle();
                        App::logWidget->addMessage("Program", "Gas stage finished");

                        currentCycle++;
                        if (currentCycle >= App::data.programInfo.cycleCount) {
                            programStage = ProgramStages::FinishStage;
                        } else {
                            programStage = ProgramStages::AirStage;
                        }
                        stageStep = 0;
                    }
                    break;

                case ProgramStages::FinishStage:
                    stageStep++;
                    if (stageStep >= App::data.programInfo.finishAirSamples) {
                        emit App::notifier.programStageFinished("dry_air");
                        startButton->toggle();
                        programButton->setChecked(false);
                        setButtonsState(true);
                        countdownLabel->hide();
                        App::logWidget->addMessage("Program", "Finished, all buttons available");

                        if (programConnection) {
                            disconnect(programConnection);
                        }
                    }
                    break;
            }

            countdownLabel->setText(QString("%1: %2/%3; %4/%5")
                .arg(programStage == ProgramStages::AirStage ? "Air" : programStage == ProgramStages::GasStage ? "Gas" : "Final")
                .arg(stageStep + 1, 3, 10, QChar('0'))
                .arg(programStage == ProgramStages::AirStage ? App::data.programInfo.airSamples : programStage == ProgramStages::GasStage ? App::data.programInfo.gasSamples : App::data.programInfo.finishAirSamples, 3, 10, QChar('0'))
                .arg(currentCycle + 1, 3, 10, QChar('0'))
                .arg(App::data.programInfo.cycleCount, 3, 10, QChar('0')));
        });

        setButtonsState(false);
        countdownLabel->setText(QString("%1: %2/%3; %4/%5")
                                        .arg("Air")
                                        .arg(stageStep + 1, 3, 10, QChar('0'))
                                        .arg(App::data.programInfo.airSamples, 3, 10, QChar('0'))
                                        .arg(currentCycle + 1, 3, 10, QChar('0'))
                                        .arg(App::data.programInfo.cycleCount, 3, 10, QChar('0')));
        countdownLabel->show();
        startButton->toggle();

        App::logWidget->addMessage("Program", "Started, all other buttons disabled");
    });

    countdownLabel = new QLabel;
    countdownLabel->hide();

    progressLabel = new QLabel("Progress");
    progressLabel->hide();

    progressBar = new QProgressBar;
    progressBar->setRange(0, CHANNELS_COUNT);
    progressBar->hide();

    auto layout = WidgetsFactory::getLayout<QHBoxLayout>(this, Qt::AlignLeft | Qt::AlignTop, 5, 10);
    layout->addWidget(new QLabel("Start"));
    layout->addWidget(startButton);
    layout->addWidget(new QLabel("Heat"));
    layout->addWidget(heatButton);
    layout->addWidget(new QLabel("Boost"));
    layout->addWidget(heatBoostButton);
    layout->addWidget(new QLabel("Still"));
    layout->addWidget(heatStillButton);
    layout->addWidget(new QLabel("Motor"));
    layout->addWidget(motorButton);
    layout->addWidget(new QLabel("Cleaning"));
    layout->addWidget(cleaningButton);
    layout->addWidget(new QLabel("Valve"));
    layout->addWidget(valveButton);
    layout->addWidget(new QLabel("Program"));
    layout->addWidget(programButton);
    layout->addWidget(countdownLabel);
    layout->addStretch(0);
    layout->addWidget(progressLabel);
    layout->addWidget(progressBar);

    connect(&App::notifier, &Notifier::connected, this, &CommandsBar::updateCommandsWidgets);
    connect(&App::notifier, &Notifier::measureStarted, this, &CommandsBar::updateProgressBar);
    connect(&App::notifier, &Notifier::measureStopped, this, &CommandsBar::updateProgressBar);
    connect(&App::notifier, &Notifier::timerTicked, this, [this](){
        if (!App::boardData.commands.start) {
            return;
        }

        progressBar->setValue(App::boardData.measOutputParameters.channelNum);
    });
}

void CommandsBar::updateCommandsWidgets() {
    const auto &commands = App::boardData.commands;
    startButton->setChecked(commands.start);
    heatButton->setChecked(commands.heat);
    heatBoostButton->setChecked(commands.heatBoost);
    heatStillButton->setChecked(commands.heatStill);
    motorButton->setChecked(commands.motor);
    valveButton->setChecked(commands.valve);
}

void CommandsBar::updateProgressBar() {
    progressBar->setVisible(App::boardData.commands.start);
    progressLabel->setVisible(App::boardData.commands.start);
    progressBar->setValue(0);
}

void CommandsBar::setButtonsState(bool state) {
    startButton->setEnabled(state);
    heatButton->setEnabled(state);
    heatBoostButton->setEnabled(state);
    heatStillButton->setEnabled(state);
    motorButton->setEnabled(state);
    valveButton->setEnabled(state);
}
