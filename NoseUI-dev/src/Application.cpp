#include "Application.h"

#include <QMessageBox>
#include <QFile>
#include <QIcon>

#include "App.h"

Application::Application(int &argc, char **argv) : QApplication(argc, argv) {
    setApplicationName(QString("FLARE v") + FLARE_VERSION);
    setWindowIcon(QIcon(":/resources/logo.png"));

    //style things
    QFile styleSheetFile(":resources/stylesheet.css");
    styleSheetFile.open(QFile::ReadOnly);
    setStyleSheet(styleSheetFile.readAll());

    //can't set app font by qss directly
    QRegularExpression fontFamilyRegex("font-family:\\s*([^;\\n]+)");
    QRegularExpression fontSizeRegex("font-size:\\s*([^;\\n]+)px");
    const QString fontFamily = fontFamilyRegex.match(styleSheet()).captured(1);
    const int fontSize = fontSizeRegex.match(styleSheet()).captured(1).toInt();
    QApplication::setFont({fontFamily, fontSize});

    setCursorFlashTime(0);

    //arguments
    if (arguments().size() == 2) {
        App::data.openProject(arguments()[1]);
    }
}