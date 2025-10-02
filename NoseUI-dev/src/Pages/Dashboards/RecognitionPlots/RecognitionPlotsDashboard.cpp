#include "RecognitionPlotsDashboard.h"

#include "App.h"
#include "Misc/WidgetsFactory.h"
#include "Widgets/SVGWidget.h"

RecognitionPlotsDashboard::RecognitionPlotsDashboard(QWidget *parent) : CustomWidget(parent) {
    auto fileListHeader = WidgetsFactory::getHeader("Files", 1);
    fileListWidget = new QListWidget;
    fileListWidget->setObjectName("MenuList");
    fileListWidget->setFocusPolicy(Qt::NoFocus);

    fileNameHeader = WidgetsFactory::getHeader("", 1);

    connect(&App::notifier, &Notifier::tableRecognized, [this](){
        const auto index = fileListWidget->currentIndex();

        clear();

        QDir dir(App::data.aiModuleInfo.outputFolder);
        dir.setNameFilters({"lda_projected*.svg"});
        dir.setFilter(QDir::Files);
        for (const QString &fileName: dir.entryList()) {
            QString filePath = dir.filePath(fileName);
            QFile file(filePath);
            if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
                App::logWidget->addMessage("Error", "Could not open file: " + fileName);
                continue;
            }

            fileListWidget->addItem(fileName);
            auto svgWidget = new SVGWidget(filePath);
            filesWidget->addWidget(svgWidget);
        }

        fileListWidget->setCurrentIndex(index);
    });

    filesWidget = new QStackedWidget;
    connect(fileListWidget, &QListWidget::currentRowChanged, [this](int pageIndex) {
        if (pageIndex == -1) {
            fileNameHeader->setText("");
            return;
        }

        fileNameHeader->setText(fileListWidget->currentItem()->text());
        filesWidget->setCurrentIndex(pageIndex);
    });

    auto layout = WidgetsFactory::getLayout<QGridLayout>(this, Qt::AlignLeft | Qt::AlignTop, 0, 10);
    layout->addWidget(fileListHeader, 0, 0);
    layout->addWidget(fileNameHeader, 0, 1);
    layout->addWidget(fileListWidget, 1, 0, 2, 1);
    layout->addWidget(filesWidget, 1, 1);

    connect(&App::notifier, &Notifier::tableCleared, this, &RecognitionPlotsDashboard::clear);
}

void RecognitionPlotsDashboard::clear() {
    fileListWidget->clear();
    while (filesWidget->count() > 0) {
        QWidget* widget = filesWidget->widget(0);
        filesWidget->removeWidget(widget);
        delete widget;
    }
}
