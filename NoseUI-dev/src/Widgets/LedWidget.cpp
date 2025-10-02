#include "LedWidget.h"

static const char* styleSheetTemplate = "color: white; border-radius: %1px; background-color: %2;";
static const char* greenSS = "qlineargradient(spread:pad, x1:0.145, y1:0.16, x2:1, y2:1, stop:0 rgb(106, 199, 37), stop:1 rgb(86, 168, 31));";
static const char* redSS = "qlineargradient(spread:pad, x1:0.145, y1:0.16, x2:0.92, y2:0.988636, stop:0 rgb(212, 48, 48), stop:0.869347 rgb(179, 37, 37));";

LedWidget::LedWidget(QWidget* parent) : QLabel(parent) {
    setFixedSize(20, 20);
    updateStyle();
}

void LedWidget::setLight(bool value) {
    if (isLighted != value) {
        isLighted = value;
        updateStyle();
    }
}

void LedWidget::resizeEvent(QResizeEvent* event) {
    updateStyle();
    QLabel::resizeEvent(event);
}

void LedWidget::updateStyle() {
    const int radius = qMin(width(), height()) / 2;
    const QString styleSheet = QString(styleSheetTemplate).arg(radius).arg(isLighted ? greenSS : redSS);
    setStyleSheet(styleSheet);
}
