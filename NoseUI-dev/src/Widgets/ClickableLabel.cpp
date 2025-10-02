#include "ClickableLabel.h"

#include <QApplication>
#include <QClipboard>
#include <QThread>

ClickableLabel::ClickableLabel(const QString &text, QWidget *parent) : QLabel(text, parent) {
}

void ClickableLabel::mouseReleaseEvent(QMouseEvent *event) {
    QClipboard *clipboard = QApplication::clipboard();
    clipboard->setText(text(), QClipboard::Clipboard);
    if (clipboard->supportsSelection()) {
        clipboard->setText(text(), QClipboard::Selection);
    }

#if defined(Q_OS_LINUX)
        QThread::msleep(1);
#endif
}

void ClickableLabel::enterEvent(QEnterEvent *event) {
    setCursor(Qt::PointingHandCursor);
    QLabel::enterEvent(event);
}