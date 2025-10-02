#include "MainWindow.h"

#include "App.h"
#include "AIModuleCommandsBar.h"
#include "CommandsBar.h"
#include "Misc/WidgetsFactory.h"
#include "Widgets/ListWidgetWithSpacers.h"
#include "Pages/Home/HomePage.h"
#include "Pages/AIModule/AIModulePage.h"
#include "Pages/AIModuleResults/AIModuleResultsPage.h"
#include "Pages/Board/BoardPage.h"
#include "Pages/Program/ProgramPage.h"
#include "Pages/Chip/ChipPage.h"
#include "Pages/Dashboards/DashboardsPage.h"
#include "Pages/Table/TablePage.h"
#include "Pages/ModbusTest/ModbusTestPage.h"
#include "Pages/Log/LogPage.h"
#include "Pages/Settings/SettingsPage.h"

enum Pages {
    Home = 0,
    Board,
    Program,
    Table,
    Dashboards,
    // Chip, //TODO: ?
    AIModule,
    AIModuleResults,
    SPACER,
    ModbusTest,
    Log,
    Settings
};

void MainWindow::setupTimer() {
    timer = new QTimer(this);
    timer->setInterval(1000);
    connect(timer, &QTimer::timeout, [this]() {
        if (!App::autoUpdateChipData && !App::boardData.commands.start) {
            return;
        }

        static const QList<MessageType> messageTypes[2] = {
                {MEASURE_OUTPUT, OLD_MEASURE_OUTPUT},
                {MEASURE_OUTPUT, OLD_MEASURE_OUTPUT, R}
        };

        App::processReadRequests("Timer", messageTypes[(bool)App::boardData.commands.start], []() {
            emit App::notifier.timerTicked();
        }, [] {
            App::logWidget->addMessage("Timer", "Failed");
        });
    });
    connect(&App::notifier, &Notifier::connected, timer, [this]() {
        timer->start();
    });
    connect(&App::notifier, &Notifier::disconnected, timer, [this]() {
        timer->stop();
    });
}

MainWindow::MainWindow() {
    App::initialize();

    resize(1600, 900);

    setupTimer();

    //initialize before other widget for correct connecting
    App::logWidget = new LogWidget;

    auto menuHeader = WidgetsFactory::getHeader(QString("FLARE v") + FLARE_VERSION, 0);
    auto menuWidget = new ListWidgetWithSpacers;
    menuWidget->setObjectName("MenuList");
    menuWidget->setFocusPolicy(Qt::NoFocus);
    menuWidget->addItem("Home");
    menuWidget->addItem("Board");
    menuWidget->addItem("Program");
    menuWidget->addItem("Table");
    menuWidget->addItem("Dashboards");
    // menuWidget->addItem("Chip"); //TODO: ?
    menuWidget->addItem("AI Module");
    menuWidget->addItem("AI Module results");
    menuWidget->addExpandingSpacer();
    menuWidget->addItem("Modbus test");
    menuWidget->addItem("Log");
    menuWidget->addItem("Settings");

    auto pageHeader = WidgetsFactory::getHeader("", 1);
    auto pagesWidget = new QStackedWidget;
    pagesWidget->addWidget(new HomePage);
    pagesWidget->addWidget(new BoardPage);
    pagesWidget->addWidget(new ProgramPage);
    pagesWidget->addWidget(new TablePage);
    pagesWidget->addWidget(new DashboardsPage);
    // pagesWidget->addWidget(new ChipPage); //TODO: ?
    pagesWidget->addWidget(new AIModulePage);
    pagesWidget->addWidget(new AIModuleResultsPage);
    pagesWidget->addWidget(new QWidget);
    pagesWidget->addWidget(new ModbusTestPage);
    pagesWidget->addWidget(new LogPage);
    pagesWidget->addWidget(new SettingsPage);

    auto commandBarsWidget = new QStackedWidget;
    commandBarsWidget->addWidget(new CommandsBar);
    commandBarsWidget->addWidget(new AIModuleCommandsBar);

    connect(menuWidget, &QListWidget::currentRowChanged, [menuWidget, pageHeader, pagesWidget, commandBarsWidget](int pageIndex) {
        const auto titleText = menuWidget->currentItem()->text().toUpper();
        pageHeader->setText(titleText != "DASHBOARDS" ? menuWidget->currentItem()->text().toUpper() : "");
        pagesWidget->setCurrentIndex(pageIndex);

        switch ((Pages)pageIndex) {
            case Board:
            case Program:
            case Table:
            case Dashboards:
                commandBarsWidget->show();
                commandBarsWidget->setCurrentIndex(0);
                break;

            case AIModule:
            case AIModuleResults:
                commandBarsWidget->show();
                commandBarsWidget->setCurrentIndex(1);
                break;

            case Home:
            case ModbusTest:
            case Settings:
            // case Chip: //TODO: ?
                commandBarsWidget->hide();
                break;
        }
    });

    auto centralWidget = new QWidget;
    auto layout = WidgetsFactory::getLayout<QGridLayout>(centralWidget, Qt::AlignLeft | Qt::AlignTop, 10, 10);
    layout->addWidget(menuHeader, 0, 0);
    layout->addWidget(pageHeader, 0, 1);
    layout->addWidget(menuWidget, 1, 0, 2, 1);
    layout->addWidget(pagesWidget, 1, 1);
    layout->addWidget(commandBarsWidget, 2, 1, Qt::AlignBottom);
    layout->addWidget(App::logWidget, 3, 0, 1, 2);

    setCentralWidget(centralWidget);

    if (App::data.userSettings.projectDir.absolutePath() == QDir::rootPath()) {
        for (int i = 1; i < menuWidget->count(); i++) {
            menuWidget->setRowHidden(i, true);
        }
        menuWidget->setCurrentRow(0);
    } else {
        menuWidget->setCurrentRow(1);
    }

    connect(&App::notifier, &Notifier::projectOpened, [menuWidget](){
        for (int i = 1; i < menuWidget->count(); i++) {
            menuWidget->setRowHidden(i, false);
        }
        menuWidget->setCurrentRow(1);
    });
}

MainWindow::~MainWindow() {
    App::finalize();
}
