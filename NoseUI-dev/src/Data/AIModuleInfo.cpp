#include "AIModuleInfo.h"

#include <unordered_set>

#include <QJsonArray>
#include <QCryptographicHash>
#include <QOperatingSystemVersion>

#include "App.h"
#include "Misc/Tools.h"
#include "Pages/AIModule/AIModuleConfigTemplates.h"

bool AIModuleInfo::Dataset::operator==(const QString& other) const {
    return folderPath == other;
}

AIModuleInfo::OptimizationItem::OptimizationItem() {
    sensors.resize(CHANNELS_COUNT, false);
    for (const auto &feature: AIModuleConfigTemplates::featuresList) {
        features[feature] = false;
    }
}

AIModuleInfo::AIModuleInfo() {
    auto &customChoose = optimizations.emplace_back();
    customChoose.name = "Custom";
}

QJsonObject AIModuleInfo::getJson() const {
    QJsonObject json;
    json["recognitionType"] = recognitionType;
    json["optimisationMethod"] = optimisationMethod;
    json["lookupTablePath"] = lookupTablePath;
    json["optimizationReportPath"] = optimizationReportPath;
    json["binaryModelPath"] = binaryModelPath;
    json["multiModelPath"] = multiModelPath;
    json["datasetToRecognize"] = datasetToRecognize;
    json["modelType"] = modelType;
    json["n_components"] = n_components;
    json["unknownThreshold"] = unknownThreshold;
    json["window"] = window;
    json["window_gas_l"] = window_gas_l;
    json["window_gas_r"] = window_gas_r;
    json["window_air"] = window_air;
    json["threshold"] = threshold;
    json["gasLabel"] = gasLabel;
    json["correctedUnknownThreshold"] = correctedUnknownThreshold;

    json["datasets"] = createDatasetsArray();

    json["optimizationsArray"] = createOptimizationsArray();
    json["chosenOptimization"] = chosenOptimization;

    json["models"] = createModelsArray();
    json["chosenModel"] = chosenModel;

    return json;
}

QList<AIModuleInfo::Dataset> readDatasetsFromJson(const QJsonArray &array) {
    QList<AIModuleInfo::Dataset> datasets;
    for (const auto &arrayEntry: array) {
        auto &dataset = datasets.emplace_back();
        QJsonObject datasetObject = arrayEntry.toObject();
        dataset.folderPath = datasetObject["folderPath"].toString();
        dataset.isTrain = datasetObject["isTrain"].toBool();
        dataset.isTest = datasetObject["isTest"].toBool();
        dataset.isValidation = datasetObject["isValidation"].toBool();
        dataset.isDisabled = datasetObject["isDisabled"].toBool();
    }
    return datasets;
}

QList<bool> readSensorsFromJson(const QJsonArray &array) {
    QList<bool> sensors;
    for (const auto &sensorValue: array) {
        sensors.append(sensorValue.toBool());
    }
    return sensors;
}

QMap<QString, bool> readFeaturesFromJson(const QJsonObject &obj) {
    QMap<QString, bool> features;
    for (auto it = obj.constBegin(); it != obj.constEnd(); ++it) {
        features.insert(it.key(), it.value().toBool());
    }
    return features;
}

void AIModuleInfo::loadFromJson(const QJsonObject &json) {
    if (json.empty()) {
        return;
    }

    recognitionType = static_cast<RecognitionType>(json["recognitionType"].toInt());
    optimisationMethod = json["optimisationMethod"].toString();
    lookupTablePath = json["lookupTablePath"].toString();
    optimizationReportPath = json["optimizationReportPath"].toString();
    binaryModelPath = json["binaryModelPath"].toString();
    multiModelPath = json["multiModelPath"].toString();
    datasetToRecognize = json["datasetToRecognize"].toString();
    if (json.contains("modelType")) {
        modelType = json["modelType"].toString();
    }
    if (json.contains("n_components")) {
        n_components = json["n_components"].toInt();
    }
    if (json.contains("unknownThreshold")) {
        unknownThreshold = json["unknownThreshold"].toDouble();
    }
    if (json.contains("window")) {
        window = json["window"].toInt();
    }
    if (json.contains("window_gas_l")) {
        window_gas_l = json["window_gas_l"].toInt();
    }
    if (json.contains("window_gas_r")) {
        window_gas_r = json["window_gas_r"].toInt();
    }
    if (json.contains("window_air")) {
        window_air = json["window_air"].toInt();
    }
    if (json.contains("threshold")) {
        threshold = json["threshold"].toInt();
    }
    if (json.contains("gasLabel")) {
        gasLabel = json["gasLabel"].toString();
    }
    if (json.contains("correctedUnknownThreshold")) {
        correctedUnknownThreshold = json["correctedUnknownThreshold"].toDouble();
    }

    datasets = readDatasetsFromJson(json["datasets"].toArray());

    readOptimizationsFromJson(json["optimizationsArray"].toArray());
    chosenOptimization = json["chosenOptimization"].toInt();

    readModelsFromJson(json["models"].toArray());
    chosenModel = json["chosenModel"].toInt();
}

QJsonArray AIModuleInfo::createDatasetsArray() const {
    QJsonArray array;
    for (const auto &dataset: datasets) {
        QJsonObject entry;
        entry["folderPath"] = dataset.folderPath;
        entry["isTrain"] = dataset.isTrain;
        entry["isTest"] = dataset.isTest;
        entry["isValidation"] = dataset.isValidation;
        entry["isDisabled"] = dataset.isDisabled;
        array.append(entry);
    }
    return array;
}

QJsonArray AIModuleInfo::createOptimizationsArray() const {
    QJsonArray array;
    for (const auto &optimization: optimizations) {
        QJsonObject entry;
        entry["name"] = optimization.name;
        entry["table"] = optimization.table;
        QJsonArray sensorsArray;
        for (const auto &sensor: optimization.sensors) {
            sensorsArray.append(sensor);
        }
        entry["sensors"] = sensorsArray;
        QJsonObject featuresObject;
        for (auto it = optimization.features.cbegin(); it != optimization.features.cend(); ++it) {
            featuresObject[it.key()] = it.value();
        }
        entry["features"] = featuresObject;
        array.append(entry);
    }
    return array;
}

QJsonArray AIModuleInfo::createModelsArray() const {
    QJsonArray array;
    for (const auto &model: models) {
        QJsonObject modelObj;
        modelObj["name"] = model.name;
        modelObj["creationDate"] = model.creationDate;
        modelObj["unknownThreshold"] = model.unknownThreshold;
        modelObj["window"] = model.window;
        QJsonArray modelDatasetsArray;
        for (const auto &dataset: model.datasets) {
            QJsonObject datasetObj;
            datasetObj["folderPath"] = dataset.folderPath;
            datasetObj["isTrain"] = dataset.isTrain;
            datasetObj["isTest"] = dataset.isTest;
            datasetObj["isValidation"] = dataset.isValidation;
            datasetObj["isDisabled"] = dataset.isDisabled;
            modelDatasetsArray.append(datasetObj);
        }
        modelObj["datasets"] = modelDatasetsArray;
        QJsonArray modelSensorsArray;
        for (bool sensor: model.sensors) {
            modelSensorsArray.append(sensor);
        }
        modelObj["sensors"] = modelSensorsArray;
        QJsonObject modelFeaturesObject;
        for (auto it = model.features.cbegin(); it != model.features.cend(); ++it) {
            modelFeaturesObject[it.key()] = it.value();
        }
        QJsonArray gasLabelsArray;
        for (const auto &gasLabelEntry: model.gasLabels) {
            gasLabelsArray.append(gasLabelEntry);
        }
        modelObj["gasLabels"] = gasLabelsArray;
        modelObj["features"] = modelFeaturesObject;
        QJsonArray modelsFilePathsArray;
        for (auto it = model.modelsFilePaths.begin(); it != model.modelsFilePaths.end(); ++it) {
            QJsonObject entry;
            entry["type"] = static_cast<int>(it.key().type);
            entry["n_components"] = it.key().n_components;
            entry["path"] = it.value();
            modelsFilePathsArray.append(entry);
        }
        modelObj["modelsFilePaths"] = modelsFilePathsArray;
        modelObj["modelTypeIndex"] = model.modelTypeIndex;
        modelObj["n_components"] = model.n_components;
        modelObj["useFakeWindow"] = model.useFakeWindow;
        array.append(modelObj);
    }
    return array;
}

void AIModuleInfo::readOptimizationsFromJson(const QJsonArray &array) {
    optimizations.clear();
    for (const auto &arrayEntry: array) {
        auto &optimization = optimizations.emplace_back();
        QJsonObject optimizationObject = arrayEntry.toObject();
        optimization.name = optimizationObject["name"].toString();
        optimization.table = optimizationObject["table"].toString();
        optimization.sensors = readSensorsFromJson(optimizationObject["sensors"].toArray());
        optimization.features = readFeaturesFromJson(optimizationObject["features"].toObject());
    }
}

void AIModuleInfo::readModelsFromJson(const QJsonArray &array) {
    models.clear();
    for (const auto &arrayEntry: array) {
        auto &model = models.emplace_back();
        QJsonObject modelObject = arrayEntry.toObject();
        model.name = modelObject["name"].toString();
        model.creationDate = modelObject["creationDate"].toString();
        model.unknownThreshold = modelObject["unknownThreshold"].toDouble();
        model.window = modelObject["window"].toInt();
        model.datasets = readDatasetsFromJson(modelObject["datasets"].toArray());
        model.sensors = readSensorsFromJson(modelObject["sensors"].toArray());
        model.features = readFeaturesFromJson(modelObject["features"].toObject());
        for (const auto &gasLabelEntry: modelObject["gasLabels"].toArray()) {
            model.gasLabels.append(gasLabelEntry.toString());
        }
        const auto modelsFilePathsArray = modelObject["modelsFilePaths"].toArray();
        for (const auto &entryVal: modelsFilePathsArray) {
            const auto entry = entryVal.toObject();
            const auto type = static_cast<ModelType>(entry["type"].toInt());
            model.setModelPath(type, entry["n_components"].toInt(), entry["path"].toString());
        }
        model.modelTypeIndex = static_cast<ModelType>(modelObject["modelTypeIndex"].toInt());
        model.n_components = modelObject["n_components"].toInt();
        model.useFakeWindow = modelObject["useFakeWindow"].toBool();

        model.generateDescriptionText();
    }
}

QJsonArray AIModuleInfo::getDatasets() const {
    QJsonArray datasetsList;
    for (const auto &dataset: datasets) {
        if (!dataset.isDisabled) {
            datasetsList.push_back(dataset.folderPath);
        }
    }
    return datasetsList;
}

QJsonArray AIModuleInfo::getSources(SourceType sourceType) const {
    QJsonArray sources;
    int disabledCount = 0;
    for (int i = 0; i < datasets.size(); ++i) {
        if (datasets[i].isDisabled) {
            disabledCount++;
            continue;
        }

        switch (sourceType) {
            case SourceType::Train:
                if (datasets[i].isTrain) {
                    sources.push_back(i - disabledCount);
                }
                break;
            case SourceType::Test:
                if (datasets[i].isTest) {
                    sources.push_back(i - disabledCount);
                }
                break;
            case SourceType::Validation:
                if (datasets[i].isValidation) {
                    sources.push_back(i - disabledCount);
                }
                break;
        }
    }
    return sources;
}

void AIModuleInfo::preprocessDatasets() {
    std::unordered_set<QString> uniqueGases;
    for (const auto &dataset: datasets) {
        if (dataset.isDisabled) {
            continue;
        }

        QDir dir(dataset.folderPath);
        dir.setNameFilters({"*.srs"});
        dir.setFilter(QDir::Files);
        for (const QString &fileName: dir.entryList()) {
            QString filePath = dir.filePath(fileName);
            QFile file(filePath);
            if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
                App::logWidget->addMessage("AI Module", filePath + " can't be open");
                continue;
            }

            QTextStream in(&file);
            while (!in.atEnd()) {
                const auto line = in.readLine().trimmed();
                if (line.endsWith("Gas_name_fixed")) {
                    break;
                }
            }
            while (!in.atEnd()) {
                const auto line = in.readLine().trimmed();
                const auto lastDelimiterIndex = line.lastIndexOf('\t');
                if (lastDelimiterIndex != -1) {
                    const auto gasName = line.mid(lastDelimiterIndex + 1);
                    uniqueGases.insert(gasName);
                }
            }
        }
    }

    gasLabels.clear();
    for (const auto &gasName: uniqueGases) {
        gasLabels.append(gasName);
    }

    isDatasetsPreprocessed = true;
}

void setupFeaturesExtractor(QJsonObject &json, const QString &featuresKey) {
    QJsonArray selectedIndexes;
    for (int i = 1; i <= CHANNELS_COUNT; ++i) {
        selectedIndexes.append(i);
    }
    json["selected_indexes"] = selectedIndexes;

    if (featuresKey.isEmpty()) {
        return;
    }

    QJsonArray selectedFeatures;
    for (const auto &feature : AIModuleConfigTemplates::featuresList) {
        selectedFeatures.append(feature);
    }
    json[featuresKey] = selectedFeatures;
}

void setupFeaturesExtractorFromOptimization(QJsonObject &json, AIModuleInfo::OptimizationItem &optimization, const QString &featuresKey) {
    QJsonArray selectedIndexes;
    for (int i = 0; i < CHANNELS_COUNT; ++i) {
        if (optimization.sensors[i]) {
            selectedIndexes.append(i + 1);
        }
    }
    json["selected_indexes"] = selectedIndexes;

    if (featuresKey.isEmpty()) {
        return;
    }

    QJsonArray selectedFeatures;
    for (const auto &feature : AIModuleConfigTemplates::featuresList) {
        if (optimization.features[feature]) {
            selectedFeatures.append(feature);
        }
    }
    json[featuresKey] = selectedFeatures;
}

void setupGasLabelsFromArray(QJsonObject& json, const QVector<QString> &gasLabels, bool isMulti) {
    QJsonArray gasLabelsArray;
    gasLabelsArray.append(QJsonArray({"Air", QJsonArray({"dry_air"})}));
    if (isMulti) {
        for (const auto &gasName: gasLabels) {
            if (gasName != "dry_air") {
                gasLabelsArray.append(QJsonArray({gasName, QJsonArray({gasName})}));
            }
        }
    } else {
        QJsonArray gasesArray;
        for (const auto &gasName: gasLabels) {
            if (gasName != "dry_air") {
                gasesArray.append(gasName);
            }
        }
        gasLabelsArray.append(QJsonArray({App::data.aiModuleInfo.gasLabel, gasesArray}));
    }
    json["gas_labels"] = gasLabelsArray;
}

void setupSegModelParams(QJsonObject& json, int window) {
    QJsonObject params;
    params["W"] = window;
    json["seg_model_params"] = params;
}

QString AIModuleInfo::createJsonConfig(AIModuleConfigTemplates::Types type) {
    QString fileName = getNoseUIFolder() + "temp.json";
    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        return {"Error: can't open file."};
    }

    QJsonObject json = AIModuleConfigTemplates::configs[type];
    json["data"] = getDatasets();
    if (json.contains("train_sources")) {
        json["train_sources"] = getSources(Train);
    }
    if (json.contains("test_sources")) {
        json["test_sources"] = getSources(Test);
    }
    if (json.contains("validation_sources")) {
        json["validation_sources"] = getSources(Validation);
    }

    //always similar part
    json["gas_label_field"] = "Gas_name_fixed";

    switch (type) {
        case AIModuleConfigTemplates::OptGreedy: {
            outputFolder = App::data.userSettings.projectDir.absolutePath() + "/Optimizations/";

            auto paramsObject = json["feature_extractor_params"].toObject();
            setupFeaturesExtractor(paramsObject, "selected_features");
            paramsObject["lookup_table_path"] = lookupTablePath;
            json["feature_extractor_params"] = paramsObject;
            json["parameters_optimization"] = optimisationMethod;

            setupGasLabelsFromArray(json, gasLabels, false);

            break;
        }

        case AIModuleConfigTemplates::OptGreedyMulticlass: {
            outputFolder = App::data.userSettings.projectDir.absolutePath() + "/Optimizations/";

            auto paramsObject = json["feature_extractor_params"].toObject();
            setupFeaturesExtractor(paramsObject, "selected_features");
            paramsObject["lookup_table_path"] = lookupTablePath;
            json["feature_extractor_params"] = paramsObject;
            json["parameters_optimization"] = optimisationMethod;

            setupGasLabelsFromArray(json, gasLabels, true);
            setupSegModelParams(json, window);

            break;
        }

        case AIModuleConfigTemplates::LookupTable: {
            outputFolder = App::data.userSettings.projectDir.absolutePath() + "/LookupTables/";

            auto paramsObject = json["feature_extractor_params"].toObject();
            setupFeaturesExtractor(paramsObject, "features_to_compute");
            json["feature_extractor_params"] = paramsObject;

            setupGasLabelsFromArray(json, gasLabels, false);
            setupSegModelParams(json, window);

            break;
        }

        case AIModuleConfigTemplates::LookupTableMixed: {
            outputFolder = App::data.userSettings.projectDir.absolutePath() + "/LookupTables/";

            auto paramsObject = json["feature_extractor_params"].toObject();
            setupFeaturesExtractor(paramsObject, "features_to_compute");
            json["feature_extractor_params"] = paramsObject;

            setupGasLabelsFromArray(json, gasLabels, true);
            setupSegModelParams(json, window);

            break;
        }

        case AIModuleConfigTemplates::Binary: {
            outputFolder = App::data.userSettings.projectDir.absolutePath() + "/Models/";

            auto paramsObject = json["feature_extractor_params"].toObject();
            setupFeaturesExtractorFromOptimization(paramsObject, optimizations[chosenOptimization], "features_to_compute");
            json["feature_extractor_params"] = paramsObject;

            setupGasLabelsFromArray(json, gasLabels, false);
            setupSegModelParams(json, window);

            break;
        }

        case AIModuleConfigTemplates::BinaryLookup: {
            outputFolder = App::data.userSettings.projectDir.absolutePath() + "/Models/";

            auto paramsObject = json["feature_extractor_params"].toObject();
            setupFeaturesExtractorFromOptimization(paramsObject, optimizations[chosenOptimization], "features_to_compute");
            paramsObject["lookup_table_path"] = lookupTablePath;
            json["feature_extractor_params"] = paramsObject;

            setupGasLabelsFromArray(json, gasLabels, false);
            setupSegModelParams(json, window);

            break;
        }

        case AIModuleConfigTemplates::BaseMulti: {
            outputFolder = App::data.userSettings.projectDir.absolutePath() + "/Models/";

            auto paramsObject = json["feature_extractor_params"].toObject();
            setupFeaturesExtractor(paramsObject, "");
            json["feature_extractor_params"] = paramsObject;

            setupGasLabelsFromArray(json, gasLabels, true);
            json["model"] = modelType;
            if (modelType == "BasicLDAModel") {
                json["model_params"] = QJsonObject({{"n_components",     gasLabels.size() > 3 ? n_components : 1}});
            } else {
                json["model_params"] = QJsonObject({{"n_components",     gasLabels.size() > 3 ? n_components : 1},
                                                    {"unknown_threshold", unknownThreshold}});
            }

            break;
        }

        case AIModuleConfigTemplates::MultiStage: {
            outputFolder = getNoseUIFolder() + "temp";

            auto datasetPath = datasetToRecognize;
            if (App::boardData.commands.start) {
                datasetPath = getNoseUIFolder() + "temp_recognition";
            }
            QDir dir(datasetPath);
            if (!dir.exists(datasetPath)) {
                return {"Error: dataset folder don't exist " + datasetPath};
            }
            QJsonArray datasetArray;
            datasetArray.append(datasetPath);
            json["data"] = datasetArray;
            QJsonArray sourcesArray;
            sourcesArray.append(0);
            json["test_sources"] = sourcesArray;
            if (chosenModel == -1) {
                return {"Error: model not chosen."};
            }

            const auto &model = models[chosenModel];
            auto multistagedObj = json["multistaged"].toObject();
            const auto &currentModelBinaryPath = model.getModelPath(BinaryModel);
            if (!QFile::exists(currentModelBinaryPath)) {
                return {"Error: binary model don't exist " + currentModelBinaryPath};
            }
            multistagedObj["binary_model_path"] = currentModelBinaryPath;

            const auto &currentModelMultiPath = model.getCurrentModelPath();
            if (!QFile::exists(currentModelMultiPath)) {
                return {"Error: multi model don't exist " + currentModelMultiPath};
            }
            multistagedObj["multi_model_path"] = currentModelMultiPath;

            multistagedObj["window_gas_l"] = window_gas_l;
            multistagedObj["window_gas_r"] = window_gas_r;
            multistagedObj["window_air"] = window_air;
            multistagedObj["threshold"] = threshold;
            if (model.modelTypeIndex == AIModuleInfo::CombinedLDAGPModel) {
                multistagedObj["unknown_threshold"] = correctedUnknownThreshold;
            }

            json["multistaged"] = multistagedObj;
            json["use_fake_window"] = model.useFakeWindow;

            setupGasLabelsFromArray(json, model.gasLabels, true);
            setupSegModelParams(json, model.window);

//            json["save_svg"] = App::boardData.commands.start ? "No" : "Yes";
//            json["save_dot_plot"] = App::boardData.commands.start ? "No" : "Yes";
//            json["save_report"] = App::boardData.commands.start ? "No" : "Yes";
            json["save_svg"] = "No"; //TODO: TEMP
            json["save_dot_plot"] = "No"; //TODO: TEMP
            json["save_report"] = "No"; //TODO: TEMP

            break;
        }
        case AIModuleConfigTemplates::SingleStage: {
            outputFolder = getNoseUIFolder() + "temp";

            auto datasetPath = datasetToRecognize;
            if (App::boardData.commands.start) {
                datasetPath = getNoseUIFolder() + "temp_recognition";
            }
            QDir dir(datasetPath);
            if (!dir.exists(datasetPath)) {
                return {"Error: dataset folder don't exist " + datasetPath};
            }
            QJsonArray datasetArray;
            datasetArray.append(datasetPath);
            json["data"] = datasetArray;
            QJsonArray sourcesArray;
            sourcesArray.append(0);
            json["test_sources"] = sourcesArray;
            if (chosenModel == -1) {
                return {"Error: model not chosen."};
            }

            const auto &model = models[chosenModel];
            auto singlestagedObj = json["singlestaged"].toObject();
            const auto &currentModelBinaryPath = model.getModelPath(BinaryModel);
            if (!QFile::exists(currentModelBinaryPath)) {
                return {"Error: binary model don't exist " + currentModelBinaryPath};
            }
            singlestagedObj["model_path"] = currentModelBinaryPath;

            json["singlestaged"] = singlestagedObj;
            json["use_fake_window"] = model.useFakeWindow;

            setupGasLabelsFromArray(json, model.gasLabels, false);
            setupSegModelParams(json, model.window);

            json["save_svg"] = App::boardData.commands.start ? "No" : "Yes";
            json["save_dot_plot"] = App::boardData.commands.start ? "No" : "Yes";

            break;
        }

        case AIModuleConfigTemplates::OptFullFixedChannels:
            outputFolder = getNoseUIFolder() + "temp";
            break;
    }

    QJsonDocument doc(json);
    file.write(doc.toJson());

    if (!outputFolder.endsWith("temp")) {
        outputFolder += QCryptographicHash::hash(doc.toJson(QJsonDocument::Compact), QCryptographicHash::Sha256).toHex();
    }

    return fileName;
}

bool AIModuleInfo::validateJsonConfig(AIModuleConfigTemplates::Types type) {
    switch (type) {
        case AIModuleConfigTemplates::OptGreedy:
        case AIModuleConfigTemplates::OptGreedyMulticlass:
            optimizationReportPath = outputFolder + "/optimization_report.txt";
            return QFile::exists(optimizationReportPath);

        case AIModuleConfigTemplates::LookupTable:
        case AIModuleConfigTemplates::LookupTableMixed:
            lookupTablePath = outputFolder + "/lookup_table.csv";
            return QFile::exists(lookupTablePath);

        case AIModuleConfigTemplates::Binary:
        case AIModuleConfigTemplates::BinaryLookup:
            binaryModelPath = outputFolder + "/trained_model.pkl";
            return QFile::exists(binaryModelPath);

        case AIModuleConfigTemplates::BaseMulti:
            multiModelPath = outputFolder + "/trained_model.pkl";
            return QFile::exists(multiModelPath);

        case AIModuleConfigTemplates::MultiStage:
        case AIModuleConfigTemplates::SingleStage:
        case AIModuleConfigTemplates::OptFullFixedChannels:
            return false;
    }

    return false;
}

bool AIModuleInfo::startProcess(AIModuleConfigTemplates::Types type, const std::function<void()> &endFunction) {
    takenFromHash = false;
    if (currentProcess) {
        if (currentProcess->state() != QProcess::NotRunning) { //TODO: bad condition
            App::logWidget->addMessage("Error starting App::aiModuleProcess", "Process already started");
            return false;
        }
    }

    if (App::data.userSettings.aiModulePath.isEmpty()) {
        App::logWidget->addMessage("Error starting App::aiModuleProcess", "AI module path is empty");
        return false;
    }

    const auto configFilePath = createJsonConfig(type);
    if (configFilePath.startsWith("Error: ")) {
        App::logWidget->addMessage("Error starting App::aiModuleProcess", "Can't create config. " + configFilePath);
        return false;
    }

    if (validateJsonConfig(type)) {
        takenFromHash = true;
        App::logWidget->addMessage("AI Module", AIModuleConfigTemplates::typesString[type] + " stage exist in hash");
        endFunction();
        return true;
    }

    QDir dir(outputFolder);
    if (!dir.exists()) {
        if (!dir.mkpath(outputFolder)) {
            App::logWidget->addMessage("Error starting App::aiModuleProcess", "Can't create output folder: " + outputFolder);
            return false;
        }
    } else {
        dir.setFilter(QDir::AllEntries | QDir::NoDotAndDotDot);
        const auto entryList = dir.entryList();
        for (const auto &entry: entryList) {
            dir.remove(entry);
        }
    }

    QString venvPath;
    QStringList arguments;
    QString command;
    const QStringList aiModuleArguments = {"--config", configFilePath,
                                           "--label", outputFolder};
    const auto &aiModulePath = App::data.userSettings.aiModulePath;
    if (aiModulePath.endsWith(".py")) {
        venvPath = aiModulePath.split("/en_pipeline.py")[0] + "/venv";
        if (QOperatingSystemVersion::currentType() == QOperatingSystemVersion::Windows) {
            command = "cmd.exe";
            arguments << "/C" << "call" << (venvPath + "/Scripts/activate.bat") << "&&" << "python" << aiModulePath << aiModuleArguments;
        } else {
            command = "bash";
            arguments << "-c" << "source " + venvPath + "/bin/activate && python3 " + aiModulePath + ' ' + aiModuleArguments.join(' ');
        }
    } else {
        command = aiModulePath;
        arguments = aiModuleArguments;
    }

    if (currentProcess) {
        delete currentProcess;
    }
    currentProcess = new QProcess;
    tracebacksCount = 0;
    xgBoostErrorPresented = false;
    emit App::notifier.aiProcessAboutToStart(currentProcess);

    QObject::connect(currentProcess, &QProcess::finished, [this, endFunction, type](int exitCode, QProcess::ExitStatus exitStatus){
        App::logWidget->addMessage("AI Module", QString::asprintf("%.3f s", (double)processTimer.elapsed() / 1000.0));

        if (exitStatus == QProcess::ExitStatus::CrashExit) {
            App::logWidget->addMessage("AI Module", AIModuleConfigTemplates::typesString[type] + " stage crashed");
            return;
        }
        if (exitCode) {
            if (tracebacksCount > 1 || !xgBoostErrorPresented) {
                App::logWidget->addMessage("AI Module", AIModuleConfigTemplates::typesString[type] + " stage python crashed");
                return;
            }
        }
        endFunction();
    });

    processTimer.start();
    currentProcess->start(command, arguments);
    if (!currentProcess->waitForStarted()) {
        App::logWidget->addMessage("Error starting App::aiModuleProcess", currentProcess->errorString());
        return false;
    }

    App::logWidget->addMessage("AI Module", AIModuleConfigTemplates::typesString[type] + " stage started");

    return true;
}

void AIModuleInfo::processStage(AIModuleConfigTemplates::Types stage, const std::function<void()> &nextStageCallback) {
    int result = startProcess(stage, [stage, nextStageCallback]() {
        App::logWidget->addMessage("AI Module", AIModuleConfigTemplates::typesString[stage] + " stage finished");

        if (nextStageCallback) {
            nextStageCallback();
        }
    });

    if (!result) {
        App::logWidget->addMessage("AI Module", AIModuleConfigTemplates::typesString[stage] + " stage failed");
    }
}

bool AIModuleInfo::isProcessedCorrectly(int exitCode, QProcess::ExitStatus exitStatus) const {
    if (exitStatus == QProcess::ExitStatus::CrashExit) {
        return false;
    }
    if (exitCode) {
        if (tracebacksCount > 1 || !xgBoostErrorPresented) {
            return false;
        }
    }
    return true;
}

void AIModuleInfo::parseOptimizationReport() {
    QFile file(App::data.aiModuleInfo.optimizationReportPath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        App::logWidget->addMessage("AI Module", "Failed to open " + App::data.aiModuleInfo.optimizationReportPath);
        return;
    }

    clearOptimizations();

    QTextStream in(&file);
    static QRegularExpression regex("\\((.*?)\\)");
    while (!in.atEnd()) {
        const auto &line = in.readLine();
        if (line.contains('(') && line.contains('[')) {
            return;
        }

        if (line.count('(') == 2) {
            auto &optimization = optimizations.emplace_back();
            optimization.name = line.trimmed();

            auto it = regex.globalMatch(line);
            const auto &sensorsMatch = it.next().captured(1);
            const auto &sensorStrings = sensorsMatch.split(", ");
            for (auto sensor : sensorStrings) {
                if (sensor.contains(',')) {
                    sensor = sensor.split(',')[0];
                }
                optimization.sensors[sensor.toInt() - 1] = true;
            }

            const auto &featuresMatch = it.next().captured(1);
            const auto &featureStrings = featuresMatch.split(", ");
            for (QString feature : featureStrings) {
                feature = feature.trimmed();
                feature.remove('\'');
                feature.remove(',');
                optimization.features[feature] = true;
            }

            for (int i = 0; i < 10; i++) {
                in.readLine();
            }

            for (int i = 0; i < 8; i++) {
                optimization.table += in.readLine() + '\n';
            }
        }
    }
}

void AIModuleInfo::clearOptimizations() {
    for (auto i = optimizations.size() - 1; i > 0; i--) {
        optimizations.remove(i);
    }
}

void AIModuleInfo::ModelItem::generateDescriptionText() {
    QTextStream stream(&descriptionText);

    stream << "Creation Date: " << creationDate << "\n\n";

    stream << "Unknown threshold: " << unknownThreshold << "\n\n";
    stream << "Window: " << window << "\n\n";

    stream << "Gas labels:\n";
    for (const auto &gasLabelEntry: gasLabels) {
        stream << gasLabelEntry << '\n';
    }
    stream << '\n';

    bool hasTrain = false;
    bool hasTest = false;
    bool hasValidation = false;
    for (const auto &dataset: datasets) {
        if (!dataset.isDisabled) {
            if (dataset.isTrain)
                hasTrain = true;
            if (dataset.isTest)
                hasTest = true;
            if (dataset.isValidation)
                hasValidation = true;
        }
    }

    if (hasTrain) {
        stream << "Train Datasets:\n";
        for (const auto &dataset: datasets) {
            if (dataset.isTrain) {
                stream << dataset.folderPath << '\n';
            }
        }
        stream << '\n';
    }

    if (hasTest) {
        stream << "Test Datasets:\n";
        for (const auto &dataset: datasets) {
            if (dataset.isTest) {
                stream << dataset.folderPath << '\n';
            }
        }
        stream << '\n';
    }

    if (hasValidation) {
        stream << "Validation Datasets:\n";
        for (const auto &dataset: datasets) {
            if (dataset.isValidation) {
                stream << dataset.folderPath << '\n';
            }
        }
        stream << '\n';
    }

    stream << "Sensors:\n";
    for (int i = 0; i < sensors.size(); ++i) {
        if (sensors[i]) {
            stream << "Sensor " << i + 1 << '\n';
        }
    }
    stream << '\n';

    stream << "Features:\n";
    for (auto it = features.begin(); it != features.end(); ++it) {
        if (it.value()) {
            stream << it.key() << '\n';
        }
    }
    stream << '\n';
}

bool AIModuleInfo::ModelItem::ModelKey::operator<(const AIModuleInfo::ModelItem::ModelKey &other) const {
    return std::tie(type, n_components) < std::tie(other.type, other.n_components);
}

bool AIModuleInfo::ModelItem::ModelKey::operator==(const AIModuleInfo::ModelItem::ModelKey &other) const {
    return type == other.type && n_components == other.n_components;
}


QString AIModuleInfo::ModelItem::getModelPath(ModelType type) const {
    ModelKey key{type, type == BinaryModel ? 0 : n_components};
    return modelsFilePaths.value(key);
}

QString AIModuleInfo::ModelItem::getCurrentModelPath() const {
    return getModelPath(modelTypeIndex);
}

void AIModuleInfo::ModelItem::setModelPath(ModelType type, int components, const QString& path) {
    ModelKey key{type, components};
    modelsFilePaths[key] = path;
}

AIModuleInfo::ModelItem &AIModuleInfo::addBinaryModel() {
    auto &model = models.emplace_back();
    model.creationDate = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss");
    model.n_components = 0;
    model.unknownThreshold = unknownThreshold;
    model.window = window;
    model.features = optimizations[chosenOptimization].features;
    model.sensors = optimizations[chosenOptimization].sensors;
    model.datasets = datasets;
    model.setModelPath(BinaryModel, 0, binaryModelPath);
    model.gasLabels = gasLabels;

    model.generateDescriptionText();

    chosenModel = (int)models.size() - 1;

    return model;
}

AIModuleInfo::ModelItem *AIModuleInfo::getBinaryModelFromProcess() {
    if (takenFromHash) {
        for (int modelIndex = 0; modelIndex < models.size(); modelIndex++) {
            auto &modelItem = models[modelIndex];
            if (App::data.aiModuleInfo.binaryModelPath == modelItem.getModelPath(ModelType::BinaryModel)) {
                App::data.aiModuleInfo.chosenModel = modelIndex;
                return &modelItem;
            }
        }
    } else {
        return &addBinaryModel();
    }
    return nullptr;
}

AIModuleInfo::ModelItem &AIModuleInfo::getCurrentModel() {
    return models[chosenModel];
}