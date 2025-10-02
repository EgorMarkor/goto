#pragma once

#include <QWidget>
#include "ClickableLabel.h"

class LogWidget : public QWidget {
Q_OBJECT

    ClickableLabel *headerLabel = nullptr;
    ClickableLabel *messageLabel = nullptr;
    QLabel *pageLabel = nullptr;

    struct Message {
        QString header;
        QString text;
    };
    QList<Message> messages;
    qsizetype messageIndex = 0;

public:
    explicit LogWidget(QWidget *parent = nullptr);
    ~LogWidget() override;

    void addMessage(const QString &header, const QString &text);
protected:
    void showMessage(qsizetype index);

    void wheelEvent(QWheelEvent *event) override;
};