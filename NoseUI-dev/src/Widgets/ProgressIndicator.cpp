#include "ProgressIndicator.h"

#include <QPainter>

ProgressIndicator::ProgressIndicator(QWidget* parent) : QWidget(parent) {
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    setFocusPolicy(Qt::NoFocus);
}

int ProgressIndicator::animationDelay() const {
    return delay;
}

bool ProgressIndicator::isAnimated() const {
    return timerId != -1;
}

void ProgressIndicator::setDisplayedWhenStopped(bool state) {
    displayedWhenStopped = state;

    update();
}

const QColor& ProgressIndicator::getColor() const {
    return color;
}

bool ProgressIndicator::isDisplayedWhenStopped() const {
    return displayedWhenStopped;
}

void ProgressIndicator::startAnimation() {
    angle = 0;

    if (timerId == -1)
        timerId = startTimer(delay);
}

void ProgressIndicator::stopAnimation() {
    if (timerId != -1)
        killTimer(timerId);

    timerId = -1;

    update();
}

void ProgressIndicator::setAnimationDelay(int delay) {
    if (timerId != -1)
        killTimer(timerId);

    delay = delay;

    if (timerId != -1)
        timerId = startTimer(delay);
}

void ProgressIndicator::setColor(const QColor& newColor) {
    color = newColor;

    update();
}

QSize ProgressIndicator::sizeHint() const {
    return {20, 20};
}

int ProgressIndicator::heightForWidth(int w) const {
    return w;
}

void ProgressIndicator::timerEvent(QTimerEvent* event) {
    (void)event;

    angle = (angle + 30) % 360;

    update();
}

void ProgressIndicator::paintEvent(QPaintEvent* event) {
    (void)event;

    if (!displayedWhenStopped && !isAnimated())
        return;

    const int width = qMin(this->width(), this->height());

    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    const int outerRadius = (width - 1) * 0.5;
    const int innerRadius = (width - 1) * 0.5 * 0.38;

    const int capsuleHeight = outerRadius - innerRadius;
    const int capsuleWidth = (width > 32) ? capsuleHeight * .23 : capsuleHeight * .35;
    const int capsuleRadius = capsuleWidth / 2;

    for (int i = 0; i < 12; i++) {
        QColor capsuleColor = color;
        capsuleColor.setAlphaF(1.0f - (i / 12.0f));
        p.setPen(Qt::NoPen);
        p.setBrush(capsuleColor);
        p.save();
        p.translate(rect().center());
        p.rotate(angle - i * 30.0f);
        p.drawRoundedRect(-capsuleWidth * 0.5, -(innerRadius + capsuleHeight), capsuleWidth,
                          capsuleHeight, capsuleRadius, capsuleRadius);
        p.restore();
    }
}
