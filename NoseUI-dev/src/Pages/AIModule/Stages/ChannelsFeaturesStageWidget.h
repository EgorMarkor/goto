#pragma once

#include <QWidget>
#include <QComboBox>
#include <QListWidget>
#include <QTextEdit>

#include "Widgets/ChannelsMaskWidget.h"

class ChannelsFeaturesStageWidget : public QWidget {
    QComboBox *presetsWidget = nullptr;
    QListWidget *featuresListWidget = nullptr;
    ChannelsMaskWidget *channelsWidget = nullptr;
    QTextEdit *infoTableWidget = nullptr;

    void setOptimizations();
    void setCurrentOptimization(int index);
    void setFromProject();

public:
    explicit ChannelsFeaturesStageWidget(QWidget *parent = nullptr);
};