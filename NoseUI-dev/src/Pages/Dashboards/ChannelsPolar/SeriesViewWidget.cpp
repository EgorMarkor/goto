#include <QColorDialog>
#include "SeriesViewWidget.h"

#include "SeriesView.h"
#include "App.h"
#include "Misc/WidgetsFactory.h"

SeriesViewWidget::SeriesViewWidget(const QString &name, QWidget *parent) : seriesView(name), CustomWidget(parent) {
    viewNameWidget = WidgetsFactory::getQLineEdit(seriesView.name);
    connect(viewNameWidget, &QLineEdit::textChanged, [this](const QString &name) {
        seriesView.name = name;
        seriesView.areaSeries->setName(name);
        emit seriesViewChangedName(&seriesView);
    });

    unlockDiapasonWidget = new QCheckBox("Diapason");

    seriesLeftIndexWidget = WidgetsFactory::getQSpinBox();
    seriesLeftIndexWidget->setRange(0, (int)App::tableData.size() - App::boardData.commands.start);
    seriesRightIndexWidget = WidgetsFactory::getQSpinBox();
    seriesRightIndexWidget->setRange(0, (int)App::tableData.size() - App::boardData.commands.start);

    auto chooseColorButton = new QPushButton("Color");
    connect(chooseColorButton, &QPushButton::released, [this]() {
        QColorDialog dialog;
        dialog.setModal(true);
        dialog.exec();
        if (dialog.result()) {
            auto color = dialog.selectedColor();
            color.setAlpha(85);
            seriesView.areaSeries->setPen(QPen(color, 4));
            seriesView.areaSeries->setBrush(color);
            emit seriesViewChanged(&seriesView);
        }
    });

    visibilityButton = new QPushButton("Hide");
    connect(visibilityButton, &QPushButton::released, [this]() {
        bool isVisible = visibilityButton->text() != "Hide";
        seriesView.areaSeries->setVisible(isVisible);
        visibilityButton->setText(isVisible ? "Hide" : "Show");
        emit seriesViewChanged(&seriesView);
    });

    deleteButton = new QPushButton();
    deleteButton->setIcon(style()->standardIcon(QStyle::StandardPixmap::SP_TrashIcon));

    leftLabelWidget = WidgetsFactory::getDataLabel();
    connect(seriesLeftIndexWidget, &QSpinBox::valueChanged, [this](int index) {
        if (index >= App::tableData.size()) {
            return;
        }

        leftLabelWidget->setText(App::tableData[index].stringValues[LABEL_COLUMN_INDEX]);

        seriesView.leftIndex = index - 1;
        if (unlockDiapasonWidget->isChecked()) {
            if (index > seriesRightIndexWidget->value()) {
                seriesRightIndexWidget->setValue(index);
            }
        } else {
            seriesRightIndexWidget->setValue(index);
        }

        emit seriesViewRecalculated(&seriesView, seriesView.recalculate());
    });
    rightLabelWidget = WidgetsFactory::getDataLabel();
    connect(seriesRightIndexWidget, &QSpinBox::valueChanged, [this](int index) {
        if (index >= App::tableData.size()) {
            return;
        }

        rightLabelWidget->setText(App::tableData[index].stringValues[LABEL_COLUMN_INDEX]);

        seriesView.rightIndex = index - 1;
        if (unlockDiapasonWidget->isChecked()) {
            if (index < seriesLeftIndexWidget->value()) {
                seriesLeftIndexWidget->setValue(index);
            }
        } else {
            seriesLeftIndexWidget->setValue(index);
        }

        emit seriesViewRecalculated(&seriesView, seriesView.recalculate());
    });

    refIterationLeftWidget = WidgetsFactory::getQSpinBox();
    refIterationLeftWidget->setRange(0, (int)App::tableData.size() - App::boardData.commands.start);
    connect(refIterationLeftWidget, &QSpinBox::valueChanged, [this](int index) {
        if (index >= App::tableData.size()) {
            return;
        }

        refLeftLabelWidget->setText(App::tableData[index].stringValues[LABEL_COLUMN_INDEX]);

        if (index > refIterationRightWidget->value()) {
            refIterationRightWidget->setValue(index);
        } else {
            emit seriesViewRecalculated(&seriesView, seriesView.updateRefDiapason(index - 1, refIterationRightWidget->value() - 1));
        }
    });
    refLeftLabelWidget = WidgetsFactory::getDataLabel();

    refIterationRightWidget = WidgetsFactory::getQSpinBox();
    refIterationRightWidget->setRange(0, (int)App::tableData.size() - App::boardData.commands.start);
    connect(refIterationRightWidget, &QSpinBox::valueChanged, [this](int index) {
        refRightLabelWidget->setText(App::tableData[index].stringValues[LABEL_COLUMN_INDEX]);

        if (index < refIterationLeftWidget->value()) {
            refIterationLeftWidget->setValue(index);
        } else {
            emit seriesViewRecalculated(&seriesView, seriesView.updateRefDiapason(refIterationLeftWidget->value() - 1, index - 1));
        }
    });
    refRightLabelWidget = WidgetsFactory::getDataLabel();

    auto seriesViewWidgetLayout = WidgetsFactory::getLayout<QVBoxLayout>(this);
    seriesViewWidgetLayout->addWidget(WidgetsFactory::mergeWidgets<QHBoxLayout>({viewNameWidget, unlockDiapasonWidget, seriesLeftIndexWidget, seriesRightIndexWidget, chooseColorButton, visibilityButton, deleteButton}));
    leftLabelLabel = new QLabel("Left label: ");
    rightLabelLabel = new QLabel("Right label: ");
    seriesViewWidgetLayout->addWidget(WidgetsFactory::mergeWidgets<QHBoxLayout>({leftLabelLabel, leftLabelWidget, rightLabelLabel, rightLabelWidget}));
    seriesViewWidgetLayout->addWidget(WidgetsFactory::mergeWidgets<QHBoxLayout>({new QLabel("Ref: "), refIterationLeftWidget, refLeftLabelWidget, refIterationRightWidget, refRightLabelWidget}));
}

void SeriesViewWidget::setViewMode(SeriesView::ViewMode viewMode) {
    if (viewMode == seriesView.mode) {
        return;
    }

    seriesView.mode = viewMode;
    emit seriesViewRecalculated(&seriesView, seriesView.recalculate());
}

void SeriesViewWidget::switchToDefaultView() const {
    viewNameWidget->setEnabled(false);
    unlockDiapasonWidget->hide();
    seriesLeftIndexWidget->setEnabled(false);
    seriesRightIndexWidget->hide();
    deleteButton->hide();
    rightLabelLabel->hide();
    rightLabelWidget->hide();
}
