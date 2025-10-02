#pragma once

#include <QSvgWidget>

class SVGWidget : public QSvgWidget {
Q_OBJECT

public:
    using QSvgWidget::QSvgWidget;

    void load(const QString &file);

protected:
    void fixSize(const QSize &size);
    void resizeEvent(QResizeEvent *event) override;
};