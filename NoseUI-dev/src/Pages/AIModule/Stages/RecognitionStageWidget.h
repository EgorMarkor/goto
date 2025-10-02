#pragma once

#include <QWidget>
#include <QTextEdit>

#include "Widgets/CSVWidget.h"

class RecognitionStageWidget : public QWidget {
    QLineEdit *datasetPathWidget = nullptr;
    QLineEdit *window_gas_l_Widget = nullptr; //TODO: fix naming or remove later
    QLineEdit *window_gas_r_Widget = nullptr; //TODO: fix naming or remove later
    QLineEdit *window_air_Widget = nullptr; //TODO: fix naming or remove later
    QLineEdit *thresholdWidget = nullptr; //TODO: fix naming or remove later
    QLineEdit *gasLabelWidget = nullptr;
    CSVWidget *resultsWidget = nullptr;
    QTextEdit *statisticWidget = nullptr;
    QLineEdit *unknownThresholdWidget = nullptr;

    void setFromProject() const;
    void calculateStatistic() const;

public:
    explicit RecognitionStageWidget(QWidget *parent = nullptr);
};