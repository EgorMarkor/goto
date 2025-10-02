#pragma once

#include <QWidget>
#include <QListWidget>
#include <QLabel>
#include <QStackedWidget>

class DashboardsPage : public QWidget {
    QListWidget *dashboardListWidget = nullptr;
    QStackedWidget *dashboardsWidget = nullptr;

public:
    explicit DashboardsPage(QWidget *parent = nullptr);
};