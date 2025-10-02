#include "ChipPage.h"

#include <QLayout>
#include <QPushButton>
#include <QMessageBox>

#include "Widgets/LedWidget.h"
#include "ChannelsTable.h"
#include "RoundChannelsWidget.h"
#include "App.h"

ChipPage::ChipPage(QWidget *parent) : QWidget(parent) {
    auto channelsTable = new ChannelsTable;

    auto roundChannelsWidget = new RoundChannelsWidget;

    auto isSaved = new QLabel;

    auto saveButton = new QPushButton("Save");

    auto layout = new QGridLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(channelsTable, 0, 0, 1, 2, Qt::AlignLeft);
    layout->addWidget(roundChannelsWidget, 0, 2, 2, 1, Qt::AlignCenter);
    layout->addWidget(isSaved, 1, 0, Qt::AlignCenter);
    layout->addWidget(saveButton, 1, 1, Qt::AlignLeft);

    connect(channelsTable, &ChannelsTable::diapasonChanged, [=]() {
        isSaved->setText("Changes not saved");
        roundChannelsWidget->repaint();
    });

    connect(saveButton, &QPushButton::released, [=]() {
        if (App::data.chipInfo.isValid()) {
            if (App::data.dumpJson(ChipInfo::jsonFileName, App::data.chipInfo.getJson())) {
                App::logWidget->addMessage("Info", "Saved");
                isSaved->clear();
            } else {
                App::logWidget->addMessage("Warning", "Not saved");
            }
        } else {
            App::logWidget->addMessage("Warning", "Not valid data");
        }
    });
}
