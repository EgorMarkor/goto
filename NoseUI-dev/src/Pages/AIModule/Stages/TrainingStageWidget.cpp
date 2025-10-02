#include "TrainingStageWidget.h"

#include <QStandardItemModel>

#include "App.h"
#include "Misc/WidgetsFactory.h"

TrainingStageWidget::TrainingStageWidget(QWidget *parent) : QWidget(parent) {
    auto trainModelButton = WidgetsFactory::getQPushButton("Train model");
    connect(trainModelButton, &QPushButton::released, [this]() {
//        App::data.aiModuleInfo.processStage(App::data.aiModuleInfo.chosenOptimization ? AIModuleConfigTemplates::BinaryLookup : AIModuleConfigTemplates::Binary, [this]() { //TODO: whats wrong with BinaryLookup?
        App::data.aiModuleInfo.processStage(AIModuleConfigTemplates::Binary, [this]() {
            AIModuleInfo::ModelItem *curModel = App::data.aiModuleInfo.getBinaryModelFromProcess();
            if (!App::data.aiModuleInfo.takenFromHash) {
                auto item = new QListWidgetItem(curModel->name);
                item->setFlags(item->flags() | Qt::ItemIsEditable);
                modelsListWidget->addItem(item);
            }

            if (App::data.aiModuleInfo.recognitionType != AIModuleInfo::RecognitionType::Multiclass) {
                modelsListWidget->setCurrentRow(App::data.aiModuleInfo.chosenModel);
                return;
            }

            App::data.aiModuleInfo.processStage(AIModuleConfigTemplates::BaseMulti, [this, curModel](){
                const auto modelTypeIndex = App::data.aiModuleInfo.modelType == "BasicLDAModel" ? AIModuleInfo::BasicLDAModel : AIModuleInfo::CombinedLDAGPModel;
                curModel->setModelPath(modelTypeIndex, App::data.aiModuleInfo.n_components, App::data.aiModuleInfo.multiModelPath);
                curModel->modelTypeIndex = modelTypeIndex;
                curModel->n_components = App::data.aiModuleInfo.n_components;
                if (modelsListWidget->currentRow() == App::data.aiModuleInfo.chosenModel) {
                    setCurrentModel(App::data.aiModuleInfo.chosenModel);
                } else {
                    modelsListWidget->setCurrentRow(App::data.aiModuleInfo.chosenModel);
                }
            });
        });
    });

    modelsListWidget = new QListWidget;
    modelsListWidget->setObjectName("MenuList");
    modelsListWidget->setFocusPolicy(Qt::NoFocus);
    modelsListWidget->setEditTriggers(QAbstractItemView::DoubleClicked);
    connect(modelsListWidget, &QListWidget::currentRowChanged, this, &TrainingStageWidget::setCurrentModel);
    connect(modelsListWidget, &QListWidget::itemChanged, [](QListWidgetItem *item){
        if (!item || App::data.aiModuleInfo.chosenModel == -1) {
            return;
        }

        App::data.aiModuleInfo.getCurrentModel().name = item->text();
    });

    modelDescriptionWidget = new QTextEdit;
    modelDescriptionWidget->setReadOnly(true);

    modelTypeWidget = WidgetsFactory::getQComboBox({"BinaryModel", "BasicLDAModel", "CombinedLDAGPModel"});
    connect(modelTypeWidget, &QComboBox::currentIndexChanged, [this](int index) {
        if (App::data.aiModuleInfo.chosenModel == -1) { //TODO: find better decision
            return;
        }

        App::data.aiModuleInfo.getCurrentModel().modelTypeIndex = static_cast<AIModuleInfo::ModelType>(index);

        updateNComponentsWidget(App::data.aiModuleInfo.getCurrentModel());
    });

    n_componentsWidget = WidgetsFactory::getQComboBox({"2", "3"});
    connect(n_componentsWidget, &QComboBox::currentIndexChanged, [](int index) {
        if (App::data.aiModuleInfo.chosenModel == -1) { //TODO: find better decision
            return;
        }

        App::data.aiModuleInfo.getCurrentModel().n_components = index + 2;
    });

    fakeWindowButton = WidgetsFactory::getToggleButton();
    connect(fakeWindowButton, &ToggleButton::toggled, [](bool isChecked) {
        if (App::data.aiModuleInfo.chosenModel == -1) { //TODO: find better decision
            return;
        }

        App::data.aiModuleInfo.getCurrentModel().useFakeWindow = isChecked;
    });

    deleteButton = new ConfirmButton("Delete model");
    connect(deleteButton, &ConfirmButton::confirmed, [this]() {
        auto currentItem = modelsListWidget->currentItem();
        if (!currentItem) {
            return;
        }

        const auto index = modelsListWidget->currentRow();
        const auto &modelToRemove = App::data.aiModuleInfo.models[index];
        for (const auto &modelFilePath: modelToRemove.modelsFilePaths.values()) {
            if (!modelFilePath.isEmpty()) {
                App::data.userSettings.removeSubDir(modelFilePath);
            }
        }

        App::data.aiModuleInfo.models.remove(index);

        modelsListWidget->blockSignals(true);
        delete currentItem;
        modelsListWidget->blockSignals(false);

        setCurrentModel(modelsListWidget->currentRow());
    });

    auto layout = WidgetsFactory::getLayout<QGridLayout>(this, Qt::AlignLeft | Qt::AlignTop, 0, 10);
    layout->addWidget(trainModelButton, 0, 0);
    layout->addWidget(WidgetsFactory::getHeader("Models", 1), 1, 0);
    layout->addWidget(WidgetsFactory::getHeader("Model description", 1), 1, 1, 1, 2);
    layout->addWidget(modelsListWidget, 2, 0, 2, 1);
    layout->addWidget(modelDescriptionWidget, 2, 1, 1, 2);
    layout->addWidget(WidgetsFactory::mergeWidgets<QHBoxLayout>({new QLabel("Model type: "), modelTypeWidget, new QLabel("n_components: "), n_componentsWidget, new QLabel("Use fake window: "), fakeWindowButton}), 3, 1);
    layout->addWidget(deleteButton, 3, 2);

    setFromProject();
    connect(&App::notifier, &Notifier::projectOpened, this, &TrainingStageWidget::setFromProject);
}

void TrainingStageWidget::setCurrentModel(int index) {
    App::data.aiModuleInfo.chosenModel = index;
    if (index == -1) {
        modelDescriptionWidget->setText("");
        modelTypeWidget->setEnabled(false);
        n_componentsWidget->setEnabled(false);
        fakeWindowButton->setChecked(false);
        fakeWindowButton->setEnabled(false);
        return;
    }

    auto &model = App::data.aiModuleInfo.getCurrentModel();
    modelDescriptionWidget->setText(model.descriptionText);

    auto modelComboBoxModel = qobject_cast<QStandardItemModel *>(modelTypeWidget->model());
    for (int typeIndex = 0; typeIndex <= AIModuleInfo::CombinedLDAGPModel; ++typeIndex) {
        auto type = static_cast<AIModuleInfo::ModelType>(typeIndex);
        bool hasAnyModel = std::any_of(model.modelsFilePaths.keyBegin(), model.modelsFilePaths.keyEnd(), [type](const auto &key) {
            return key.type == type;
        });

        modelComboBoxModel->item(typeIndex)->setEnabled(hasAnyModel);
    }

    modelTypeWidget->setCurrentIndex(model.modelTypeIndex);
    modelTypeWidget->setEnabled(true);

    updateNComponentsWidget(model);

    fakeWindowButton->setChecked(model.useFakeWindow);
    fakeWindowButton->setEnabled(true);
}

void TrainingStageWidget::updateNComponentsWidget(AIModuleInfo::ModelItem &modelItem) {
    if (modelItem.modelTypeIndex != AIModuleInfo::BinaryModel) {
        n_componentsWidget->setEnabled(true);

        auto n_componentsComboBoxModel = qobject_cast<QStandardItemModel *>(n_componentsWidget->model());
        for (int value = 3; value >= 2; --value) {
            bool hasAnyModel = std::any_of(modelItem.modelsFilePaths.keyBegin(), modelItem.modelsFilePaths.keyEnd(),[&](const auto &key) {
                return key.type == modelItem.modelTypeIndex && key.n_components == value;
            });
            n_componentsComboBoxModel->item(value - 2)->setEnabled(hasAnyModel);
            if (hasAnyModel) {
                n_componentsWidget->setCurrentIndex(value - 2);
            }
        }
    } else {
        n_componentsWidget->setEnabled(false);
    }
}

void TrainingStageWidget::setFromProject() {
    modelsListWidget->blockSignals(true);
    modelsListWidget->clear();
    for (const auto &model: App::data.aiModuleInfo.models) {
        auto item = new QListWidgetItem(model.name);
        item->setFlags(item->flags() | Qt::ItemIsEditable);
        modelsListWidget->addItem(item);
    }
    modelsListWidget->blockSignals(false);

    modelDescriptionWidget->clear();

    modelsListWidget->setCurrentRow(modelsListWidget->count() ? App::data.aiModuleInfo.chosenModel : -1);
}