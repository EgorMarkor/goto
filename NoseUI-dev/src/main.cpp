#include "Application.h"

#include <QScreen>

#include "Widgets/WindowFrame.h"
#include "MainWindow.h"

int main(int argc, char *argv[]) {
    Application app(argc, argv);

    WindowFrame window(new MainWindow);
    window.show();

    const auto screenGeometry = Application::primaryScreen()->geometry();
    const auto windowGeometry = window.frameGeometry();
    window.move((screenGeometry.width() - windowGeometry.width()) / 2, (screenGeometry.height() - windowGeometry.height()) / 2);
    window.showFullScreen();

    return Application::exec();
}
