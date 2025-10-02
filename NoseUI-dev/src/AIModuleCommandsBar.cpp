#include "AIModuleCommandsBar.h"

#include "App.h"
#include "Misc/WidgetsFactory.h"

#include <QDesktopServices>

AIModuleCommandsBar::AIModuleCommandsBar(QWidget *parent) : CustomWidget(parent) {
    setObjectName("CommandsBar");

    openModelFolderButton = WidgetsFactory::getQPushButton("Open model folder");
    connect(openModelFolderButton, &QPushButton::clicked, []() {
        if (App::data.aiModuleInfo.chosenModel == -1) {
            return;
        }

        const auto &model = App::data.aiModuleInfo.getCurrentModel();
        QFileInfo fileInfo(model.getCurrentModelPath());
        QString folderPath = fileInfo.absolutePath();
        QDesktopServices::openUrl(QUrl::fromLocalFile(folderPath));
    });

    openResultsFolderButton = WidgetsFactory::getQPushButton("Open results folder");
    connect(openResultsFolderButton, &QPushButton::clicked, []() {
        QDesktopServices::openUrl(QUrl::fromLocalFile(QDir(App::data.aiModuleInfo.outputFolder).absolutePath()));
    });

    statusWidget = new QLabel("In process");
    statusWidget->hide();

    progressBar = new QLabel;
    progressBar->hide();
    connect(&App::notifier, &Notifier::updateProgressPercent, [this](const QString& output) {
        progressBar->setText(output.split('\n').last());
    });

    connect(&App::notifier, &Notifier::aiProcessAboutToStart, [this](QProcess *process) {
        statusWidget->show();
        progressBar->setText("");
        progressBar->show();

        connect(process, &QProcess::finished, [this]() {
            statusWidget->hide();
            progressBar->hide();
        });
    });

    stopButton = WidgetsFactory::getQPushButton("Stop");
    connect(stopButton, &QPushButton::clicked, []() {
        if (!App::data.aiModuleInfo.currentProcess) {
            return;
        }

        if (App::data.aiModuleInfo.currentProcess->state() != QProcess::Running) {
            return;
        }

        App::data.aiModuleInfo.currentProcess->close();
    });

    saveProjectSettingsButton = WidgetsFactory::getQPushButton("Save project settings");
    connect(saveProjectSettingsButton, &QPushButton::clicked, []() {
        if (App::data.userSettings.saveSettings()) {
            App::logWidget->addMessage("AI Module", "Project settings saved");
        } else {
            App::logWidget->addMessage("AI Module", "Error: project settings don't saved");
        }
    });

    auto layout = WidgetsFactory::getLayout<QHBoxLayout>(this, Qt::AlignLeft | Qt::AlignTop, 5, 10);
    layout->addWidget(openModelFolderButton);
    layout->addWidget(openResultsFolderButton);
    layout->addWidget(statusWidget);
    layout->addWidget(progressBar);
    layout->addWidget(stopButton);
    layout->addStretch(0);
    layout->addWidget(saveProjectSettingsButton);
}