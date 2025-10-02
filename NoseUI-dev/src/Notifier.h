#pragma once

#include <QObject>
#include <QProcess>

class Notifier : public QObject {
Q_OBJECT

signals:
    void projectOpened();
    void connected();
    void disconnected();
    void timerTicked();
    void measureStarted();
    void measureStopped();
    void valveStateChanged();
    void tableRowFinished();
    void tableCleared();
    void tableLoaded();
    void tableUpdated();
    void temperatureChanged();
    void programStageFinished(const QString &label);
    void aiProcessAboutToStart(QProcess *process);
    void updateProgressPercent(const QString &output);
    void prepareStageChanged();
    void lastRecognizedRow(const QStringList &gasName);
    void tableRecognized();
    void newLogMessage(const QString &header, const QString &text);
};