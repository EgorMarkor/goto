#include "ToggleButton.h"

#include <QApplication>
#include <QPainter>
#include <QMouseEvent>
#include <QPainterPath>

ToggleButton::ToggleButton(QWidget *parent) : QAbstractButton(parent) {
    setCheckable(true);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    toggleAnimation.setTargetObject(this);

    QPalette palette = QApplication::palette();
    trackColor[false] = palette.dark();
    trackColor[true] = palette.highlight();
    thumbColor[false] = palette.light();
    thumbColor[true] = palette.highlightedText();

    connect(this, &ToggleButton::toggled, [this]() {
        playToggleAnimation();
    });
}

QSize ToggleButton::sizeHint() const {
    return {4 * trackRadius, 2 * trackRadius};
}

void ToggleButton::setChecked(bool checked) {
    blockSignals(true);
    QAbstractButton::setChecked(checked);
    blockSignals(false);
    playToggleAnimation();
}

void ToggleButton::paintEvent(QPaintEvent *) {
    QPainter painter(this);
    painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing, true);
    painter.setPen(Qt::NoPen);

    const bool checked = isChecked();
    painter.setBrush(trackColor[checked]);
    painter.drawRoundedRect(rect(), trackRadius, trackRadius);

    painter.setBrush(thumbColor[checked]);
    const int thumbRadius = trackRadius - thumbPadding;
    painter.drawEllipse(thumbPosition - thumbRadius, trackRadius - thumbRadius, 2 * thumbRadius, 2 * thumbRadius);
}

void ToggleButton::resizeEvent(QResizeEvent *event) {
    QAbstractButton::resizeEvent(event);
    thumbPosition = trackRadius * thumbPositionMultiplier[isChecked()];
}

void ToggleButton::mouseReleaseEvent(QMouseEvent *event) {
    QAbstractButton::mouseReleaseEvent(event);
    if (event->button() != Qt::LeftButton) {
        return;
    }
}

void ToggleButton::enterEvent(QEnterEvent *event) {
    setCursor(Qt::PointingHandCursor);
    QAbstractButton::enterEvent(event);
}

int ToggleButton::getTrackRadius() const {
    return trackRadius;
}

void ToggleButton::setTrackRadius(int value) {
    trackRadius = value;
}

int ToggleButton::getThumbPadding() const {
    return thumbPadding;
}

void ToggleButton::setThumbPadding(int value) {
    thumbPadding = value;
}

QColor ToggleButton::getTrackColorDisabled() const {
    return trackColor[false].color();
}

void ToggleButton::setTrackColorDisabled(QColor value) {
    trackColor[false] = value;
}

QColor ToggleButton::getTrackColorEnabled() const {
    return trackColor[true].color();
}

void ToggleButton::setTrackColorEnabled(QColor value) {
    trackColor[true] = value;
}

QColor ToggleButton::getThumbColorDisabled() const {
    return thumbColor[false].color();
}

void ToggleButton::setThumbColorDisabled(QColor value) {
    thumbColor[false] = value;
}

QColor ToggleButton::getThumbColorEnabled() const {
    return thumbColor[true].color();
}

void ToggleButton::setThumbColorEnabled(QColor value) {
    thumbColor[true] = value;
}

int ToggleButton::getThumbPosition() const {
    return thumbPosition;
}

void ToggleButton::setThumbPosition(int value) {
    thumbPosition = value;
    update();
}

void ToggleButton::playToggleAnimation() {
    toggleAnimation.stop();
    const int animationTime = 100;
    const int destPosition = trackRadius * thumbPositionMultiplier[isChecked()];
    const double pathPercent = std::fabs(thumbPosition - destPosition) / (trackRadius * 2);
    toggleAnimation.setDuration(animationTime * pathPercent);
    toggleAnimation.setPropertyName("thumbPosition");
    toggleAnimation.setStartValue(thumbPosition);
    toggleAnimation.setEndValue(destPosition);
    toggleAnimation.start();
}
