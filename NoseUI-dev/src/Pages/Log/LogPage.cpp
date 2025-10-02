#include "LogPage.h"

#include <QTextEdit>

#include "App.h"
#include "Misc/WidgetsFactory.h"

LogPage::LogPage(QWidget *parent) : QWidget(parent) {
    auto logWidget = new QTextEdit;
    logWidget->setReadOnly(true);
    connect(&App::notifier, &Notifier::newLogMessage, [logWidget](const QString &header, const QString &text) {
        const QString timestamp = QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss");
        logWidget->append("[" + timestamp + "] [" + header + "] " + text);
    });


    auto layout = WidgetsFactory::getLayout<QGridLayout>(this, Qt::AlignLeft | Qt::AlignTop, 0, 10);
    layout->addWidget(logWidget);
}