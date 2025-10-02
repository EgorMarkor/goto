#pragma once

#include <QFrame>

class WindowFrame : public QFrame {
    QWidget *headerWidget = nullptr;

public:
    explicit WindowFrame(QWidget *bodyWidget, QWidget *parent = nullptr);

protected:
    bool nativeEvent(const QByteArray &eventType, void *message, qintptr *result) override;
};