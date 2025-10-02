#include "RoundChannelsWidget.h"

#include <QPainter>
#include <QPainterPath>

#include "App.h"

RoundChannelsWidget::RoundChannelsWidget(QWidget *parent) : QWidget(parent) {
    setFixedSize(300, 300);
}

void RoundChannelsWidget::paintEvent(QPaintEvent *) {
    QPainter painter(this);

    painter.setRenderHint(QPainter::Antialiasing, true);

    QRectF rectangle(0, 0, width(), height());
    painter.setPen(Qt::NoPen);
    painter.setBackgroundMode(Qt::OpaqueMode);
    const auto &components = App::data.chipInfo.components;
    if (components.empty()) {
        for (int i = 0; i < CHANNELS_COUNT; i++) {
            painter.setBrush(brushes[i % brushesSize]);
            painter.drawPie(rectangle, std::lround(16 * 90 - i * pieAngle), -std::lround(pieAngle));
        }
    } else {
        const size_t componentsSize = components.size();
        for (int i = 0; i < componentsSize; i++) {
            const int to = i < componentsSize - 1 ? components[i + 1].from : 39;
            const int pieSize = to - components[i].from;
            painter.setBrush(brushes[i % brushesSize]);
            painter.drawPie(rectangle, std::lround(16 * 90 - (components[i].from - 1) * pieAngle), std::lround(-pieSize * pieAngle));
        }
    }

    QPen pen(Qt::black, 1);
    painter.setPen(pen);
    painter.setBrush(Qt::NoBrush);
    painter.setBackgroundMode(Qt::TransparentMode);
    const QFontMetrics fontMetrics(painter.font());
    for (int i = 0; i < CHANNELS_COUNT; i++) {
        const QString text = QString::number(i + 1);
        const QRect boundingRect = fontMetrics.boundingRect(text);
        const double drawAngle = (90 - (i + 0.5) * angle) * M_PI / 180.0;
        const double draw_x = width() / 2.0 + cos(drawAngle) * width() / 2.25;
        const double draw_y = height() / 2.0 - sin(drawAngle) * width() / 2.25;
        painter.drawText(std::lround(draw_x) - boundingRect.width() / 2, std::lround(draw_y) + boundingRect.height() / 2, text);
    }

    painter.drawEllipse(rectangle);
}

QSize RoundChannelsWidget::sizeHint() const {
    return size();
}

QSize RoundChannelsWidget::minimumSizeHint() const {
    return size();
}
