#include "ChannelsFeaturesStageWidget.h"

#include "App.h"
#include "Misc/WidgetsFactory.h"
#include "Misc/Tools.h"
#include "Pages/AIModule/AIModuleConfigTemplates.h"

ChannelsFeaturesStageWidget::ChannelsFeaturesStageWidget(QWidget *parent) : QWidget(parent) {
    auto calculatePresetsButton = WidgetsFactory::getQPushButton("Calculate presets");
    connect(calculatePresetsButton, &QPushButton::released, [this]() {
        App::data.aiModuleInfo.processStage(App::data.aiModuleInfo.recognitionType == AIModuleInfo::RecognitionType::Multiclass ? AIModuleConfigTemplates::LookupTableMixed : AIModuleConfigTemplates::LookupTable, [this]() {
            App::data.aiModuleInfo.processStage(App::data.aiModuleInfo.recognitionType == AIModuleInfo::RecognitionType::Multiclass ? AIModuleConfigTemplates::OptGreedyMulticlass : AIModuleConfigTemplates::OptGreedy, [this](){
                App::data.aiModuleInfo.parseOptimizationReport();
                setOptimizations();
                if (presetsWidget->count() > 1) {
                    presetsWidget->setCurrentIndex(1);
                } else {
                    presetsWidget->setCurrentIndex(0);
                }
            });
        });
    });

    presetsWidget = WidgetsFactory::getQComboBox();
    presetsWidget->setSizeAdjustPolicy(QComboBox::SizeAdjustPolicy::AdjustToContents);
    presetsWidget->addItem("Custom");
    connect(presetsWidget, &QComboBox::currentIndexChanged, this, &ChannelsFeaturesStageWidget::setCurrentOptimization);

    featuresListWidget = new QListWidget;
    featuresListWidget->setObjectName("MenuList");
    featuresListWidget->setFocusPolicy(Qt::NoFocus);
    for (const auto &featureName: AIModuleConfigTemplates::featuresList) {
        auto listItem = new QListWidgetItem(featureName);
        listItem->setFlags(Qt::ItemIsSelectable | Qt::ItemIsEnabled | Qt::ItemIsUserCheckable);
        listItem->setCheckState(Qt::Unchecked);
        featuresListWidget->addItem(listItem);
    }
    connect(featuresListWidget, &QListWidget::itemDoubleClicked, [](QListWidgetItem *item) {
        item->setCheckState(item->checkState() == Qt::Checked ? Qt::Unchecked : Qt::Checked);
    });

    connect(featuresListWidget, &QListWidget::itemChanged, [this](QListWidgetItem *item){
        if (App::data.aiModuleInfo.chosenOptimization) {
            App::data.aiModuleInfo.optimizations[0] = App::data.aiModuleInfo.optimizations[App::data.aiModuleInfo.chosenOptimization];
            App::data.aiModuleInfo.optimizations[0].name = "Custom";
            App::data.aiModuleInfo.optimizations[0].table = "";
            presetsWidget->setCurrentIndex(0);
        }
        App::data.aiModuleInfo.optimizations[0].features[item->text()] = item->checkState() == Qt::Checked;
    });

    channelsWidget = new ChannelsMaskWidget(CHANNELS_COUNT);
    channelsWidget->setChannels(App::data.aiModuleInfo.optimizations[0].sensors);
    connect(channelsWidget, &ChannelsMaskWidget::sectorReleased, [this](int index, bool state) {
        if (App::data.aiModuleInfo.chosenOptimization) {
            App::data.aiModuleInfo.optimizations[0] = App::data.aiModuleInfo.optimizations[App::data.aiModuleInfo.chosenOptimization];
            App::data.aiModuleInfo.optimizations[0].name = "Custom";
            App::data.aiModuleInfo.optimizations[0].table = "";
            presetsWidget->setCurrentIndex(0);
        }
        App::data.aiModuleInfo.optimizations[0].sensors[index] = state;
    });

    connect(channelsWidget, &ChannelsMaskWidget::centerButtonReleased, [this]() {
        bool isAnyChannelEnabled = false;
        for (const auto sensor : App::data.aiModuleInfo.optimizations[App::data.aiModuleInfo.chosenOptimization].sensors) {
            if (sensor) {
                isAnyChannelEnabled = true;
                break;
            }
        }

        if (App::data.aiModuleInfo.chosenOptimization) {
            App::data.aiModuleInfo.optimizations[0] = App::data.aiModuleInfo.optimizations[App::data.aiModuleInfo.chosenOptimization];
            App::data.aiModuleInfo.optimizations[0].name = "Custom";
            App::data.aiModuleInfo.optimizations[0].table = "";
            presetsWidget->setCurrentIndex(0);
        }
        for (auto &sensor : App::data.aiModuleInfo.optimizations[0].sensors) {
                sensor = !isAnyChannelEnabled;
        }
        channelsWidget->setChannels(App::data.aiModuleInfo.optimizations[0].sensors);
    });

    infoTableWidget = new QTextEdit;
    infoTableWidget->setReadOnly(true);

    auto layout = WidgetsFactory::getLayout<QGridLayout>(this, Qt::AlignLeft | Qt::AlignTop, 0, 10);
    layout->addWidget(calculatePresetsButton, 0, 0, 1, 2);
    layout->addWidget(WidgetsFactory::mergeWidgets<QHBoxLayout>({new QLabel("Choose preset: "), presetsWidget}), 1, 0, 1, 2);
    layout->addWidget(WidgetsFactory::getHeader("Features", 3, Qt::AlignCenter), 2, 0);
    layout->addWidget(WidgetsFactory::getHeader("Channels", 3, Qt::AlignCenter), 2, 1);
    layout->addWidget(featuresListWidget, 3, 0, 2, 1);
    layout->addWidget(channelsWidget, 3, 1, Qt::AlignCenter);
    layout->addWidget(infoTableWidget, 4, 1);

    connect(&App::notifier, &Notifier::prepareStageChanged, [this](){
        App::data.aiModuleInfo.clearOptimizations();
        setOptimizations();
        setCurrentOptimization(0);
        presetsWidget->setCurrentIndex(0);
    });

    setFromProject();
    connect(&App::notifier, &Notifier::projectOpened, this, &ChannelsFeaturesStageWidget::setFromProject);
}

void ChannelsFeaturesStageWidget::setOptimizations() {
    presetsWidget->blockSignals(true);
    presetsWidget->clear();
    for (const auto &optimization: App::data.aiModuleInfo.optimizations) {
        presetsWidget->addItem(optimization.name);
    }
    presetsWidget->blockSignals(false);
}

void ChannelsFeaturesStageWidget::setCurrentOptimization(int index) {
    App::data.aiModuleInfo.chosenOptimization = index;
    const auto &optimization = App::data.aiModuleInfo.optimizations[index];
    infoTableWidget->setText(optimization.table);

    featuresListWidget->blockSignals(true);
    for (int i = 0; i < featuresListWidget->count(); ++i) {
        auto listItem = featuresListWidget->item(i);
        listItem->setCheckState(optimization.features[listItem->text()] ? Qt::Checked : Qt::Unchecked);
    }
    featuresListWidget->blockSignals(false);

    channelsWidget->setChannels(optimization.sensors);
}

void ChannelsFeaturesStageWidget::setFromProject() {
    setOptimizations();
    setCurrentOptimization(App::data.aiModuleInfo.chosenOptimization);
    presetsWidget->setCurrentIndex(App::data.aiModuleInfo.chosenOptimization);
}
