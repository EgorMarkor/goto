#include "ChannelsMaskWidget.h"

#include <QApplication>

ChannelsMaskWidget::ChannelsMaskWidget(int sectorCount, QWidget *parent) : QWidget(parent), sectorCount(sectorCount), sectorAngle(360.0 / sectorCount),
                                                                           pieSectorAngle(16 * sectorAngle), sectorsState(sectorCount, true) {
    setObjectName("ChannelsMaskWidget");
    setMouseTracking(true);
}

QColor ChannelsMaskWidget::getEnabledSectorColor() const {
    return sectorColor[true].color();
}

void ChannelsMaskWidget::setEnabledSectorColor(const QColor &color) {
    sectorColor[true] = color;
    sectorBorderColor[false] = color;
}

QColor ChannelsMaskWidget::getDisabledSectorColor() const {
    return sectorColor[false].color();
}

void ChannelsMaskWidget::setDisabledSectorColor(const QColor &color) {
    sectorColor[false] = color;
    sectorBorderColor[true] = color;
}

QColor ChannelsMaskWidget::getTextColor() const {
    return textColor.color();
}

void ChannelsMaskWidget::setTextColor(const QColor &color) {
    textColor = color;
}

QColor ChannelsMaskWidget::getHoverColor() const {
    return hoverColor.color();
}

void ChannelsMaskWidget::setHoverColor(const QColor &color) {
    hoverColor = {color, 2};
}

void ChannelsMaskWidget::setMask(uint64_t mask) {
    for (int i = 0; i < sectorCount; i++) {
        sectorsState[i] = mask & 1ULL;
        mask >>= 1;
    }
    update();
}

void ChannelsMaskWidget::setChannels(QVector<bool> channels) {
    for (int i = 0; i < sectorCount; i++) {
        sectorsState[i] = channels[i];
    }
    update();
}

void ChannelsMaskWidget::paintEvent(QPaintEvent *event) {
    QPainter painter(this);
    auto font = QApplication::font();
    font.setPointSize(10);
    painter.setFont(font);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const QRectF rectangle(0, 0, width(), height());
    painter.setBackgroundMode(Qt::OpaqueMode);
    for (int i = 0; i < sectorCount; i++) {
        painter.setPen(sectorBorderColor[sectorsState[i]]);
        painter.setBrush(sectorColor[sectorsState[i]]);
        painter.drawPie(rectangle, qRound(16 * 90 - i * pieSectorAngle), qRound(-pieSectorAngle));
    }

    if (hoveredSector >= 0) {
        painter.setPen(hoverColor);
        painter.setBrush(sectorColor[sectorsState[hoveredSector]]);
        painter.drawPie(rectangle, qRound(16 * 90 - hoveredSector * pieSectorAngle), qRound(-pieSectorAngle));
    }

    painter.setPen(hoveredSector == centerButtonIndex ? hoverColor : sectorBorderColor[true]);
    painter.setBrush(sectorColor[true]);
    QPointF center(width() / 2.0, height() / 2.0);
    painter.drawEllipse(center, width() / centerButtonDivider, height() / centerButtonDivider);

    painter.setPen(textColor);
    painter.setBrush(Qt::NoBrush);
    painter.setBackgroundMode(Qt::TransparentMode);
    const QFontMetrics fontMetrics(painter.font());
    for (int i = 0; i < sectorCount; i++) {
        const QString text = QString::number(i + 1);
        const QRect boundingRect = fontMetrics.boundingRect(text);
        const double drawAngle = (90 - (i + 0.5) * sectorAngle) * M_PI / 180.0;
        const double draw_x = width() / 2.0 + cos(drawAngle) * width() / 2.2;
        const double draw_y = height() / 2.0 - sin(drawAngle) * height() / 2.2;
        painter.drawText(qRound(draw_x) - boundingRect.width() / 2, qRound(draw_y) + boundingRect.height() / 2, text);
    }
}

void ChannelsMaskWidget::mouseMoveEvent(QMouseEvent *event) {
    const int sectorIndex = getSectorAtPoint(event->pos());
    if (sectorIndex != outOfBoundIndex) {
        setCursor(Qt::PointingHandCursor);
    } else {
        setCursor(Qt::ArrowCursor);
    }

    setHoveredSector(sectorIndex);
}

void ChannelsMaskWidget::mouseReleaseEvent(QMouseEvent *event) {
    if (event->button() != Qt::LeftButton) {
        return;
    }

    const int sectorIndex = getSectorAtPoint(event->pos());
    switch (sectorIndex) {
        case outOfBoundIndex:
            return;

        case centerButtonIndex:
            emit centerButtonReleased();
            return;

        default:
            sectorsState[sectorIndex] = !sectorsState[sectorIndex];
            emit sectorReleased(sectorIndex, sectorsState[sectorIndex]);
            update();
    }
}

void ChannelsMaskWidget::leaveEvent(QEvent *event) {
    setHoveredSector(outOfBoundIndex);
}

QSize ChannelsMaskWidget::minimumSizeHint() const {
    return {200, 200};
}

int ChannelsMaskWidget::getSectorAtPoint(const QPoint &point) {
    const double x = point.x() - width() / 2.0;
    const double y = point.y() - height() / 2.0;
    const double centerButtonNormalizedX = x / (width() / centerButtonDivider);
    const double centerButtonNormalizedY = y / (height() / centerButtonDivider);
    if ((centerButtonNormalizedX * centerButtonNormalizedX + centerButtonNormalizedY * centerButtonNormalizedY) <= 1.0) {
        return centerButtonIndex;
    }

    const double normalizedX = x / (width() / 2.0);
    const double normalizedY = y / (height() / 2.0);
    if ((normalizedX * normalizedX + normalizedY * normalizedY) > 1.0) {
        return outOfBoundIndex;
    }

    double angle = 90 + atan2(normalizedY, normalizedX) * 180 / M_PI;
    if (angle < 0) {
        angle += 360;
    }

    return qFloor(sectorCount * angle / 360.0);
}

void ChannelsMaskWidget::setHoveredSector(int index) {
    if (index != hoveredSector) {
        hoveredSector = index;
        update();
    }
}
