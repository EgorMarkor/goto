#pragma once

#include <QWidget>

#include "constants.h"

class RoundChannelsWidget : public QWidget {
    static constexpr double angle = 360.0 / CHANNELS_COUNT;
    static constexpr double pieAngle = 16 * angle;
    static constexpr int brushesSize = 6;
    const QBrush brushes[brushesSize] = {QColor("#115f9a"), QColor("#1984c5"), QColor("#22a7f0"), QColor("#48b5c4"), QColor("#76c68f"),
                                         QColor("#a6d75b")};
public:
    explicit RoundChannelsWidget(QWidget *parent = nullptr);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent *) override;
};