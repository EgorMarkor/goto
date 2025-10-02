#pragma once

#include <QLabel>

class ClickableLabel : public QLabel {
Q_OBJECT

public:
    explicit ClickableLabel(const QString &text = "", QWidget *parent = nullptr);

protected:
    void mouseReleaseEvent(QMouseEvent *event) override;
    void enterEvent(QEnterEvent *event) override;
};