#pragma once

#include <QWidget>
#include <QListWidget>
#include <QTextEdit>
#include <QComboBox>
#include <QPushButton>

#include "Widgets/ToggleButton.h"
#include "Widgets/ConfirmButton.h"
#include "Data/AIModuleInfo.h"

class TrainingStageWidget : public QWidget {
    QListWidget *modelsListWidget = nullptr;
    QTextEdit *modelDescriptionWidget = nullptr;
    QComboBox *n_componentsWidget = nullptr;
    QComboBox *modelTypeWidget = nullptr;
    ToggleButton *fakeWindowButton = nullptr;
    ConfirmButton *deleteButton = nullptr;

    void updateNComponentsWidget(AIModuleInfo::ModelItem &modelItem);

    void setFromProject();

public:
    explicit TrainingStageWidget(QWidget *parent = nullptr);

    void setCurrentModel(int index);
};