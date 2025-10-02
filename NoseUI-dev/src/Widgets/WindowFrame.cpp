#include "WindowFrame.h"

#include "ConfirmButton.h"

#if defined(Q_OS_WIN)
#include <windows.h>
#endif

#include <QPushButton>
#include <QStyle>
#include <QLayout>
#include <QApplication>

WindowFrame::WindowFrame(QWidget *bodyWidget, QWidget *parent) : QFrame(parent) {
#if defined(Q_OS_WIN)
    setWindowFlags(Qt::Window | Qt::FramelessWindowHint);
    setAttribute(Qt::WA_TranslucentBackground);

    auto minimumButton = new QPushButton;
    minimumButton->setObjectName("WindowHeaderButton");
    minimumButton->setIcon(style()->standardIcon(QStyle::StandardPixmap::SP_TitleBarMinButton));
    auto maximumButton = new QPushButton;
    maximumButton->setObjectName("WindowHeaderButton");
    maximumButton->setIcon(style()->standardIcon(QStyle::StandardPixmap::SP_TitleBarMaxButton));
    auto closeButton = new ConfirmButton;
    closeButton->setObjectName("WindowHeaderCloseButton");
    closeButton->setIcon(style()->standardIcon(QStyle::StandardPixmap::SP_TitleBarCloseButton));

    connect(minimumButton, &QPushButton::released, this, &WindowFrame::showMinimized);
    connect(maximumButton, &QPushButton::released, this, [this]() {
        if (isFullScreen()) {
            showNormal();
        } else {
            showFullScreen();
        }
    });
    connect(closeButton, &ConfirmButton::confirmed, this, &WindowFrame::close);

    headerWidget = new QWidget;
    headerWidget->setObjectName("WindowHeader");
    auto headerLayout = new QHBoxLayout(headerWidget);
    headerLayout->setContentsMargins(5, 5, 5, 5);
    headerLayout->setAlignment(Qt::AlignRight);
    headerLayout->addWidget(minimumButton);
    headerLayout->addWidget(maximumButton);
    headerLayout->addWidget(closeButton);
#endif
    auto layout = new QVBoxLayout(this);
    layout->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    if (headerWidget) {
        layout->addWidget(headerWidget);
    }
    if (bodyWidget) {
        layout->addWidget(bodyWidget);
        bodyWidget->installEventFilter(this);
        resize(bodyWidget->size());
    }
}

bool WindowFrame::nativeEvent(const QByteArray &eventType, void *message, qintptr *result) {
#if defined(Q_OS_WIN)
    MSG *msg = static_cast<MSG *>(message);
    if (msg->message != WM_NCHITTEST) {
        return QWidget::nativeEvent(eventType, message, result);
    }

    if (isFullScreen()) {
        return false;
    }

    *result = 0;
    constexpr LONG borderWidth = 8;
    RECT windowRect;
    GetWindowRect(reinterpret_cast<HWND>(winId()), &windowRect);

    const auto x = (short)(msg->lParam & 0x0000FFFF);
    const auto y = (short)((msg->lParam & 0xFFFF0000) >> 16);

    const bool resizeWidth = minimumWidth() != maximumWidth();
    const bool resizeHeight = minimumHeight() != maximumHeight();
    if (resizeWidth) {
        if (x >= windowRect.left && x < windowRect.left + borderWidth) {
            *result = HTLEFT;
        }
        if (x < windowRect.right && x >= windowRect.right - borderWidth) {
            *result = HTRIGHT;
        }
    }

    if (resizeHeight) {
        if (y < windowRect.bottom && y >= windowRect.bottom - borderWidth) {
            *result = HTBOTTOM;
        }
        if (y >= windowRect.top && y < windowRect.top + borderWidth) {
            *result = HTTOP;
        }
    }

    if (resizeWidth && resizeHeight) {
        if (x >= windowRect.left && x < windowRect.left + borderWidth && y < windowRect.bottom && y >= windowRect.bottom - borderWidth) {
            *result = HTBOTTOMLEFT;
        }
        if (x < windowRect.right && x >= windowRect.right - borderWidth && y < windowRect.bottom && y >= windowRect.bottom - borderWidth) {
            *result = HTBOTTOMRIGHT;
        }
        if (x >= windowRect.left && x < windowRect.left + borderWidth && y >= windowRect.top && y < windowRect.top + borderWidth) {
            *result = HTTOPLEFT;
        }
        if (x < windowRect.right && x >= windowRect.right - borderWidth && y >= windowRect.top && y < windowRect.top + borderWidth) {
            *result = HTTOPRIGHT;
        }
    }

    if (*result != 0) {
        return true;
    }

    QWidget *widget = QApplication::widgetAt(QCursor::pos());
    if (widget == headerWidget) {
        *result = HTCAPTION;
        return true;
    }

    return false;
#else
    return QWidget::nativeEvent(eventType, message, result);
#endif
}