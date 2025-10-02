#include "AIModuleResultsPage.h"

#include "App.h"
#include "Misc/WidgetsFactory.h"
#include "Widgets/SVGWidget.h"
#include "Widgets/CSVWidget.h"

AIModuleResultsPage::AIModuleResultsPage(QWidget *parent) : QWidget(parent) {
    auto fileListHeader = WidgetsFactory::getHeader("Files", 1);
    fileListWidget = new QListWidget;
    fileListWidget->setObjectName("MenuList");
    fileListWidget->setFocusPolicy(Qt::NoFocus);
    fileListWidget->addItem("Console output");

    fileNameHeader = WidgetsFactory::getHeader("", 1);

    processOutput = new QTextEdit;
    processOutput->setReadOnly(true);

    connect(&App::notifier, &Notifier::aiProcessAboutToStart, [this](QProcess *process) {
        connect(process, &QProcess::readyReadStandardOutput, [this, process]() {
            processOutput->append(QString::fromLocal8Bit(process->readAllStandardOutput()));
        });
        connect(process, &QProcess::readyReadStandardError, [this, process]() {
            auto output = QString::fromLocal8Bit(process->readAllStandardError());
            processOutput->append(output);
            if (output.contains('%')) {
                emit App::notifier.updateProgressPercent(output);
            }
            if (output.contains("Traceback (most recent call last):")) {
                App::data.aiModuleInfo.tracebacksCount++;
            }
            if (output.contains("AttributeError: 'NoneType' object has no attribute 'XGBoosterFree'")) {
                App::data.aiModuleInfo.xgBoostErrorPresented = true;
            }
        });
        connect(process, &QProcess::finished, [this](int exitCode, QProcess::ExitStatus exitStatus){
            if (!App::data.aiModuleInfo.isProcessedCorrectly(exitCode, exitStatus)) {
                return;
            }

            const QString &filePath = App::data.aiModuleInfo.outputFolder + "/process_log.txt";
            QFile file(filePath);
            if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
                App::logWidget->addMessage("AI Module", filePath + " can't be open, failed to save log");
                return;
            }

            QTextStream out(&file);
            out << processOutput->toPlainText();
        });
    });

    filesWidget = new QStackedWidget;
    filesWidget->addWidget(processOutput);
    connect(fileListWidget, &QListWidget::currentRowChanged, [this](int pageIndex) {
        fileNameHeader->setText(fileListWidget->currentItem()->text());
        filesWidget->setCurrentIndex(pageIndex);
    });

    auto layout = WidgetsFactory::getLayout<QGridLayout>(this, Qt::AlignLeft | Qt::AlignTop, 0, 10);
    layout->addWidget(fileListHeader, 0, 0);
    layout->addWidget(fileNameHeader, 0, 1);
    layout->addWidget(fileListWidget, 1, 0, 2, 1);
    layout->addWidget(filesWidget, 1, 1);

    fileListWidget->setCurrentRow(0);

    connect(&App::notifier, &Notifier::aiProcessAboutToStart, [this](QProcess *process) {
        connect(process, &QProcess::started, this, &AIModuleResultsPage::cleanupBeforeProcess);
        connect(process, &QProcess::finished, this, &AIModuleResultsPage::loadFilesFromProcess);
    });
}

void AIModuleResultsPage::cleanupBeforeProcess() {
    processOutput->clear();
    while (fileListWidget->count() > 1) {
        fileListWidget->takeItem(1);
        auto widget = filesWidget->widget(1);
        filesWidget->removeWidget(widget);
        delete widget;
    }
}

void AIModuleResultsPage::loadFilesFromProcess() {
    QDir dir(App::data.aiModuleInfo.outputFolder);
    dir.setNameFilters({"*.json", "*.txt", "*.svg", "*.csv", "*.pkl"});
    dir.setFilter(QDir::Files);
    for (const QString &fileName: dir.entryList()) {
        QString filePath = dir.filePath(fileName);
        QFile file(filePath);
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            App::logWidget->addMessage("Error", "Could not open file: " + fileName);
            continue;
        }

        if (fileName == "process_log.txt") {
            continue;
        }

        fileListWidget->addItem(fileName);
        if (fileName.endsWith(".json") || fileName.endsWith(".txt")) {
            auto textEdit = new QTextEdit();
            textEdit->setPlainText(file.readAll());
            textEdit->setReadOnly(true);
            filesWidget->addWidget(textEdit);
        } else if (fileName.endsWith(".svg")) {
            auto svgWidget = new SVGWidget(filePath);
            filesWidget->addWidget(svgWidget);
        } else if (fileName.endsWith(".csv")) {
            auto csvWidget = new CSVWidget(this);
//            csvWidget->load(filePath); //TODO: fix later
            filesWidget->addWidget(csvWidget);
        } else if (fileName.endsWith(".pkl")) { //TODO: remove later
            filesWidget->addWidget(new QWidget);
        }
    }
}
