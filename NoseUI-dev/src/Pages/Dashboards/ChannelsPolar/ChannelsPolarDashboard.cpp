#include "ChannelsPolarDashboard.h"

#include <QCheckBox>
#include <QFileDialog>

#include "App.h"
#include "ChannelsPolarChart.h"
#include "ChannelsPolarChartView.h"
#include "ChannelsPolarChartSeriesViewsWidget.h"
#include "Misc/WidgetsFactory.h"

QPixmap createPixmapFromWidget(QWidget *widget) {
    QSize size = widget->size();
    QPixmap pixmap(size);
    QPainter painter(&pixmap);
    painter.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
    widget->render(&painter);
    painter.end();
    return pixmap;
}

ChannelsPolarDashboard::ChannelsPolarDashboard(QWidget *parent): CustomWidget(parent) {
    auto channelsPolarChart = new ChannelsPolarChart;
    auto channelsPolarChartView = new ChannelsPolarChartView(channelsPolarChart);
    //    channelsPolarChartView->setBackgroundRole(QPalette::NoRole);
    channelsPolarChartView->setBackgroundBrush(QBrush("#293239"));
    channelsPolarChartView->setRenderHint(QPainter::Antialiasing);

    auto channelsPolarChartSeriesViewsWidget = new ChannelsPolarChartSeriesViewsWidget;
    connect(channelsPolarChartSeriesViewsWidget, &ChannelsPolarChartSeriesViewsWidget::seriesViewCreated, channelsPolarChart, &ChannelsPolarChart::addSeriesView);
    connect(channelsPolarChartSeriesViewsWidget, &ChannelsPolarChartSeriesViewsWidget::seriesViewChanged, channelsPolarChart, &ChannelsPolarChart::redrawSeries);
    connect(channelsPolarChartSeriesViewsWidget, &ChannelsPolarChartSeriesViewsWidget::seriesViewRecalculated, channelsPolarChart, &ChannelsPolarChart::updateSeries);
    channelsPolarChartSeriesViewsWidget->addDefaultSeriesViews();

    auto measuresCountWidget = WidgetsFactory::getHeader("0", 2, Qt::AlignLeft);

    auto createRadioButton = [channelsPolarChartSeriesViewsWidget](const QString &text, SeriesView::ViewMode mode) {
        auto radioButton = new QRadioButton(text);
        connect(radioButton, &QRadioButton::released, [channelsPolarChartSeriesViewsWidget, mode]() {
            channelsPolarChartSeriesViewsWidget->setViewMode(mode);
        });
        return radioButton;
    };

    auto relButton = createRadioButton("rel", SeriesView::Rel);
    relButton->setChecked(true);
    auto diffButton = createRadioButton("diff", SeriesView::Diff);
    auto rawButton = createRadioButton("raw", SeriesView::Raw);

    auto scaleWidget = WidgetsFactory::getQLineEdit();
    auto validator = new QDoubleValidator(0.0, std::numeric_limits<double>::max(), 20);
    validator->setLocale(QLocale(QLocale::English));
    scaleWidget->setValidator(validator);
    connect((QValueAxis *)channelsPolarChart->axes(QPolarChart::PolarOrientationRadial)[0], &QValueAxis::rangeChanged, [scaleWidget](qreal min, qreal max) {
        scaleWidget->setText(QString::number(max));
    });
    auto setScaleButton = WidgetsFactory::getQPushButton("Set");
    connect(setScaleButton, &QPushButton::released, [channelsPolarChart, scaleWidget]() {
        channelsPolarChart->setRadialMaximum(scaleWidget->text().toDouble());
    });
    auto autoscaleCheckBox = new QCheckBox("Auto");
    connect(autoscaleCheckBox, &QCheckBox::stateChanged, [channelsPolarChartView, channelsPolarChart, scaleWidget, setScaleButton](bool state) {
        channelsPolarChartView->enableZoom(!state);
        channelsPolarChart->enableRadialFixing(state);
        scaleWidget->setEnabled(!state);
        setScaleButton->setEnabled(!state);
    });
    autoscaleCheckBox->setChecked(true);

    auto saveScreenshotButton = WidgetsFactory::getQPushButton("Save");
    connect(saveScreenshotButton, &QPushButton::released, [channelsPolarChartView]() {
        QString filePath = QFileDialog::getSaveFileName(nullptr, "Save PNG File", QDir::homePath(), "PNG Files (*.png)");
        if (!filePath.isEmpty()) {
            QPixmap pixmap = createPixmapFromWidget(channelsPolarChartView);
            pixmap.save(filePath, "PNG");
        }
    });
    auto copyScreenshotButton = WidgetsFactory::getQPushButton("Copy");
    connect(copyScreenshotButton, &QPushButton::released, [channelsPolarChartView]() {
        QPixmap pixmap = createPixmapFromWidget(channelsPolarChartView);
        QClipboard *clipboard = QGuiApplication::clipboard();
        clipboard->setPixmap(pixmap);
    });

    auto toolsWidget = new QWidget;
    auto toolsWidgetLayout = WidgetsFactory::getLayout<QVBoxLayout>(toolsWidget);
    toolsWidgetLayout->addWidget(WidgetsFactory::mergeWidgets<QHBoxLayout>({WidgetsFactory::getHeader("Measures count: ", 2, Qt::AlignLeft), measuresCountWidget}));
    toolsWidgetLayout->addWidget(WidgetsFactory::getHeader("View mode", 3, Qt::AlignLeft));
    toolsWidgetLayout->addWidget(WidgetsFactory::mergeWidgets<QHBoxLayout>({relButton, diffButton, rawButton}));
    toolsWidgetLayout->addWidget(WidgetsFactory::getHeader("Radial axis scale", 3, Qt::AlignLeft));
    toolsWidgetLayout->addWidget(WidgetsFactory::mergeWidgets<QHBoxLayout>({scaleWidget, setScaleButton, autoscaleCheckBox}));
    toolsWidgetLayout->addWidget(WidgetsFactory::getHeader("Screenshots", 3, Qt::AlignLeft));
    toolsWidgetLayout->addWidget(WidgetsFactory::mergeWidgets<QHBoxLayout>({saveScreenshotButton, copyScreenshotButton}));

    connect(&App::notifier, &Notifier::tableCleared, [measuresCountWidget, channelsPolarChart, channelsPolarChartSeriesViewsWidget]() {
        measuresCountWidget->setText("0");
        channelsPolarChart->clearSeriesViews();
        channelsPolarChartSeriesViewsWidget->updateTableRowsRanges(0);
    });

    auto updateWidgets = [measuresCountWidget, channelsPolarChartSeriesViewsWidget](size_t rowsCount) {
        measuresCountWidget->setText(QString::number(rowsCount));
        channelsPolarChartSeriesViewsWidget->updateTableRowsRanges((int)rowsCount);
        channelsPolarChartSeriesViewsWidget->updateDefaultSeriesViews((int)rowsCount);
    };

    connect(&App::notifier, &Notifier::tableLoaded, [updateWidgets]() {
        updateWidgets(App::tableData.size());
    });

    connect(&App::notifier, &Notifier::tableUpdated, [updateWidgets]() {
        updateWidgets(App::tableData.size());
    });

    connect(&App::notifier, &Notifier::tableRowFinished, [updateWidgets]() {
        updateWidgets(App::tableData.size() - 1);
    });

    auto leftViewComboBox = WidgetsFactory::getQComboBox();
    auto compareButton = WidgetsFactory::getQPushButton("Compare");
    auto normalizeWidget = new QCheckBox("Normalize");
    auto rightViewComboBox = WidgetsFactory::getQComboBox();
    auto compareResultWidget = WidgetsFactory::getDataLabel();
    connect(channelsPolarChartSeriesViewsWidget, &ChannelsPolarChartSeriesViewsWidget::seriesViewCreated, [leftViewComboBox, rightViewComboBox](SeriesView *seriesView) {
        QVariant data;
        data.setValue((void *)seriesView);
        leftViewComboBox->addItem(seriesView->name, data);
        rightViewComboBox->addItem(seriesView->name, data);
    });
    connect(channelsPolarChartSeriesViewsWidget, &ChannelsPolarChartSeriesViewsWidget::seriesViewDeleted, channelsPolarChart, [leftViewComboBox, rightViewComboBox](SeriesView *seriesView) {
        const int viewsCount = leftViewComboBox->count();
        for (int viewIndex = 0; viewIndex < viewsCount; viewIndex++) {
            auto itemSeriesView = (SeriesView *)leftViewComboBox->itemData(viewIndex).value<void *>();
            if (itemSeriesView == seriesView) {
                leftViewComboBox->removeItem(viewIndex);
                rightViewComboBox->removeItem(viewIndex);
                break;
            }
        }
    });
    connect(channelsPolarChartSeriesViewsWidget, &ChannelsPolarChartSeriesViewsWidget::seriesViewChangedName, [leftViewComboBox, rightViewComboBox](SeriesView *seriesView) {
        const int viewsCount = leftViewComboBox->count();
        for (int viewIndex = 0; viewIndex < viewsCount; viewIndex++) {
            auto itemSeriesView = (SeriesView *)leftViewComboBox->itemData(viewIndex).value<void *>();
            if (itemSeriesView == seriesView) {
                leftViewComboBox->setItemText(viewIndex, seriesView->name);
                rightViewComboBox->setItemText(viewIndex, seriesView->name);
                break;
            }
        }
    });
    connect(compareButton, &QPushButton::released, [leftViewComboBox, rightViewComboBox, compareResultWidget, normalizeWidget]() {
        auto seriesView1 = (SeriesView *)leftViewComboBox->currentData().value<void *>();
        auto seriesView2 = (SeriesView *)rightViewComboBox->currentData().value<void *>();
        if (seriesView1 == nullptr || seriesView2 == nullptr) {
            return;
        }

        const float max1 = normalizeWidget->isChecked() ? *std::max_element(seriesView1->channelsValues.begin(), seriesView1->channelsValues.end()) : 1.0f;
        const float max2 = normalizeWidget->isChecked() ? *std::max_element(seriesView2->channelsValues.begin(), seriesView2->channelsValues.end()) : 1.0f;
        double meanError = 0.0;
        double maxError = 0.0;
        int maxErrorIndex = -1;
        int skippedChannels = 0;
        QString allChannelsResult;
        QTextStream textStream(&allChannelsResult);
        textStream.setRealNumberNotation(QTextStream::RealNumberNotation::FixedNotation);
        textStream.setRealNumberPrecision(1);
        for (int channelIndex = 0; channelIndex < CHANNELS_COUNT; channelIndex++) {
            const float rawValue1 = seriesView1->channelsValues[channelIndex];
            const float rawValue2 = seriesView2->channelsValues[channelIndex];
            if (rawValue1 == 1.0 || rawValue2 == 1.0) {
                skippedChannels++;
                continue;
            }

            const float value1 = seriesView1->channelsValues[channelIndex] / max1;
            const float value2 = seriesView2->channelsValues[channelIndex] / max2;
            const float error = std::fabs(value1 - value2) / (seriesView1->leftIndex < seriesView2->leftIndex ? value1 : value2);
            if (error > maxError) {
                maxError = error;
                maxErrorIndex = channelIndex;
            }
            meanError += error;
            textStream << channelIndex + 1 << ": " << error * 100 << "% ";
        }
        meanError /= float(CHANNELS_COUNT - skippedChannels);
        compareResultWidget->setText("Mean error: " + QString::number(meanError * 100, 'f', 1) +
                                     "%\nMax error: " + QString::number(maxError * 100, 'f', 1) + "% (" + QString::number(maxErrorIndex + 1) + " channel)");
        App::logWidget->addMessage("Compare", allChannelsResult);
    });

    auto compareSeriesViewsWidget = new QWidget;
    auto compareSeriesViewsWidgetLayout = WidgetsFactory::getLayout<QVBoxLayout>(compareSeriesViewsWidget);
    compareSeriesViewsWidgetLayout->addWidget(WidgetsFactory::mergeWidgets<QHBoxLayout>({leftViewComboBox, compareButton, normalizeWidget, rightViewComboBox}));
    compareSeriesViewsWidgetLayout->addWidget(compareResultWidget);

    auto layout = WidgetsFactory::getLayout<QGridLayout>(this, Qt::AlignCenter, 0, 10);
    layout->addWidget(WidgetsFactory::getHeader("Chart", 2), 0, 0);
    layout->addWidget(WidgetsFactory::wrapWithTile(channelsPolarChartView, 10), 1, 0);
    layout->addWidget(WidgetsFactory::getHeader("Tools", 2), 0, 1);
    layout->addWidget(WidgetsFactory::mergeWidgets<QVBoxLayout>({WidgetsFactory::setTileStyle(toolsWidget),
                                                                 WidgetsFactory::getHeader("Series views", 2),
                                                                 channelsPolarChartSeriesViewsWidget,
                                                                 WidgetsFactory::getHeader("Compare views", 2),
                                                                 WidgetsFactory::setTileStyle(compareSeriesViewsWidget),
                                                                 nullptr}), 1, 1);
    layout->setColumnStretch(0, 6);
    layout->setColumnStretch(1, 4);
}
