#pragma once

#include <QWidget>
#include <QPainter>
#include <QMouseEvent>
#include <QVector>

class ChannelsMaskWidget: public QWidget {
Q_OBJECT

    Q_PROPERTY(QColor enabledSectorColor READ getEnabledSectorColor WRITE setEnabledSectorColor)
    Q_PROPERTY(QColor disabledSectorColor READ getDisabledSectorColor WRITE setDisabledSectorColor)
    Q_PROPERTY(QColor textColor READ getTextColor WRITE setTextColor)
    Q_PROPERTY(QColor hoverColor READ getHoverColor WRITE setHoverColor)

public:
    explicit ChannelsMaskWidget(int sectorCount, QWidget *parent = nullptr);

    QColor getEnabledSectorColor() const;
    void setEnabledSectorColor(const QColor &color);
    QColor getDisabledSectorColor() const;
    void setDisabledSectorColor(const QColor &color);
    QColor getTextColor() const;
    void setTextColor(const QColor &color);
    QColor getHoverColor() const;
    void setHoverColor(const QColor &color);

    void setMask(uint64_t mask);
    void setChannels(QVector<bool> channels);

signals:
    void centerButtonReleased();
    void sectorReleased(int index, bool state);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *event) override;

    QSize minimumSizeHint() const override;

private:
    //logic
    static constexpr int outOfBoundIndex = -2;
    static constexpr int centerButtonIndex = -1;
    QVector<bool> sectorsState;

    //draw
    const double centerButtonDivider = 20.0;
    const int sectorCount;
    const double sectorAngle;
    const double pieSectorAngle;
    QPen sectorBorderColor[2];
    QBrush sectorColor[2];
    QPen textColor;
    QPen hoverColor;
    int hoveredSector = outOfBoundIndex;

    int getSectorAtPoint(const QPoint &point);
    void setHoveredSector(int index);
};