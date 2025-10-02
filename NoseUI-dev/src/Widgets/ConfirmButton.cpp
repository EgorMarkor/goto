#include "ConfirmButton.h"

ConfirmButton::ConfirmButton(const QString &text, QWidget *parent) : QPushButton(text, parent) {
    setObjectName("ConfirmButton");
    setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Preferred);

    blinkAnimation = new QPropertyAnimation(this, "borderColor");
    confirmTimer = new QTimer(this);
    confirmTimer->setSingleShot(true);
    connect(confirmTimer, &QTimer::timeout, this, &ConfirmButton::confirmTimeout);

    connect(blinkAnimation, &QPropertyAnimation::valueChanged, this, [this]() {
        update();
    });
    connect(blinkAnimation, &QPropertyAnimation::finished, this, &ConfirmButton::animationFinished);
}

void ConfirmButton::setBorderColor(const QColor &color) {
    borderColor = color;
    setStyleSheet(QString("border: 1px solid %1;").arg(borderColor.name()));
    update();
}

QColor ConfirmButton::getBorderColor() const {
    return borderColor;
}

void ConfirmButton::setBlinkColor(const QColor &color) {
    blinkColor = color;
}

QColor ConfirmButton::getBlinkColor() const {
    return blinkColor;
}

void ConfirmButton::setDefaultBorderColor(const QColor &color) {
    defaultBorderColor = color;
}

QColor ConfirmButton::getDefaultBorderColor() const {
    return defaultBorderColor;
}

void ConfirmButton::setBlinkDuration(int duration) {
    blinkDuration = duration;
}

int ConfirmButton::getBlinkDuration() const {
    return blinkDuration;
}

void ConfirmButton::setConfirmTime(int time) {
    confirmTime = time;
}

int ConfirmButton::getConfirmTime() const {
    return confirmTime;
}

void ConfirmButton::mouseReleaseEvent(QMouseEvent *event) {
    if (!isEnabled()) {
        return;
    }

    QPushButton::mousePressEvent(event);

    if (!confirmState) {
        confirmState = true;
        setStyleSheet(QString("border: 1px solid %1;").arg(defaultBorderColor.name()));
        setEnabled(false);

        blinkAnimation->setDuration(blinkDuration);
        blinkAnimation->setStartValue(defaultBorderColor);
        blinkAnimation->setEndValue(blinkColor);

        blinkAnimation->stop();
        blinkAnimation->start();
    } else {
        confirmTimer->stop();
        confirmTimeout();
        emit confirmed();
    }
}

void ConfirmButton::animationFinished() {
    confirmTimer->start(confirmTime);
    widgetText = text();
    setText("Confirm?");
    setEnabled(true);
}

void ConfirmButton::confirmTimeout() {
    confirmState = false;
    setStyleSheet(QString("border: 1px solid %1;").arg(defaultBorderColor.name()));
    setText(widgetText);
}