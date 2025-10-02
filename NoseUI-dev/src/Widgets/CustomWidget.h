#pragma once

#include <QWidget>

class CustomWidget : public QWidget {
public:
    explicit CustomWidget(QWidget *parent = nullptr);

protected:
    void paintEvent(QPaintEvent* ) override;
};