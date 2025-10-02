#include "PrepareStageWidget.h"

#include <QButtonGroup>
#include <QRadioButton>
#include <QFileDialog>
#include <QTableView>
#include <QHeaderView>

#include "App.h"
#include "Misc/WidgetsFactory.h"
#include "Misc/Tools.h"

PrepareStageWidget::PrepareStageWidget(QWidget *parent) : QWidget(parent) {
    recognitionTypeButtons = new QButtonGroup;
    recognitionTypeButtons->addButton(new QRadioButton("Binary"), AIModuleInfo::RecognitionType::Binary);
    recognitionTypeButtons->addButton(new QRadioButton("Multiclass"), AIModuleInfo::RecognitionType::Multiclass);
    connect(recognitionTypeButtons, &QButtonGroup::buttonClicked, [this](QAbstractButton* button) {
        App::data.aiModuleInfo.recognitionType = static_cast<AIModuleInfo::RecognitionType>(recognitionTypeButtons->id(button));
        emit App::notifier.prepareStageChanged();
    });

    auto addDatasetsButton = WidgetsFactory::getQPushButton("Add datasets");
    auto clearDatasetsButton = WidgetsFactory::getQPushButton("Clear datasets");

    optimisationMethodWidget = WidgetsFactory::getQComboBox({"greedy_inclusion_optimization", "greedy_excluding_optimization", "full_search_optimization"});
    connect(optimisationMethodWidget, &QComboBox::currentTextChanged, [](const QString &text){
        App::data.aiModuleInfo.optimisationMethod = text;
        emit App::notifier.prepareStageChanged();
    });

    modelTypeWidget = WidgetsFactory::getQComboBox({"BasicLDAModel", "CombinedLDAGPModel"});
    modelTypeWidget->setCurrentText(App::data.aiModuleInfo.modelType);
    connect(modelTypeWidget, &QComboBox::currentTextChanged, [](const QString &text){
        App::data.aiModuleInfo.modelType = text;
    });

    n_componentsWidget = WidgetsFactory::getQComboBox({"2", "3"});
    n_componentsWidget->setCurrentIndex(App::data.aiModuleInfo.n_components - 2);
    connect(n_componentsWidget, &QComboBox::currentIndexChanged, [](int index) {
        App::data.aiModuleInfo.n_components = index + 2;
    });

    unknownThresholdWidget = WidgetsFactory::getQLineEdit();
    unknownThresholdWidget->setFixedWidth(40);
    auto unknownThresholdValidator = new QDoubleValidator(0.0, std::numeric_limits<double>::max(), 20);
    unknownThresholdWidget->setValidator(unknownThresholdValidator);
    unknownThresholdWidget->setText(QString::number(App::data.aiModuleInfo.unknownThreshold));
    connect(unknownThresholdWidget, &QLineEdit::textChanged, [](const QString &value) {
        App::data.aiModuleInfo.unknownThreshold = value.toDouble();
    });

    windowWidget = WidgetsFactory::getQLineEdit();
    windowWidget->setFixedWidth(40);
    auto windowWidgetValidator = new QIntValidator(0, std::numeric_limits<int>::max());
    windowWidget->setValidator(windowWidgetValidator);
    connect(windowWidget, &QLineEdit::textChanged, [](const QString &window) {
        App::data.aiModuleInfo.window = window.toInt();
        emit App::notifier.prepareStageChanged();
    });

    auto preprocessButton = WidgetsFactory::getQPushButton("Preprocess");
    connect(preprocessButton, &QPushButton::released, this, &PrepareStageWidget::preprocessDatasets);

    datasetsTableModel = new DatasetsTableModel;
    connect(datasetsTableModel, &DatasetsTableModel::layoutChanged, []() {
        emit App::notifier.prepareStageChanged();
    });
    connect(datasetsTableModel, &DatasetsTableModel::datasetsChanged, [this]() {
        datasetsInfoWidget->clear();
    });

    auto datasetsTableWidget = new QTableView;
    datasetsTableWidget->setObjectName("MeasureTable");
    datasetsTableWidget->setModel(datasetsTableModel);
    datasetsTableWidget->horizontalHeader()->setSectionsClickable(false);
    datasetsTableWidget->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeMode::ResizeToContents);
    datasetsTableWidget->verticalHeader()->setSectionsClickable(false);
    datasetsTableWidget->verticalHeader()->setSectionResizeMode(QHeaderView::ResizeMode::ResizeToContents);
    connect(addDatasetsButton, &QPushButton::released, [this]() {
        const QString datasetsDir = QFileDialog::getExistingDirectory(this, tr("Choose datasets directory"), QDir::homePath(),
                                                                      QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks);
        QDir dir(datasetsDir);
        dir.setFilter(QDir::Dirs | QDir::NoSymLinks | QDir::NoDotAndDotDot);
        for (const auto &folderName : dir.entryList()) {
            QString folderPath = dir.filePath(folderName);
            if (isFolderContainSrsFiles(folderPath)) {
                datasetsTableModel->addDataset(folderPath);
            }
        }
    });
    connect(clearDatasetsButton, &QPushButton::released, [this]() {
        datasetsTableModel->clear();
    });

    datasetsInfoWidget = new QTextEdit;
    datasetsInfoWidget->setReadOnly(true);

    auto layout = WidgetsFactory::getLayout<QGridLayout>(this, Qt::AlignLeft | Qt::AlignTop, 0, 10);
    layout->addWidget(WidgetsFactory::mergeWidgets<QHBoxLayout>({new QLabel("Classification mode: "), recognitionTypeButtons->button(0), recognitionTypeButtons->button(1)}), 0, 0);
//    layout->addWidget(WidgetsFactory::mergeWidgets<QHBoxLayout>({addDatasetsButton, clearDatasetsButton, nullptr, new QLabel("Optimisation method: "), optimisationMethodWidget, preprocessButton}), 1, 0, 1, 2); //TODO: decide what to do
    layout->addWidget(WidgetsFactory::mergeWidgets<QHBoxLayout>({addDatasetsButton, clearDatasetsButton,
                                                                 nullptr,
                                                                 new QLabel("Model type: "), modelTypeWidget,
                                                                 new QLabel("n_components: "), n_componentsWidget,
                                                                 new QLabel("Unknown threshold: "), unknownThresholdWidget,
                                                                 new QLabel("Window: "), windowWidget, preprocessButton}), 1, 0, 1, 2);
    layout->addWidget(datasetsTableWidget, 2, 0);
    layout->addWidget(datasetsInfoWidget, 2, 1);
    layout->setColumnStretch(0, 7);
    layout->setColumnStretch(1, 3);

    setFromProject();

    connect(&App::notifier, &Notifier::projectOpened, this, &PrepareStageWidget::setFromProject);
}

void PrepareStageWidget::setFromProject() {
    recognitionTypeButtons->blockSignals(true);
    recognitionTypeButtons->button(App::data.aiModuleInfo.recognitionType)->setChecked(true);
    recognitionTypeButtons->blockSignals(false);

    optimisationMethodWidget->blockSignals(true);
    optimisationMethodWidget->setCurrentText(App::data.aiModuleInfo.optimisationMethod);
    optimisationMethodWidget->blockSignals(false);

    windowWidget->blockSignals(true);
    windowWidget->setText(QString::number(App::data.aiModuleInfo.window));
    windowWidget->blockSignals(false);

    datasetsTableModel->reset();

    preprocessDatasets();
}

void PrepareStageWidget::preprocessDatasets() {
    App::data.aiModuleInfo.preprocessDatasets();

    QString text = "Gas labels:\n";
    QTextStream stream(&text);
    for (const auto &gasLabel: App::data.aiModuleInfo.gasLabels) {
        stream << gasLabel << '\n';
    }
    datasetsInfoWidget->setText(text);
}

void PrepareStageWidget::hideEvent(QHideEvent *event) {
    QWidget::hideEvent(event);

    if (App::data.aiModuleInfo.isDatasetsPreprocessed) {
        return;
    }

    preprocessDatasets();
}