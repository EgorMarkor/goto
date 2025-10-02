#pragma once

#include <QWidget>
#include <QSpinBox>
#include <QLineEdit>

class ProgramPage : public QWidget {
    QSpinBox *cycleWidget = nullptr;
    QSpinBox *airSamplesWidget = nullptr;
    QSpinBox *gasSamplesWidget = nullptr;
    QSpinBox *finishAirSamplesWidget = nullptr;
    QLineEdit *gasNameWidget = nullptr;

    void setFromProject();

public:
    explicit ProgramPage(QWidget *parent = nullptr);
};