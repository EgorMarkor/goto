#include "TablePage.h"

#include <QHeaderView>
#include <QFileDialog>
#include <QCheckBox>
#include <QScrollBar>
#include <QGraphicsColorizeEffect>
#include <QMenu>

#include "App.h"
#include "Misc/WidgetsFactory.h"
#include "Widgets/ConfirmButton.h"

TablePage::TablePage(QWidget *parent) : QWidget(parent) {
    setObjectName("TablePage");

    auto fixRowButton = WidgetsFactory::getQPushButton("Fix row");

    const QFontMetrics fontMetrics(QApplication::font());
    fixRowWidget = WidgetsFactory::getQLabel();
    fixRowWidget->setFixedWidth(fontMetrics.boundingRect("999999").width());

    auto effect = new QGraphicsColorizeEffect(fixRowWidget);
    effect->setColor(QColor("transparent"));
    fixRowWidget->setGraphicsEffect(effect);

    auto animation = new QPropertyAnimation(effect, "color");
    animation->setDuration(1200);
    animation->setLoopCount(3);
    animation->setKeyValueAt(0.0, QColor("transparent"));
    animation->setKeyValueAt(0.5, QColor("#e84d53"));
    animation->setKeyValueAt(1.0, QColor("transparent"));
    connect(fixRowButton, &QPushButton::released, this, &TablePage::fixRow);

    connect(&App::notifier, &Notifier::measureStarted, this, &TablePage::fixRow);

    connect(&App::notifier, &Notifier::valveStateChanged, [this, animation](){
        fixRow();

        if (animation->state() == QAbstractAnimation::Running) {
            animation->stop();
        }
        animation->start();
    });

    auto labelWidget = WidgetsFactory::getQComboBox({"dry_air", "ethanol", "acetone", "methanol", "ammonia", "water"});
    labelWidget->setEditable(true);

    auto applyLabelButton = WidgetsFactory::getQPushButton("Apply label");
    connect(applyLabelButton, &QPushButton::released, this, [this, labelWidget]() {
        tableModel->setCurrentLabel(fixedRowIndex, labelWidget->currentText());
    });

    connect(&App::notifier, &Notifier::programStageFinished, [this, labelWidget](const QString &label){
        labelWidget->setCurrentText(label);
        tableModel->setCurrentLabel(fixedRowIndex ? fixedRowIndex - 1 : 0, label); // TODO: possibly weird logic
    });

    auto precisionWidget = WidgetsFactory::getQLineEdit();
    precisionWidget->setValidator(new QIntValidator(2, std::numeric_limits<int>::max()));
    precisionWidget->setText(QString::number(App::data.userSettings.precision));
    precisionWidget->setFixedWidth(50);
    connect(precisionWidget, &QLineEdit::textChanged, [](const QString &value) {
        App::data.userSettings.precision = value.toInt();
    });

    auto recognizeCheckBox = new QCheckBox("Recognize");
    recognizeCheckBox->setChecked(false);

    auto autoscrollCheckBox = new QCheckBox("Autoscroll");
    autoscrollCheckBox->setChecked(true);

    auto exportCSVButton = WidgetsFactory::getQPushButton("Export to CSV");
    connect(exportCSVButton, &QPushButton::released, this, &TablePage::dumpCSV);

    auto exportSRSButton = WidgetsFactory::getQPushButton("Export to SRS");
    connect(exportSRSButton, &QPushButton::released, this, &TablePage::dumpSRS);

    auto saveButton = WidgetsFactory::getQPushButton("Save");
    connect(saveButton, &QPushButton::released, this, &TablePage::saveTable);

    auto loadButton = WidgetsFactory::getQPushButton("Load");
    connect(loadButton, &QPushButton::released, this, &TablePage::loadTable);

    auto clearButton = new ConfirmButton;
    clearButton->setIcon(style()->standardIcon(QStyle::StandardPixmap::SP_TrashIcon));
    connect(clearButton, &ConfirmButton::confirmed, [](){
        App::labelsTimings.clear();
    });
    connect(&App::notifier, &Notifier::measureStarted, [loadButton, clearButton]() {
        loadButton->setEnabled(false);
        clearButton->setEnabled(false);
    });
    connect(&App::notifier, &Notifier::measureStopped, [loadButton, clearButton]() {
        loadButton->setEnabled(true);
        clearButton->setEnabled(true);
    });

    recognizedTableModel = new RecognizedTableModel(this);
    connect(&App::notifier, &Notifier::timerTicked, recognizedTableModel, &RecognizedTableModel::updateOnTimer);
    connect(clearButton, &ConfirmButton::confirmed, recognizedTableModel, &RecognizedTableModel::clear);

    recognizedTableWidget = new QTableView;
    recognizedTableWidget->setObjectName("MeasureTable");
    recognizedTableWidget->setModel(recognizedTableModel);
    recognizedTableWidget->horizontalHeader()->setSectionsClickable(false);
    recognizedTableWidget->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeMode::Fixed);
    recognizedTableWidget->verticalHeader()->setSectionsClickable(false);
    recognizedTableWidget->verticalHeader()->setSectionResizeMode(QHeaderView::ResizeMode::Fixed);
    recognizedTableWidget->setFixedWidth(150);
    recognizedTableWidget->setColumnWidth(0, 140);

    connect(recognizedTableModel, &QAbstractListModel::layoutChanged, [this, autoscrollCheckBox]() {
        if (autoscrollCheckBox->isChecked()) {
            recognizedTableWidget->scrollToBottom();
        }
    });

    tableModel = new TableModel(this);
    connect(&App::notifier, &Notifier::measureStarted, tableModel, &TableModel::prepareToFillTable);
    connect(&App::notifier, &Notifier::timerTicked, tableModel, &TableModel::updateOnTimer);
    connect(clearButton, &ConfirmButton::confirmed, tableModel, &TableModel::clear);

    tableWidget = new QTableView;
    tableWidget->setObjectName("MeasureTable");
    tableWidget->setModel(tableModel);

    tableWidget->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeMode::Fixed);
    tableWidget->horizontalHeader()->setContextMenuPolicy(Qt::CustomContextMenu);
    QObject::connect(tableWidget->horizontalHeader(), &QWidget::customContextMenuRequested, [this](const QPoint &pos) {
        if (App::boardData.commands.start) {
            return;
        }

        int col = tableWidget->horizontalHeader()->logicalIndexAt(pos);
        if (col < 0) {
            return;
        }

        QString headerText = tableModel->headerData(col, Qt::Horizontal, Qt::DisplayRole).toString();
        QMenu menu;
        QAction *deleteAction = menu.addAction(QString("Clear %1 column").arg(headerText));
        QAction *chosen = menu.exec(tableWidget->horizontalHeader()->mapToGlobal(pos));
        if (chosen == deleteAction) {
            tableModel->clearColumn(col);

            emit App::notifier.tableUpdated();
        }
    });

    tableWidget->verticalHeader()->setSectionResizeMode(QHeaderView::ResizeMode::Fixed);
    tableWidget->verticalHeader()->setContextMenuPolicy(Qt::CustomContextMenu);

    QObject::connect(tableWidget->verticalHeader(), &QWidget::customContextMenuRequested, [this](const QPoint &pos) {
        if (App::boardData.commands.start) {
            return;
        }

        int row = tableWidget->verticalHeader()->logicalIndexAt(pos);
        if (row < 0) {
            return;
        }

        QString headerText = tableModel->headerData(row, Qt::Vertical, Qt::DisplayRole).toString();
        QMenu menu;
        QAction *deleteAction = menu.addAction(QString("Delete %1 row").arg(headerText));
        QAction *chosen = menu.exec(tableWidget->verticalHeader()->mapToGlobal(pos));
        if (chosen == deleteAction) {
            tableModel->removeRow(row);
            recognizedTableModel->removeRow(row);

            emit App::notifier.tableUpdated();
        }
    });

    tableWidget->setColumnWidth(1, fontMetrics.boundingRect(tableModel->datetimeMask).width());
    tableWidget->setColumnWidth(2, fontMetrics.boundingRect("12345678901234567890").width());

    connect(tableModel, &QAbstractListModel::layoutChanged, [this, autoscrollCheckBox]() {
        if (autoscrollCheckBox->isChecked()) {
            tableWidget->scrollToBottom();
        }
    });

    connect(recognizedTableWidget->verticalScrollBar(), &QScrollBar::valueChanged, tableWidget->verticalScrollBar(), &QScrollBar::setValue);
    connect(tableWidget->verticalScrollBar(), &QScrollBar::valueChanged, recognizedTableWidget->verticalScrollBar(), &QScrollBar::setValue);

    auto layout = WidgetsFactory::getLayout<QGridLayout>(this, Qt::AlignLeft | Qt::AlignTop, 0, 10);
    layout->addWidget(WidgetsFactory::mergeWidgets<QHBoxLayout>({fixRowButton, fixRowWidget, labelWidget, applyLabelButton,
                                                                 nullptr,
                                                                 new QLabel("Precision: "), precisionWidget, recognizeCheckBox, autoscrollCheckBox, exportCSVButton, exportSRSButton, saveButton, loadButton, clearButton}), 0, 0, 1, 2);
    auto recognizedTableWidgetTile = WidgetsFactory::wrapWithTile(recognizedTableWidget, 10);
    recognizedTableWidgetTile->hide();
    layout->addWidget(recognizedTableWidgetTile, 1, 0);
    layout->addWidget(WidgetsFactory::wrapWithTile(tableWidget, {0, 10, 10, 10}), 1, 1); //TODO: figure how to fix margins
    layout->setColumnStretch(1, 20);

    connect(recognizeCheckBox, &QCheckBox::stateChanged, [recognizedTableWidgetTile](bool state) {
        recognizedTableWidgetTile->setVisible(state);
        App::recognizeChipData = state;
    });
}

void TablePage::fixRow() {
    App::labelsTimings.push_back({"", QDateTime::currentDateTime().toString(tableModel->datetimeMask)});

    fixedRowIndex = App::tableData.size();
    fixRowWidget->setText(QString::number(fixedRowIndex));
}

void TablePage::dumpCSV() {
    const QString fileName = QFileDialog::getSaveFileName(nullptr, "Save file", QDir::homePath(), "CSV files (*.csv)");
    if (fileName.isEmpty()) {
        return;
    }

    QFile file(fileName);
    if (!file.open(QFile::WriteOnly | QFile::Truncate)) {
        App::logWidget->addMessage("Export CSV", "Can't open file: " + fileName);
        return;
    }

    QTextStream textStream(&file);
    textStream.setEncoding(QStringConverter::Encoding::System);
    textStream.setRealNumberNotation(QTextStream::RealNumberNotation::FixedNotation);
    textStream.setRealNumberPrecision(2);
    auto model = tableWidget->model();
    auto recognizedModel = recognizedTableWidget->model();
    for (int i = 0; i <= LABEL_COLUMN_INDEX; i++) {
        textStream << model->headerData(i, Qt::Horizontal, Qt::DisplayRole).toString() << ';';
    }
    if (App::recognizeChipData) {
        textStream << recognizedModel->headerData(0, Qt::Horizontal, Qt::DisplayRole).toString() << ';';
    }
    for (int i = LABEL_COLUMN_INDEX + 1; i < model->columnCount(); i++) {
        textStream << model->headerData(i, Qt::Horizontal, Qt::DisplayRole).toString() << ';';
    }
    textStream << '\n';
    for (int rowIndex = 0; rowIndex < model->rowCount(); rowIndex++) {
        for (int columnIndex = 0; columnIndex <= LABEL_COLUMN_INDEX; columnIndex++) {
            textStream << model->data(model->index(rowIndex, columnIndex)).toString() << ';';
        }
        if (App::recognizeChipData) {
            textStream << recognizedModel->data(model->index(rowIndex, 0)).toString() << ';';
        }
        for (int columnIndex = LABEL_COLUMN_INDEX + 1; columnIndex < TABLE_MAIN_COLUMNS_COUNT; columnIndex++) {
            textStream << model->data(model->index(rowIndex, columnIndex)).toString() << ';';
        }
        for (int channelIndex = 0; channelIndex < CHANNELS_COUNT; channelIndex++) {
            textStream << App::tableData[rowIndex].channelsValues[channelIndex] << ';';
        }
        textStream << '\n';
    }

    App::logWidget->addMessage("Export CSV", "Saved to: " + fileName);
}

void TablePage::dumpSRS() {
    const QString fileName = QFileDialog::getSaveFileName(nullptr, "Save file", QDir::homePath(), "SRS files (*.srs)");
    if (fileName.isEmpty()) {
        return;
    }

    if (App::dumpSRS(fileName)) {
        App::logWidget->addMessage("Export SRS", "Saved to: " + fileName);
    }
}

void TablePage::saveTable() {
    const QString fileName = QFileDialog::getSaveFileName(nullptr, "Save file", QDir::homePath(), "Table data (*.tabledata)");
    if (fileName.isEmpty()) {
        return;
    }

    QFile file(fileName);
    if (!file.open(QFile::WriteOnly)) {
        App::logWidget->addMessage("Save table", "Can't open file: " + fileName);
        return;
    }

    QDataStream out(&file);
    for (auto &row: App::tableData) {
        for (const QString &str: row.stringValues) {
            out << str;
        }
        for (float value: row.channelsValues) {
            out << value;
        }
    }

    QFileInfo fileInfo(fileName);
    QString directory = fileInfo.path();
    QString baseName = fileInfo.baseName();
    auto timingsFilePath = directory + "/" + baseName + "_labels_timings.csv";
    QFile timingsFile(timingsFilePath);
    if (!timingsFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
        std::cerr << "Failed to open file for writing." << std::endl;
        return;
    }

    QTextStream timingsOut(&timingsFile);
    timingsOut << "Label;Timing\n";
    for (const auto &labelTiming: App::labelsTimings) {
        timingsOut << labelTiming.label << ';' << labelTiming.timing << '\n';
    }

    App::logWidget->addMessage("Save table", "Saved to: " + fileName);
}

void TablePage::loadTable() {
    const QString fileName = QFileDialog::getOpenFileName(nullptr, "Load file", QDir::homePath(), "Table data (*.tabledata)");
    if (fileName.isEmpty()) {
        return;
    }

    QFile file(fileName);
    if (!file.open(QFile::ReadOnly)) {
        App::logWidget->addMessage("Load table", "Can't open file: " + fileName);
        return;
    }

    tableModel->clear();

    QDataStream in(&file);
    while (!in.atEnd()) {
        auto &row = App::tableData.emplace_back();
        for (QString &str: row.stringValues) {
            in >> str;
        }
        for (float &value: row.channelsValues) {
            in >> value;
        }
    }

    tableModel->load();

    App::logWidget->addMessage("Load table", "Loaded from: " + fileName);
}

QColor TablePage::getNewLabelRowColor() const {
    return tableModel->getNewLabelRowColor();
}

void TablePage::setNewLabelRowColor(QColor value) {
    tableModel->setNewLabelRowColor(value);
}
