#pragma once

#include <QApplication>
#include <QStringList>

class Application : public QApplication {
public:
    Application(int &argc, char *argv[]);
};