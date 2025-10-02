#pragma once

#include <QLabel>

class LedWidget : public QLabel {
Q_OBJECT

    bool isLighted = false;

public:
    explicit LedWidget(QWidget* parent = nullptr);

    void setLight(bool value);

protected:
    void resizeEvent(QResizeEvent* event) override;
    void updateStyle();
};
