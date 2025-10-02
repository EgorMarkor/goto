#pragma once

#include <QProcess>
#include <QList>
#include <QString>
#include <QJsonObject>
#include <QElapsedTimer>

#include "constants.h"
#include "Pages/AIModule/AIModuleConfigTemplates.h"

struct AIModuleInfo {
    static constexpr char jsonFileName[] = "AIModule_Info.json";

    QProcess *currentProcess = nullptr;
    QElapsedTimer processTimer;
    QString outputFolder = "";
    int tracebacksCount = 0;
    bool xgBoostErrorPresented = false;
    bool takenFromHash = false;

    enum RecognitionType {
        Binary,
        Multiclass
    };
    RecognitionType recognitionType = Multiclass;
    QString optimisationMethod = "greedy_inclusion_optimization";
    QString lookupTablePath = "";
    QString optimizationReportPath = "";
    QString binaryModelPath = "";
    QString multiModelPath = "";
    QString datasetToRecognize = "";
    QString modelType = "BasicLDAModel";
    int n_components = 2;
    double unknownThreshold = 0.6;
    int window = 150;
    int window_gas_l = 15;
    int window_gas_r = 7;
    int window_air = 35;
    int threshold = 3;
    QString gasLabel = "Gas";
    double correctedUnknownThreshold = 0.6;

    struct Dataset {
        QString folderPath;
        bool isTrain = false;
        bool isTest = false;
        bool isValidation = false;
        bool isDisabled = true;

        bool operator==(const QString &other) const;
    };
    enum SourceType {
        Train,
        Test,
        Validation
    };
    QList<Dataset> datasets;
    bool isDatasetsPreprocessed = false;

    QVector<QString> gasLabels;

    struct OptimizationItem {
        QString name;
        QString table;
        QVector<bool> sensors;
        QMap<QString, bool> features;

        OptimizationItem();
    };
    QList<OptimizationItem> optimizations;
    int chosenOptimization = 0;

    enum ModelType {
        BinaryModel = 0,
        BasicLDAModel,
        CombinedLDAGPModel
    };

    class ModelItem {
    protected:
        struct ModelKey {
            ModelType type;
            int n_components;

            bool operator<(const ModelKey& other) const;
            bool operator==(const ModelKey& other) const;
        };

    public:
        QString name = "Unnamed model";
        QString creationDate;
        double unknownThreshold;
        int window;
        QList<Dataset> datasets;
        QVector<bool> sensors;
        QMap<QString, bool> features;
        QVector<QString> gasLabels;

        int n_components;
        ModelType modelTypeIndex = BinaryModel;
        bool useFakeWindow = false;
        QString descriptionText;

        QMap<ModelKey, QString> modelsFilePaths;

        void generateDescriptionText();

        QString getModelPath(ModelType type) const;
        QString getCurrentModelPath() const;
        void setModelPath(ModelType type, int components, const QString& path);
    };
    QList<ModelItem> models;
    int chosenModel = -1;

    AIModuleInfo();

    QJsonObject getJson() const;
    void loadFromJson(const QJsonObject &json);

    QJsonArray getDatasets() const;
    QJsonArray getSources(SourceType sourceType) const;
    void preprocessDatasets();
    QString createJsonConfig(AIModuleConfigTemplates::Types type);
    bool validateJsonConfig(AIModuleConfigTemplates::Types type);
    bool startProcess(AIModuleConfigTemplates::Types type, const std::function<void()> &endFunction);
    void processStage(AIModuleConfigTemplates::Types stage, const std::function<void()> &nextStageCallback);
    bool isProcessedCorrectly(int exitCode, QProcess::ExitStatus exitStatus) const;
    void parseOptimizationReport();
    void clearOptimizations();
    ModelItem &addBinaryModel();
    ModelItem *getBinaryModelFromProcess();
    ModelItem &getCurrentModel();

private:
    QJsonArray createDatasetsArray() const;
    QJsonArray createOptimizationsArray() const;
    QJsonArray createModelsArray() const;

    void readOptimizationsFromJson(const QJsonArray &array);
    void readModelsFromJson(const QJsonArray &array);
};