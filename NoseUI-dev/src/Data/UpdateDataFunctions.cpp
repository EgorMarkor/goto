#include "UpdateDataFunctions.h"

void updateDataOnAction(QLineEdit *widget, QString *dataEntry) {
    QObject::connect(widget, &QLineEdit::textChanged, [=](const QString &text) {
        *dataEntry = text;
    });
}

void updateDataOnAction(QSpinBox *widget, int *dataEntry) {
    QObject::connect(widget, &QSpinBox::valueChanged, [=](int value) {
        *dataEntry = value;
    });
}
