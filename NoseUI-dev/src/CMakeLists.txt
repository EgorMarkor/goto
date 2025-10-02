set(SOURCE_FILES
        AIModuleCommandsBar.cpp
        AIModuleCommandsBar.h
        App.cpp
        App.h
        Application.cpp
        Application.h
        CommandsBar.cpp
        CommandsBar.h
        constants.h
        MainWindow.cpp
        MainWindow.h
        Notifier.h
        Board/IBoardController.h
        Board/LibModbusController.cpp
        Board/LibModbusController.h
        Board/QtModbusController.cpp
        Board/QtModbusController.h
        Board/BoardData.cpp
        Board/BoardData.h
        Data/AIModuleInfo.cpp
        Data/AIModuleInfo.h
        Data/ChipInfo.cpp
        Data/ChipInfo.h
        Data/ProgramInfo.cpp
        Data/ProgramInfo.h
        Data/Data.cpp
        Data/Data.h
        Data/UserSettings.h
        Data/UserSettings.cpp
        Data/UpdateDataFunctions.cpp
        Data/UpdateDataFunctions.h
        Misc/Tools.cpp
        Misc/Tools.h
        Misc/WidgetsFactory.h
        Pages/Board/BoardPage.cpp
        Pages/Board/BoardPage.h
        Widgets/ChannelsMaskWidget.cpp
        Widgets/ChannelsMaskWidget.h
        Pages/Chip/ChannelsTable.cpp
        Pages/Chip/ChannelsTable.h
        Pages/Chip/ChipPage.cpp
        Pages/Chip/ChipPage.h
        Pages/Chip/RoundChannelsWidget.cpp
        Pages/Chip/RoundChannelsWidget.h
        Pages/Dashboards/DashboardsPage.cpp
        Pages/Dashboards/DashboardsPage.h
        Pages/Dashboards/ChannelsLine/ChannelsLineDashboard.cpp
        Pages/Dashboards/ChannelsLine/ChannelsLineDashboard.h
        Pages/Dashboards/ChannelsPolar/ChannelsPolarChart.cpp
        Pages/Dashboards/ChannelsPolar/ChannelsPolarChart.h
        Pages/Dashboards/ChannelsPolar/ChannelsPolarChartSeriesViewsWidget.cpp
        Pages/Dashboards/ChannelsPolar/ChannelsPolarChartSeriesViewsWidget.h
        Pages/Dashboards/ChannelsPolar/ChannelsPolarChartView.cpp
        Pages/Dashboards/ChannelsPolar/ChannelsPolarChartView.h
        Pages/Dashboards/ChannelsPolar/ChannelsPolarDashboard.cpp
        Pages/Dashboards/ChannelsPolar/ChannelsPolarDashboard.h
        Pages/Dashboards/ChannelsPolar/SeriesView.cpp
        Pages/Dashboards/ChannelsPolar/SeriesView.h
        Pages/Dashboards/ChannelsPolar/SeriesViewWidget.cpp
        Pages/Dashboards/ChannelsPolar/SeriesViewWidget.h
        Pages/Dashboards/Status/StatusDashboard.cpp
        Pages/Dashboards/Status/StatusDashboard.h
        Pages/Dashboards/RecognitionPlots/RecognitionPlotsDashboard.cpp
        Pages/Dashboards/RecognitionPlots/RecognitionPlotsDashboard.h
        Pages/Home/HomePage.cpp
        Pages/Home/HomePage.h
        Pages/Program/ProgramPage.cpp
        Pages/Program/ProgramPage.h
        Pages/AIModule/AIModuleConfigTemplates.h
        Pages/AIModule/AIModuleConfigTemplates.cpp
        Pages/AIModule/AIModulePage.cpp
        Pages/AIModule/AIModulePage.h
        Pages/AIModule/Stages/DatasetsTableModel.cpp
        Pages/AIModule/Stages/DatasetsTableModel.h
        Pages/AIModule/Stages/PrepareStageWidget.cpp
        Pages/AIModule/Stages/PrepareStageWidget.h
        Pages/AIModule/Stages/ChannelsFeaturesStageWidget.cpp
        Pages/AIModule/Stages/ChannelsFeaturesStageWidget.h
        Pages/AIModule/Stages/TrainingStageWidget.cpp
        Pages/AIModule/Stages/TrainingStageWidget.h
        Pages/AIModule/Stages/RecognitionStageWidget.cpp
        Pages/AIModule/Stages/RecognitionStageWidget.h
        Pages/AIModuleResults/AIModuleResultsPage.cpp
        Pages/AIModuleResults/AIModuleResultsPage.h
        Pages/Table/TablePage.cpp
        Pages/Table/TablePage.h
        Pages/Table/RecognizedTableModel.cpp
        Pages/Table/RecognizedTableModel.h
        Pages/Table/TableModel.cpp
        Pages/Table/TableModel.h
        Pages/ModbusTest/ModbusTestPage.cpp
        Pages/ModbusTest/ModbusTestPage.h
        Pages/Log/LogPage.cpp
        Pages/Log/LogPage.h
        Pages/Settings/SettingsPage.cpp
        Pages/Settings/SettingsPage.h
        Widgets/ConfirmButton.cpp
        Widgets/ConfirmButton.h
        Widgets/ClickableLabel.cpp
        Widgets/ClickableLabel.h
        Widgets/CSVWidget.cpp
        Widgets/CSVWidget.h
        Widgets/CustomWidget.cpp
        Widgets/CustomWidget.h
        Widgets/LedWidget.cpp
        Widgets/LedWidget.cpp
        Widgets/LogWidget.cpp
        Widgets/LogWidget.h
        Widgets/SVGWidget.cpp
        Widgets/SVGWidget.h
        Widgets/ToggleButton.cpp
        Widgets/ToggleButton.h
        Widgets/WindowFrame.cpp
        Widgets/WindowFrame.h
        Widgets/ProgressIndicator.cpp
        Widgets/ProgressIndicator.h
        Widgets/ListWidgetWithSpacers.cpp
        Widgets/ListWidgetWithSpacers.h
)

if (WIN32 AND CMAKE_BUILD_TYPE MATCHES Release)
    add_executable(nose_ui WIN32 main.cpp ${SOURCE_FILES})
else ()
    add_executable(nose_ui main.cpp ${SOURCE_FILES})
endif ()
target_link_libraries(nose_ui PRIVATE Qt::Core Qt::Gui Qt::Widgets Qt::SerialBus Qt::Charts Qt6::Svg Qt6::SvgWidgets ${LIBMODBUS_LIB})

qt_add_resources(nose_ui "resources" PREFIX "/" FILES ../resources/stylesheet.css ../resources/logo.png ../resources/temperature_icon.png ../resources/humidity_icon.png)

install(TARGETS nose_ui DESTINATION bin)

message(${CMAKE_BUILD_TYPE})
if (WIN32 AND CMAKE_BUILD_TYPE MATCHES Release)
    include(${CMAKE_SOURCE_DIR}/tools/windeployqt.cmake)
    windeployqt(nose_ui bin)

    set(DLL_FILES
            "libgcc_s_seh-1.dll"
            "libstdc++-6.dll"
            "libwinpthread-1.dll"
            "libharfbuzz-0.dll"
            "libfreetype-6.dll"
            "libmd4c.dll"
            "libpng16-16.dll"
            "libdouble-conversion.dll"
            "zlib1.dll"
            "libb2-1.dll"
            "libpcre2-16-0.dll"
            "libzstd.dll"
            "libbrotlidec.dll"
            "libbz2-1.dll"
            "libbrotlicommon.dll"
            "libglib-2.0-0.dll"
            "libintl-8.dll"
            "libgraphite2.dll"
            "libpcre2-8-0.dll"
            "libiconv-2.dll"
            "libicuin77.dll"
            "libicuuc77.dll"
            "libicudt77.dll"

            "libmodbus-5.dll"
    )

    get_filename_component(COMPILER_DIR ${CMAKE_CXX_COMPILER} DIRECTORY)
    foreach (DLL_FILE IN LISTS DLL_FILES)
        add_custom_command(
                TARGET nose_ui POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${COMPILER_DIR}/${DLL_FILE}"
                "${CMAKE_CURRENT_BINARY_DIR}/${DLL_FILE}"
                COMMENT "Copying ${DLL_FILE} to build directory"
        )
    endforeach ()
endif ()