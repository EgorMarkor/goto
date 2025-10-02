#include "SVGWidget.h"

#include <QSvgRenderer>
#include <QResizeEvent>

void SVGWidget::load(const QString &filePath) {
    QSvgWidget::load(filePath);

    fixSize(size());
}

void SVGWidget::fixSize(const QSize &size) {
    if (auto svgSize = renderer()->defaultSize(); svgSize.isValid()) {
        const auto widgetSize = size;
        svgSize.scale(widgetSize, Qt::KeepAspectRatio);

        const int x = (widgetSize.width() - svgSize.width()) / 2;
        const int y = (widgetSize.height() - svgSize.height()) / 2;
        setGeometry(x, y, svgSize.width(), svgSize.height());
    }
}

void SVGWidget::resizeEvent(QResizeEvent* event) {
    fixSize(event->size());

    QSvgWidget::resizeEvent(event);
}
