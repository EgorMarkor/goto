#include "RecognitionStageWidget.h"

#include <QFileDialog>
#include <QAction>

#include "App.h"
#include "Misc/WidgetsFactory.h"
#include "Misc/Tools.h"

RecognitionStageWidget::RecognitionStageWidget(QWidget *parent) : QWidget(parent) {
    datasetPathWidget = WidgetsFactory::getQLineEdit();
    datasetPathWidget->setMinimumWidth(400);
    datasetPathWidget->setReadOnly(true);
    auto chooseFolderAction = datasetPathWidget->addAction(style()->standardIcon(QStyle::StandardPixmap::SP_DirIcon), QLineEdit::TrailingPosition);
    connect(chooseFolderAction, &QAction::triggered, [this]() {
        QString dialogDir = QDir::rootPath();
        const QString &datasetPath = App::data.aiModuleInfo.datasetToRecognize;
        if (auto lastSlashIndex = datasetPath.lastIndexOf('/'); lastSlashIndex != -1) {
            dialogDir = datasetPath.left(lastSlashIndex + 1);
        }
        const QString datasetDir = QFileDialog::getExistingDirectory(this, tr("Choose dataset directory"), dialogDir,
                                                                     QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks);
        if (isFolderContainSrsFiles(datasetDir)) {
            datasetPathWidget->setText(datasetDir);
            App::data.aiModuleInfo.datasetToRecognize = datasetDir;
        } else {
            App::logWidget->addMessage("AI Module", "Wrong dataset path: " + datasetDir);
        }
    });

    auto recognizeDatasetButton = WidgetsFactory::getQPushButton("Recognize dataset");
    connect(recognizeDatasetButton, &QPushButton::released, [this]() {
        if (App::data.aiModuleInfo.chosenModel == -1) {
            App::logWidget->addMessage("AI Module", "Model not chosen.");
            return;
        }

        resultsWidget->clear();
        statisticWidget->clear();
        App::data.aiModuleInfo.processStage(App::data.aiModuleInfo.getCurrentModel().modelTypeIndex != AIModuleInfo::BinaryModel ? AIModuleConfigTemplates::MultiStage : AIModuleConfigTemplates::SingleStage, [this]() {
            resultsWidget->load(App::data.aiModuleInfo.outputFolder + "/classification_results.csv");
            calculateStatistic();
        });
    });

    auto exportButton = WidgetsFactory::getQPushButton("Export CSV");
    connect(exportButton, &QPushButton::released, [this]() {
        const QString fileName = QFileDialog::getSaveFileName(nullptr, "Save file", QDir::homePath(), "CSV files (*.csv)");
        if (fileName.isEmpty()) {
            return;
        }

        resultsWidget->dumpCSV(fileName, statisticWidget->toPlainText());
    });

    window_gas_l_Widget = WidgetsFactory::getQLineEdit();
    window_gas_l_Widget->setValidator(new QIntValidator(0, std::numeric_limits<int>::max()));
    connect(window_gas_l_Widget, &QLineEdit::textChanged, [](const QString &value) {
        App::data.aiModuleInfo.window_gas_l = value.toInt();
    });
    window_gas_r_Widget = WidgetsFactory::getQLineEdit();
    window_gas_r_Widget->setValidator(new QIntValidator(0, std::numeric_limits<int>::max()));
    connect(window_gas_r_Widget, &QLineEdit::textChanged, [](const QString &value) {
        App::data.aiModuleInfo.window_gas_r = value.toInt();
    });
    window_air_Widget = WidgetsFactory::getQLineEdit();
    window_air_Widget->setValidator(new QIntValidator(0, std::numeric_limits<int>::max()));
    connect(window_air_Widget, &QLineEdit::textChanged, [](const QString &value) {
        App::data.aiModuleInfo.window_air = value.toInt();
    });
    thresholdWidget = WidgetsFactory::getQLineEdit();
    thresholdWidget->setValidator(new QIntValidator(0, std::numeric_limits<int>::max()));
    connect(thresholdWidget, &QLineEdit::textChanged, [](const QString &value) {
        App::data.aiModuleInfo.threshold = value.toInt();
    });

    gasLabelWidget = WidgetsFactory::getQLineEdit();
    gasLabelWidget->setText(App::data.aiModuleInfo.gasLabel);
    connect(gasLabelWidget, &QLineEdit::textChanged, [](const QString &value) {
        App::data.aiModuleInfo.gasLabel = value;
    });

    unknownThresholdWidget = WidgetsFactory::getQLineEdit();
    unknownThresholdWidget->setValidator(new QDoubleValidator(0, 1, 3));
    unknownThresholdWidget->setText(QString::number(App::data.aiModuleInfo.correctedUnknownThreshold));
    connect(unknownThresholdWidget, &QLineEdit::textChanged, [](const QString &value) {
        App::data.aiModuleInfo.correctedUnknownThreshold = value.toDouble();
    });

    resultsWidget = new CSVWidget;

    statisticWidget = new QTextEdit;
    statisticWidget->setReadOnly(true);

    auto layout = WidgetsFactory::getLayout<QGridLayout>(this, Qt::AlignLeft | Qt::AlignTop, 0, 10);
    layout->addWidget(WidgetsFactory::mergeWidgets<QHBoxLayout>({new QLabel("Dataset to recognize: "), datasetPathWidget, nullptr, recognizeDatasetButton, exportButton}), 0, 0);
    layout->addWidget(WidgetsFactory::mergeWidgets<QHBoxLayout>({new QLabel("window_gas_l: "), window_gas_l_Widget,
                                                                 new QLabel("window_gas_r: "), window_gas_r_Widget,
                                                                 new QLabel("window_air: "), window_air_Widget,
                                                                 new QLabel("threshold: "), thresholdWidget}), 1, 0);
    layout->addWidget(WidgetsFactory::mergeWidgets<QHBoxLayout>({new QLabel("Gas label: "), gasLabelWidget, nullptr, new QLabel("Unknown threshold: "), unknownThresholdWidget}), 2, 0);
    layout->addWidget(WidgetsFactory::getHeader("Recognition results", 1), 3, 0);
    layout->addWidget(resultsWidget, 4, 0);
    layout->addWidget(statisticWidget, 5, 0);
    layout->setRowStretch(4, 20);
    layout->setRowStretch(5, 1);

    setFromProject();
    connect(&App::notifier, &Notifier::projectOpened, this, &RecognitionStageWidget::setFromProject);
}

void RecognitionStageWidget::setFromProject() const {
    datasetPathWidget->setText(App::data.aiModuleInfo.datasetToRecognize);

    window_gas_l_Widget->setText(QString::number(App::data.aiModuleInfo.window_gas_l));
    window_gas_r_Widget->setText(QString::number(App::data.aiModuleInfo.window_gas_r));
    window_air_Widget->setText(QString::number(App::data.aiModuleInfo.window_air));
    thresholdWidget->setText(QString::number(App::data.aiModuleInfo.threshold));
}

void RecognitionStageWidget::calculateStatistic() const {
    const auto model = resultsWidget->model();
    if (!model) {
        return;
    }

    int columnCount = model->columnCount();
    if (columnCount < 4) {
        return;
    }

    int correctRecognitions = 0;
    int rowCount = model->rowCount();
    QMap<QString, QPair<int, int>> categoryStats;
    if (App::data.aiModuleInfo.getCurrentModel().modelTypeIndex != AIModuleInfo::BinaryModel) {
        for (int i = 0; i < rowCount; ++i) {
            auto labelValue = model->index(i, 2).data().toString();
            if (labelValue != "Air" && !App::data.aiModuleInfo.getCurrentModel().gasLabels.contains(labelValue)) {
                labelValue = "Unknown";
            }

            categoryStats[labelValue].second++;

            auto recognisedValue = model->index(i, 3).data().toString();
            if (labelValue == recognisedValue) {
                categoryStats[labelValue].first++;
                correctRecognitions++;
            }
        }
    } else {
        for (int i = 0; i < rowCount; ++i) {
            auto labelValue = model->index(i, 2).data().toString();
            categoryStats[labelValue].second++;

            auto recognisedValue = model->index(i, 3).data().toString();
            if (labelValue == "dry_air") {
                if (recognisedValue == "Air") {
                    categoryStats[labelValue].first++;
                    correctRecognitions++;
                }
            } else if (recognisedValue == App::data.aiModuleInfo.gasLabel) {
                categoryStats[labelValue].first++;
                correctRecognitions++;
            }
            if (labelValue == recognisedValue) {
                categoryStats[labelValue].first++;
                correctRecognitions++;
            }
        }
    }

    const double percentCorrect = static_cast<double>(correctRecognitions) / rowCount * 100;
    QString resultText = QString("Overall: %2% correct (%3/%4)")
            .arg(percentCorrect, 0, 'f', 2)
            .arg(correctRecognitions)
            .arg(rowCount);

    for (auto it = categoryStats.begin(); it != categoryStats.end(); ++it) {
        const QString &category = it.key();
        const int correct = it.value().first;
        const int total = it.value().second;
        const double categoryPercent = total > 0 ? static_cast<double>(correct) / total * 100 : 0.0;

        resultText += QString("\n%1: %2% correct (%3/%4)")
                .arg(category)
                .arg(categoryPercent, 0, 'f', 2)
                .arg(correct)
                .arg(total);
    }

    statisticWidget->setText(resultText);
}
