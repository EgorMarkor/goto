#pragma once

#include <QApplication>
#include <QCheckBox>
#include <QClipboard>
#include <QComboBox>
#include <QFormLayout>
#include <QLabel>
#include <QLayout>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QRadioButton>
#include <QSpinBox>
#include <QStackedWidget>

#include "Widgets/ClickableLabel.h"
#include "Widgets/ToggleButton.h"

class WidgetsFactory {
public:
    static QLabel *getHeader(const QString &text, int lvl, QFlags<Qt::AlignmentFlag> alignment = Qt::AlignCenter) {
        auto header = new QLabel(text);
        header->setObjectName(QString("HeaderLvl%1").arg(lvl));
        header->setAlignment(alignment);
        return header;
    }

    static QLabel *getQLabel(const QString &text = "", QWidget *parent = nullptr) {
        auto widget = new ClickableLabel(text, parent);
        widget->setObjectName("Label");
        return widget;
    }

    static ClickableLabel *getDataLabel(const QString &text = "", QWidget *parent = nullptr) {
        auto widget = new ClickableLabel(text, parent);
        widget->setObjectName("DataLabel");
        return widget;
    }

    static ClickableLabel *getBigLabel(const QString &text = "", QWidget *parent = nullptr) {
        auto widget = new ClickableLabel(text, parent);
        widget->setObjectName("BigLabel");
        return widget;
    }

    static ToggleButton *getToggleButton(QWidget *parent = nullptr) {
        auto widget = new ToggleButton(parent);
        widget->setObjectName("ToggleButton");
        return widget;
    }

    static QPushButton *getQPushButton(const QString &text = "", QWidget *parent = nullptr) {
        auto widget = new QPushButton(text, parent);
        widget->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Preferred);
        return widget;
    }

    static QLineEdit *getQLineEdit(const QString &text = "", QWidget *parent = nullptr) {
        auto widget = new QLineEdit(text, parent);
        widget->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Preferred);
        return widget;
    }

    static QSpinBox *getQSpinBox(QWidget *parent = nullptr) {
        auto widget = new QSpinBox(parent);
        widget->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Preferred);
        return widget;
    }

    static QComboBox *getQComboBox(const QStringList &items = {}) {
        auto widget = new QComboBox;
        widget->addItems(items);
        widget->view()->window()->setWindowFlags(Qt::Popup | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint);
        widget->view()->window()->setAttribute(Qt::WA_TranslucentBackground);
        return widget;
    }

    template<class L = QLayout>
    static L *getLayout(QWidget *parent, QFlags<Qt::AlignmentFlag> alignment = Qt::AlignLeft | Qt::AlignTop, int margin = 0, int spacing = 5) {
        auto layout = new L(parent);
        layout->setAlignment(alignment);
        layout->setContentsMargins(margin, margin, margin, margin);
        layout->setSpacing(spacing);
        return layout;
    }

    static QFormLayout *getQFormLayout(QWidget *parent, QFlags<Qt::AlignmentFlag> alignment = Qt::AlignLeft | Qt::AlignTop, int margin = 0, int spacing = 5) {
        auto layout = WidgetsFactory::getLayout<QFormLayout>(parent, alignment, margin, spacing);
        layout->setFieldGrowthPolicy(QFormLayout::FieldGrowthPolicy::FieldsStayAtSizeHint);
        return layout;
    }

    template<class L = QLayout>
    static QWidget *mergeWidgets(const QList<QWidget *> &widgets, QFlags<Qt::AlignmentFlag> alignment = Qt::AlignLeft | Qt::AlignTop, int margin = 5, bool useAlignmentForWidgets = false) {
        auto widget = new QWidget;
        auto layout = WidgetsFactory::getLayout<L>(widget, alignment, margin);
        for (auto listWidget: widgets) {
            if (listWidget) {
                if (useAlignmentForWidgets) {
                    layout->addWidget(listWidget, 0, alignment);
                } else {
                    layout->addWidget(listWidget);
                }
            } else {
                layout->addStretch(0);
            }
        }
        layout->addSpacing(0);

        return widget;
    }

    static QWidget *mergeWidgetsInForm(const QList<QPair<QString, QWidget *>> &widgets) {
        auto widget = new QWidget;
        auto layout = WidgetsFactory::getQFormLayout(widget);
        layout->setFieldGrowthPolicy(QFormLayout::FieldGrowthPolicy::FieldsStayAtSizeHint);
        for (auto &[label, listWidget]: widgets) {
            if (label == "") {
                layout->addRow(listWidget);
            } else {
                layout->addRow(label, listWidget);
            }
        }

        return widget;
    }

    static QWidget *wrap(QWidget *widgetToWrap, QFlags<Qt::AlignmentFlag> alignment = Qt::AlignLeft | Qt::AlignTop) {
        auto widget = new QWidget;
        auto layout = WidgetsFactory::getLayout<QHBoxLayout>(widget, alignment);
        layout->addWidget(widgetToWrap);

        return widget;
    }

    static QWidget *setTileStyle(QWidget *widget, const QMargins &margins) {
        widget->setObjectName("TileWidget");
        widget->setSizePolicy(QSizePolicy::MinimumExpanding, QSizePolicy::MinimumExpanding);
        if (widget->layout()) {
            widget->layout()->setContentsMargins(margins);
        }

        return widget;
    }

    static QWidget *setTileStyle(QWidget *widget, int margin = 5) {
        return setTileStyle(widget, {margin, margin, margin, margin});
    }

    static QWidget *wrapWithTile(QWidget *widget, const QMargins &margins) {
        return setTileStyle(wrap(widget), margins);
    }

    static QWidget *wrapWithTile(QWidget *widget, int margin = 5) {
        return setTileStyle(wrap(widget), margin);
    }

    static QWidget *getSpacerWidget(int w, int h = 1) {
        auto widget = new QWidget;
        widget->setFixedSize(w, h);
        return widget;
    }
};