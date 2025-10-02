#pragma once

#include <QWidget>
#include <QButtonGroup>
#include <QComboBox>
#include <QTextEdit>

#include "DatasetsTableModel.h"

class PrepareStageWidget : public QWidget {
    QButtonGroup *recognitionTypeButtons = nullptr;
    QComboBox *optimisationMethodWidget = nullptr;
    QComboBox *modelTypeWidget = nullptr;
    QComboBox *n_componentsWidget = nullptr;
    QLineEdit *unknownThresholdWidget = nullptr;
    QLineEdit *windowWidget = nullptr;
    QTextEdit *datasetsInfoWidget = nullptr;
    DatasetsTableModel *datasetsTableModel = nullptr;

    void setFromProject();
    void preprocessDatasets();

protected:
    void hideEvent(QHideEvent *event) override;

public:
    explicit PrepareStageWidget(QWidget *parent = nullptr);
};