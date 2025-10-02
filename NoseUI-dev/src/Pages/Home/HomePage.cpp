#include "HomePage.h"

#include <QFileDialog>
#include <QAction>

#include "App.h"
#include "Misc/WidgetsFactory.h"

QString getPathForDialog() {
    QString projectPath = App::data.userSettings.projectDir.absolutePath();
    QString homePath = QDir::homePath();
    if (!projectPath.isEmpty() && QDir::cleanPath(projectPath) != QDir::cleanPath(homePath)) {
        return QFileInfo(projectPath).absoluteDir().absolutePath();
    }

    return homePath;
}

HomePage::HomePage(QWidget *parent) : QWidget(parent) {
    auto projectFolderWidget = WidgetsFactory::getQLineEdit();
    projectFolderWidget->setMinimumWidth(400);
    projectFolderWidget->setReadOnly(true);
    projectFolderWidget->setText(App::data.userSettings.projectDir.absolutePath());
    QAction *chooseFolderAction = projectFolderWidget->addAction(style()->standardIcon(QStyle::StandardPixmap::SP_DirIcon), QLineEdit::TrailingPosition);
    auto createProjectButton = WidgetsFactory::getQPushButton("Create project");

    auto aiModulePathWidget = WidgetsFactory::getQLineEdit();
    aiModulePathWidget->setMinimumWidth(400);
    aiModulePathWidget->setReadOnly(true);
    aiModulePathWidget->setText(App::data.userSettings.aiModulePath);

    auto chooseModulePathButton = WidgetsFactory::getQPushButton("Choose AI module path");

    auto openProjectButton = WidgetsFactory::getQPushButton("Open project");

    connect(chooseFolderAction, &QAction::triggered, [=]() {
        const QString projectDir = QFileDialog::getExistingDirectory(this, tr("Choose parent directory"), getPathForDialog(),
                                                                     QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks);
        projectFolderWidget->setText(projectDir);
    });

    connect(createProjectButton, &QPushButton::released, this, [projectFolderWidget]() {
        const QString path = projectFolderWidget->text();
        if (!App::data.createProject(path)) {
            App::logWidget->addMessage("Failure", "Can't create project");
            return;
        }

        if (App::data.openProject(path)) {
            App::logWidget->addMessage("Success", "Project created");
        } else {
            App::logWidget->addMessage("Failure", "Project not created");
        }
    });

    connect(openProjectButton, &QPushButton::released, this, [this, projectFolderWidget]() {
        const QString projectDir = QFileDialog::getExistingDirectory(this, tr("Choose project directory"), getPathForDialog(),
                                                                     QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks);
        if (App::data.openProject(projectDir)) {
            App::logWidget->addMessage("Success", "Project opened");
        } else {
            App::logWidget->addMessage("Failure", projectDir + " not a project folder");
        }

        projectFolderWidget->setText(App::data.userSettings.projectDir.absolutePath());
    });

    connect(chooseModulePathButton, &QPushButton::released, this, [=]() {
        const QString aiModulePath = QFileDialog::getOpenFileName(nullptr, "Choose AI module path", QDir::homePath(), "AI Module (nose_ui_ai.exe en_pipeline.py)");
        if (aiModulePath.isEmpty()) {
            return;
        }

        aiModulePathWidget->setText(aiModulePath);
        App::data.userSettings.aiModulePath = aiModulePath;
    });

    auto layout = WidgetsFactory::getLayout<QVBoxLayout>(this, Qt::AlignCenter);
    layout->addWidget(WidgetsFactory::getHeader("WELCOME TO FLARE", 1, Qt::AlignHCenter));
    layout->addWidget(WidgetsFactory::mergeWidgets<QHBoxLayout>({new QLabel("Project path: "), projectFolderWidget, createProjectButton}, Qt::AlignHCenter));
    layout->addWidget(WidgetsFactory::mergeWidgets<QHBoxLayout>({new QLabel("AI module path: "), aiModulePathWidget, chooseModulePathButton}, Qt::AlignHCenter));
    layout->addWidget(WidgetsFactory::wrap(openProjectButton, Qt::AlignHCenter));
}
