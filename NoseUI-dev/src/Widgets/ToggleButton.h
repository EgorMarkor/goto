#pragma once

#include <QAbstractButton>
#include <QPropertyAnimation>

class ToggleButton : public QAbstractButton {
Q_OBJECT

    Q_PROPERTY(int trackRadius READ getTrackRadius WRITE setTrackRadius);
    Q_PROPERTY(int thumbPadding READ getThumbPadding WRITE setThumbPadding);
    Q_PROPERTY(QColor trackColorDisabled READ getTrackColorDisabled WRITE setTrackColorDisabled);
    Q_PROPERTY(QColor trackColorEnabled READ getTrackColorEnabled WRITE setTrackColorEnabled);
    Q_PROPERTY(QColor thumbColorDisabled READ getThumbColorDisabled WRITE setThumbColorDisabled);
    Q_PROPERTY(QColor thumbColorEnabled READ getThumbColorEnabled WRITE setThumbColorEnabled);
    Q_PROPERTY(int thumbPosition READ getThumbPosition WRITE setThumbPosition);

    int trackRadius = 15;
    int thumbPadding = 3;
    int thumbPosition = 15;
    QPropertyAnimation toggleAnimation;

    int thumbPositionMultiplier[2] = {1, 3};
    QBrush trackColor[2];
    QBrush thumbColor[2];

public:
    explicit ToggleButton(QWidget *parent = nullptr);

    QSize sizeHint() const override;

    void setChecked(bool checked);

protected:
    void paintEvent(QPaintEvent *) override;
    void resizeEvent(QResizeEvent *) override;
    void mouseReleaseEvent(QMouseEvent *) override;
    void enterEvent(QEnterEvent *event) override;

    int getTrackRadius() const;
    void setTrackRadius(int value);
    int getThumbPadding() const;
    void setThumbPadding(int value);
    QColor getTrackColorDisabled() const;
    void setTrackColorDisabled(QColor value);
    QColor getTrackColorEnabled() const;
    void setTrackColorEnabled(QColor value);
    QColor getThumbColorDisabled() const;
    void setThumbColorDisabled(QColor value);
    QColor getThumbColorEnabled() const;
    void setThumbColorEnabled(QColor value);
    int getThumbPosition() const;
    void setThumbPosition(int value);

    void playToggleAnimation();
};