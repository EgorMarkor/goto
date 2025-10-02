#include "AIModulePage.h"

#include "Misc/WidgetsFactory.h"
#include "Stages/PrepareStageWidget.h"
#include "Stages/ChannelsFeaturesStageWidget.h"
#include "Stages/TrainingStageWidget.h"
#include "Stages/RecognitionStageWidget.h"

AIModulePage::AIModulePage(QWidget *parent) : QWidget(parent) {
    auto stageListHeader = WidgetsFactory::getHeader("Stages", 1);
    stageListWidget = new QListWidget;
    stageListWidget->setObjectName("MenuList");
    stageListWidget->setFocusPolicy(Qt::NoFocus);
    stageListWidget->addItem("Prepare");
    stageListWidget->addItem("Сhannels/Features");
    stageListWidget->addItem("Training");
    stageListWidget->addItem("Recognition");

    stageNameHeader = WidgetsFactory::getHeader("", 1);

    stagesWidget = new QStackedWidget;
    stagesWidget->addWidget(new PrepareStageWidget);
    stagesWidget->addWidget(new ChannelsFeaturesStageWidget);
    stagesWidget->addWidget(new TrainingStageWidget);
    stagesWidget->addWidget(new RecognitionStageWidget);
    connect(stageListWidget, &QListWidget::currentRowChanged, [this](int pageIndex) {
        stageNameHeader->setText(stageListWidget->currentItem()->text());
        stagesWidget->setCurrentIndex(pageIndex);
    });

    auto layout = WidgetsFactory::getLayout<QGridLayout>(this, Qt::AlignLeft | Qt::AlignTop, 0, 10);
    layout->addWidget(stageListHeader, 0, 0);
    layout->addWidget(stageNameHeader, 0, 1);
    layout->addWidget(stageListWidget, 1, 0, 2, 1);
    layout->addWidget(stagesWidget, 1, 1);

    stageListWidget->setCurrentRow(0);
}