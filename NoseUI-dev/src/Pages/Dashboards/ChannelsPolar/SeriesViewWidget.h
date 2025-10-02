#pragma once

#include <QPushButton>
#include <QCheckBox>
#include <QSpinBox>
#include <QLabel>

#include "SeriesView.h"
#include "Widgets/CustomWidget.h"

class SeriesViewWidget : public CustomWidget {
Q_OBJECT

public:
    SeriesView seriesView;
    QLineEdit *viewNameWidget = nullptr;
    QCheckBox *unlockDiapasonWidget = nullptr;
    QSpinBox *seriesLeftIndexWidget = nullptr;
    QSpinBox *seriesRightIndexWidget = nullptr;
    QPushButton *visibilityButton = nullptr;
    QPushButton *deleteButton = nullptr;
    QLabel *leftLabelLabel = nullptr;
    QLabel *leftLabelWidget = nullptr;
    QLabel *rightLabelLabel = nullptr;
    QLabel *rightLabelWidget = nullptr;
    QSpinBox *refIterationLeftWidget = nullptr;
    QLabel *refLeftLabelWidget = nullptr;
    QSpinBox *refIterationRightWidget = nullptr;
    QLabel *refRightLabelWidget = nullptr;

    explicit SeriesViewWidget(const QString &name = "", QWidget *parent = nullptr);

    void switchToDefaultView() const;

    void setViewMode(SeriesView::ViewMode viewMode);

signals:
    void seriesViewChangedName(SeriesView *seriesView);
    void seriesViewChanged(SeriesView *seriesView);
    void seriesViewRecalculated(SeriesView *seriesView, QAreaSeries* oldAreaSeries);
};