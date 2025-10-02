#include "ChannelsTable.h"

#include <QHeaderView>
#include <QPushButton>
#include <QSpinBox>
#include <QLineEdit>

#include "Data/UpdateDataFunctions.h"
#include "App.h"

ChannelsTable::ChannelsTable(QWidget *parent) : QTableWidget(1, 4, parent) {
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setSizePolicy(QSizePolicy::Minimum, QSizePolicy::MinimumExpanding);
    setSizeAdjustPolicy(QAbstractScrollArea::AdjustToContents);
    verticalHeader()->hide();
    setHorizontalHeaderLabels({"Graphene derivative", "From", "To", ""});
    horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    setSpan(0, 0, 1, 4);
    auto addRowButton = new QPushButton("Add row");
    connect(addRowButton, &QPushButton::released, [=]() {
        addRow();
    });
    setCellWidget(0, 0, addRowButton);

    const size_t componentsSize = App::data.chipInfo.components.size();
    for (int i = 0; i < componentsSize; i++) {
        addRow(false);

        if (i < componentsSize - 1) {
            auto rightBorderWidget = (QSpinBox *)cellWidget(i, 2);
            rightBorderWidget->setValue(App::data.chipInfo.components[i + 1].from - 1);
        }
    }
}

void ChannelsTable::addRow(bool isNew) {
    const int newRowIndex = rowCount() - 1;
    insertRow(newRowIndex);
    GrapheneComponent *rowComponent = isNew ? &App::data.chipInfo.components.emplace_back() : &App::data.chipInfo.components[newRowIndex];

    auto derivativeWidget = new QLineEdit;
    derivativeWidget->setText(rowComponent->derivative);
    updateDataOnAction(derivativeWidget, &rowComponent->derivative);

    auto leftBorderWidget = new QSpinBox;
    leftBorderWidget->setValue(rowComponent->from);
    connect(leftBorderWidget, &QSpinBox::valueChanged, [=](int value) {
        rowComponent->from = value;
        const int rowIndex = indexAt(leftBorderWidget->pos()).row();
        if (rowIndex) {
            auto prevRowRightBorderWidget = (QSpinBox *)cellWidget(rowIndex - 1, 2);
            prevRowRightBorderWidget->setValue(value - 1);
        }

        emit diapasonChanged();
    });
    leftBorderWidget->setRange(1, CHANNELS_COUNT);
    if (newRowIndex == 0) {
        leftBorderWidget->setDisabled(true);
    }

    auto rightBorderWidget = new QSpinBox;
    rightBorderWidget->setDisabled(true);
    if (newRowIndex == rowCount() - 2) {
        rightBorderWidget->setValue(CHANNELS_COUNT);
    }

    auto deleteButton = new QPushButton;
    deleteButton->setIcon(style()->standardIcon(QStyle::StandardPixmap::SP_DialogCloseButton));
    connect(deleteButton, &QPushButton::released, [=]() {
        const int rowIndex = indexAt(deleteButton->pos()).row();
        removeRow(rowIndex);
        App::data.chipInfo.components.removeAt(rowIndex);

        if (rowIndex == 0) {
            if (rowCount() > 1) {
                auto firstRowLeftBorderWidget = (QSpinBox *)cellWidget(0, 1);
                firstRowLeftBorderWidget->setValue(1);
                firstRowLeftBorderWidget->setDisabled(true);
            }
        }
    });

    setCellWidget(newRowIndex, 0, derivativeWidget);
    setCellWidget(newRowIndex, 1, leftBorderWidget);
    setCellWidget(newRowIndex, 2, rightBorderWidget);
    setCellWidget(newRowIndex, 3, deleteButton);
}