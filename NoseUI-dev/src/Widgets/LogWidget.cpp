#include "LogWidget.h"

#include <QGridLayout>
#include <QPushButton>
#include <QStyle>
#include <QWheelEvent>
#include <QFile>

#include "App.h"
#include "Misc/Tools.h"

LogWidget::LogWidget(QWidget *parent) : QWidget(parent) {
    setObjectName("LogWidget");

    headerLabel = new ClickableLabel;
    headerLabel->setObjectName("LogHeaderWidget");

    messageLabel = new ClickableLabel;
    messageLabel->setObjectName("LogMessageWidget");
    messageLabel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    messageLabel->setWordWrap(true);

    auto upButton = new QPushButton;
    upButton->setObjectName("LogUpButton");
    upButton->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Expanding);
    upButton->setIcon(style()->standardIcon(QStyle::StandardPixmap::SP_TitleBarShadeButton));
    auto downButton = new QPushButton;
    downButton->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Expanding);
    downButton->setObjectName("LogDownButton");
    downButton->setIcon(style()->standardIcon(QStyle::StandardPixmap::SP_TitleBarUnshadeButton));

    pageLabel = new QLabel;
    pageLabel->setObjectName("LogPageWidget");

    connect(upButton, &QPushButton::released, [this]() {
        showMessage(messageIndex + 1);
    });

    connect(downButton, &QPushButton::released, [this]() {
        showMessage(messageIndex - 1);
    });

    auto layout = new QGridLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(pageLabel, 0, 0, 2, 1);
    layout->addWidget(headerLabel, 0, 1, 2, 1);
    layout->addWidget(messageLabel, 0, 2, 2, 1);
    layout->addWidget(upButton, 0, 3);
    layout->addWidget(downButton, 1, 3);

    messages.push_back({"LOG", ""});
    showMessage(0);
}

LogWidget::~LogWidget() {
    const QString folderPath = getNoseUIFolder();
    QFile file(folderPath + "log.html");
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        return;
    }

    QTextStream out(&file);

    out << R"(
        <html>
            <head>
                <meta charset="UTF-8">
                <meta name="viewport" content="width=device-width, initial-scale=1.0">
                <title>Messages</title>
                <style>body { background-color: #293239; color: #98a1b7; font-family: Consolas; }</style>
            </head>
            <body>
                <table border='1'>
                    <tr><th>Header</th><th>Text</th></tr>)";
    for (const Message &msg: messages) {
        out << "<tr><td>" << msg.header << "</td><td>" << msg.text << "</td></tr>";
    }
    out << R"(
                </table>
            </body>
        </html>)";
}

void LogWidget::addMessage(const QString &header, const QString &text) {
    messages.push_back({header, text});
    showMessage(messages.size() - 1);

    emit App::notifier.newLogMessage(header, text);
}

void LogWidget::showMessage(qsizetype index) {
    if (index < 0) {
        return;
    }

    if (index >= messages.size()) {
        return;
    }

    messageIndex = index;
    headerLabel->setText(messages[index].header);
    messageLabel->setText(messages[index].text);
    pageLabel->setText(QString("%1/%2").arg(messages.size() - index).arg(messages.size()));
}

void LogWidget::wheelEvent(QWheelEvent *event) {
    showMessage(messageIndex + (event->angleDelta().y() > 0 ? 1 : -1));
}
