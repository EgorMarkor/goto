#pragma once

#include <QPushButton>
#include <QPropertyAnimation>
#include <QTimer>

class ConfirmButton : public QPushButton {
Q_OBJECT

    Q_PROPERTY(QColor borderColor READ getBorderColor WRITE setBorderColor)
    Q_PROPERTY(QColor blinkColor READ getBlinkColor WRITE setBlinkColor)
    Q_PROPERTY(QColor defaultBorderColor READ getDefaultBorderColor WRITE setDefaultBorderColor)
    Q_PROPERTY(int blinkDuration READ getBlinkDuration WRITE setBlinkDuration)
    Q_PROPERTY(int confirmTime READ getConfirmTime WRITE setConfirmTime)

public:
    explicit ConfirmButton(const QString &text = "", QWidget *parent = nullptr);

    QColor getBorderColor() const;
    void setBorderColor(const QColor &color);

    QColor getBlinkColor() const;
    void setBlinkColor(const QColor &color);

    QColor getDefaultBorderColor() const;
    void setDefaultBorderColor(const QColor &color);

    int getBlinkDuration() const;
    void setBlinkDuration(int duration);

    int getConfirmTime() const;
    void setConfirmTime(int time);

signals:
    void confirmed();

protected:
    void mouseReleaseEvent(QMouseEvent *event) override;

private slots:
    void animationFinished();
    void confirmTimeout();

private:
    QPropertyAnimation *blinkAnimation;
    QColor borderColor = "#FFFFFF";
    QColor blinkColor = "#FF0000";
    QColor defaultBorderColor = "#FFFFFF";
    int blinkDuration = 1000;
    int confirmTime = 5000;
    bool confirmState = false;
    QTimer *confirmTimer = nullptr;

    QString widgetText;
};