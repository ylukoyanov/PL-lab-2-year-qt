#include <QApplication>
#include <QMainWindow>
#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QLabel>
#include <QPushButton>
#include <QComboBox>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QTableWidget>
#include <QHeaderView>
#include <QFileDialog>
#include <QMessageBox>
#include <QStatusBar>
#include <QProgressBar>
#include <QSlider>
#include <QCheckBox>
#include <QTableWidgetItem>
#include <QPainter>
#include <QBrush>
#include <QLinearGradient>
#include <QFuture>
#include <QFutureWatcher>
#include <QtConcurrent>
#include <QMetaObject>
#include <QScrollArea>
#include "imageinfowidget.h"
#include "filter.h"
#include "jpeghandler.h"

QImage createTestImage() {
    QImage image(400, 400, QImage::Format_RGB32);
    QPainter painter(&image);
    painter.fillRect(0, 0, 400, 400, Qt::white);
    painter.setBrush(QBrush(QColor(255, 0, 0)));
    painter.drawEllipse(50, 50, 80, 80);
    painter.setBrush(QBrush(QColor(0, 255, 0)));
    painter.drawEllipse(150, 50, 80, 80);
    painter.setBrush(QBrush(QColor(0, 0, 255)));
    painter.drawEllipse(250, 50, 80, 80);
    
    for (int y = 0; y < 10; ++y) {
        for (int x = 0; x < 10; ++x) {
            if ((x + y) % 2 == 0) {
                painter.fillRect(x * 20 + 100, y * 20 + 200, 20, 20, Qt::black);
            }
        }
    }
    
    QLinearGradient gradient(0, 150, 400, 150);
    gradient.setColorAt(0, QColor(255, 255, 0));
    gradient.setColorAt(1, QColor(255, 0, 255));
    painter.fillRect(0, 150, 400, 40, gradient);
    painter.end();
    return image;
}

class MainAppWindow : public QMainWindow, public IProgressObserver {
    Q_OBJECT
public:
    explicit MainAppWindow(QWidget *parent = nullptr);
    ~MainAppWindow();
    
    void onProgressUpdate(int current, int total) override {
        qDebug() << "JPEG Observer: scan" << current << "of" << total;
    }
    
    void onOperationComplete() override {
        qDebug() << "JPEG Observer: load complete";
    }
    
private:
    void setupUI();
    void setupJpegControls();
    void connectSignals();
    
    void applyImageOperation();
    void saveResult();
    void resetImage();
    void loadJpegImage();
    void saveJpegImage();
    void loadNextJpegScan();
    
    QScrollArea *scrollArea;
    QWidget *scrollWidget;
    
    QLabel *originalLabel;
    QLabel *filteredLabel;
    QLabel *originalTitle;
    QLabel *filteredTitle;
    ImageInfoWidget *infoWidget;
    
    QComboBox *operationCombo;
    QPushButton *applyButton;
    QPushButton *saveButton;
    QPushButton *resetButton;
    
    QSpinBox *widthSpinBox;
    QSpinBox *heightSpinBox;
    QTableWidget *kernelTable;
    QSpinBox *windowSizeSpinBox;
    QDoubleSpinBox *kSpinBox;
    
    QPushButton *loadJpegButton;
    QPushButton *saveJpegButton;
    QPushButton *nextScanButton;
    QCheckBox *progressiveCheckBox;
    QCheckBox *optimizeCheckBox;
    QSlider *qualitySlider;
    QLabel *qualityLabel;
    QLabel *jpegStatusLabel;
    
    QStatusBar *statusBar;
    QProgressBar *progressBar;
    
    QImage originalImage;
    QImage filteredImage;
    
    JpegProgressiveLoader *jpegLoader;
    IntegerDCT intDCT;
    FastDCT fastDCT;
    FloatDCT floatDCT;
};

MainAppWindow::MainAppWindow(QWidget *parent)
    : QMainWindow(parent), jpegLoader(new JpegProgressiveLoader(this)) {
    
    setWindowTitle("Обработка изображений + JPEG Progressive");
    
    setupUI();
    setupJpegControls();
    connectSignals();
    
    jpegLoader->addObserver(this);
    
    originalImage = createTestImage();
    filteredImage = originalImage.copy();
    originalLabel->setPixmap(QPixmap::fromImage(originalImage));
    filteredLabel->setPixmap(QPixmap::fromImage(originalImage));
    infoWidget->setImage(originalImage);
}

MainAppWindow::~MainAppWindow() {
    jpegLoader->removeObserver(this);
}

void MainAppWindow::setupUI() {
    scrollArea = new QScrollArea(this);
    scrollArea->setWidgetResizable(true);
    scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    
    scrollWidget = new QWidget();
    QVBoxLayout *mainLayout = new QVBoxLayout(scrollWidget);
    
    QGroupBox *imageBox = new QGroupBox("Изображения", scrollWidget);
    QHBoxLayout *imageLayout = new QHBoxLayout(imageBox);
    
    QVBoxLayout *originalLayout = new QVBoxLayout();
    originalTitle = new QLabel("Оригинальное изображение");
    originalTitle->setAlignment(Qt::AlignCenter);
    originalLabel = new QLabel();
    originalLabel->setMinimumSize(350, 350);
    originalLabel->setMaximumSize(400, 400);
    originalLabel->setScaledContents(true);
    originalLabel->setFrameStyle(QFrame::Box | QFrame::Plain);
    originalLayout->addWidget(originalTitle);
    originalLayout->addWidget(originalLabel);
    
    QVBoxLayout *filteredLayout = new QVBoxLayout();
    filteredTitle = new QLabel("Изображение после обработки");
    filteredTitle->setAlignment(Qt::AlignCenter);
    filteredLabel = new QLabel();
    filteredLabel->setMinimumSize(350, 350);
    filteredLabel->setMaximumSize(400, 400);
    filteredLabel->setScaledContents(true);
    filteredLabel->setFrameStyle(QFrame::Box | QFrame::Plain);
    filteredLayout->addWidget(filteredTitle);
    filteredLayout->addWidget(filteredLabel);
    
    imageLayout->addLayout(originalLayout);
    imageLayout->addLayout(filteredLayout);
    imageBox->setLayout(imageLayout);
    
    infoWidget = new ImageInfoWidget();
    
    QGroupBox *operationBox = new QGroupBox("Выбор операции", scrollWidget);
    QHBoxLayout *operationLayout = new QHBoxLayout(operationBox);
    
    QLabel *operationLabel = new QLabel("Операция:");
    operationCombo = new QComboBox();
    operationCombo->addItem("Преобразование в полутоновое (BT.601-7)");
    operationCombo->addItem("Преобразование в полутоновое (BT.709-6)");
    operationCombo->addItem("Бинаризация: Алгоритм Оцу");
    operationCombo->addItem("Бинаризация: Алгоритм Хуанга");
    operationCombo->addItem("Бинаризация: Алгоритм Ниблака");
    operationCombo->addItem("Бинаризация: Алгоритм ИСОМАД");
    operationCombo->addItem("Фильтр: Размытие (Gaussian Blur 5×5)");
    operationCombo->addItem("Фильтр: Увеличение резкости 3×3");
    operationCombo->addItem("Фильтр: Выделение краёв 3×3");
    operationCombo->addItem("Фильтр: Эффект рельефа 3×3");
    operationCombo->addItem("Пользовательский фильтр");
    
    applyButton = new QPushButton("Применить");
    applyButton->setMinimumHeight(35);
    saveButton = new QPushButton("Сохранить результат");
    saveButton->setMinimumHeight(35);
    resetButton = new QPushButton("Сброс");
    resetButton->setMinimumHeight(35);
    
    operationLayout->addWidget(operationLabel);
    operationLayout->addWidget(operationCombo);
    operationLayout->addWidget(applyButton);
    operationLayout->addWidget(saveButton);
    operationLayout->addWidget(resetButton);
    operationBox->setLayout(operationLayout);
    
    QGroupBox *filterParamsBox = new QGroupBox("Параметры фильтра", scrollWidget);
    QVBoxLayout *filterParamsLayout = new QVBoxLayout(filterParamsBox);
    
    QHBoxLayout *sizeLayout = new QHBoxLayout();
    QLabel *sizeLabel = new QLabel("Размер ядра:");
    widthSpinBox = new QSpinBox();
    widthSpinBox->setMinimum(1);
    widthSpinBox->setMaximum(11);
    widthSpinBox->setSingleStep(2);
    widthSpinBox->setValue(3);
    QLabel *xLabel = new QLabel("×");
    heightSpinBox = new QSpinBox();
    heightSpinBox->setMinimum(1);
    heightSpinBox->setMaximum(11);
    heightSpinBox->setSingleStep(2);
    heightSpinBox->setValue(3);
    sizeLayout->addWidget(sizeLabel);
    sizeLayout->addWidget(widthSpinBox);
    sizeLayout->addWidget(xLabel);
    sizeLayout->addWidget(heightSpinBox);
    sizeLayout->addStretch();
    
    QLabel *kernelLabel = new QLabel("Коэффициенты ядра:");
    kernelTable = new QTableWidget(3, 3);
    kernelTable->setMaximumHeight(150);
    kernelTable->horizontalHeader()->setVisible(false);
    kernelTable->verticalHeader()->setVisible(false);
    kernelTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    kernelTable->verticalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    
    QStringList sharpenValues = {"-1", "-1", "-1", "-1", "9", "-1", "-1", "-1", "-1"};
    int idx = 0;
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            kernelTable->setItem(i, j, new QTableWidgetItem(sharpenValues[idx++]));
        }
    }
    
    QHBoxLayout *niblackLayout = new QHBoxLayout();
    QLabel *windowSizeLabel = new QLabel("Размер окна (Ниблак):");
    windowSizeSpinBox = new QSpinBox();
    windowSizeSpinBox->setMinimum(3);
    windowSizeSpinBox->setMaximum(51);
    windowSizeSpinBox->setSingleStep(2);
    windowSizeSpinBox->setValue(15);
    QLabel *kLabel = new QLabel("k:");
    kSpinBox = new QDoubleSpinBox();
    kSpinBox->setMinimum(-1.0);
    kSpinBox->setMaximum(1.0);
    kSpinBox->setSingleStep(0.1);
    kSpinBox->setValue(-0.2);
    niblackLayout->addWidget(windowSizeLabel);
    niblackLayout->addWidget(windowSizeSpinBox);
    niblackLayout->addWidget(kLabel);
    niblackLayout->addWidget(kSpinBox);
    niblackLayout->addStretch();
    
    filterParamsLayout->addLayout(sizeLayout);
    filterParamsLayout->addWidget(kernelLabel);
    filterParamsLayout->addWidget(kernelTable);
    filterParamsLayout->addLayout(niblackLayout);
    filterParamsBox->setLayout(filterParamsLayout);
    
    mainLayout->addWidget(imageBox);
    mainLayout->addWidget(infoWidget);
    mainLayout->addWidget(operationBox);
    mainLayout->addWidget(filterParamsBox);
    
    scrollWidget->setLayout(mainLayout);
    scrollArea->setWidget(scrollWidget);
    setCentralWidget(scrollArea);
    
    statusBar = new QStatusBar(this);
    progressBar = new QProgressBar();
    progressBar->setRange(0, 100);
    progressBar->setValue(0);
    progressBar->setVisible(false);
    statusBar->addPermanentWidget(progressBar);
    setStatusBar(statusBar);
}

void MainAppWindow::setupJpegControls() {
    QVBoxLayout *mainLayout = qobject_cast<QVBoxLayout*>(scrollWidget->layout());
    
    QGroupBox *jpegBox = new QGroupBox("JPEG Progressive Loading/Saving", scrollWidget);
    QVBoxLayout *jpegLayout = new QVBoxLayout(jpegBox);
    
    QHBoxLayout *jpegButtonsLayout = new QHBoxLayout();
    loadJpegButton = new QPushButton("Загрузить JPEG");
    loadJpegButton->setMinimumHeight(35);
    nextScanButton = new QPushButton(">");
    nextScanButton->setMaximumWidth(50);
    nextScanButton->setEnabled(false);
    nextScanButton->setToolTip("Загрузить следующее приближение");
    saveJpegButton = new QPushButton("Сохранить как JPEG");
    saveJpegButton->setMinimumHeight(35);
    
    jpegButtonsLayout->addWidget(loadJpegButton);
    jpegButtonsLayout->addWidget(nextScanButton);
    jpegButtonsLayout->addWidget(saveJpegButton);
    
    jpegStatusLabel = new QLabel("JPEG статус: -");
    jpegStatusLabel->setStyleSheet("QLabel { color: blue; font-weight: bold; }");
    
    QGroupBox *saveSettingsBox = new QGroupBox("Настройки сохранения JPEG");
    QVBoxLayout *saveSettingsLayout = new QVBoxLayout(saveSettingsBox);
    
    progressiveCheckBox = new QCheckBox("Progressive режим");
    progressiveCheckBox->setChecked(false);
    
    optimizeCheckBox = new QCheckBox("Оптимизация (DCT optimization)");
    optimizeCheckBox->setChecked(true);
    
    QHBoxLayout *dctLayout = new QHBoxLayout();
    dctLayout->addWidget(new QLabel("Режим DCT:"));
    QComboBox *dctComboBox = new QComboBox();
    dctComboBox->addItem("Integer DCT (ISLOW)");
    dctComboBox->addItem("Fast DCT (IFAST)");
    dctComboBox->addItem("Float DCT");
    dctLayout->addWidget(dctComboBox);
    dctLayout->addStretch();
    
    QHBoxLayout *qualityLayout = new QHBoxLayout();
    qualityLayout->addWidget(new QLabel("Качество (0-100):"));
    qualitySlider = new QSlider(Qt::Horizontal);
    qualitySlider->setRange(0, 100);
    qualitySlider->setValue(90);
    qualitySlider->setTickPosition(QSlider::TicksBelow);
    qualitySlider->setTickInterval(10);
    qualityLabel = new QLabel("90");
    qualityLabel->setMinimumWidth(30);
    qualityLayout->addWidget(qualitySlider);
    qualityLayout->addWidget(qualityLabel);
    
    saveSettingsLayout->addWidget(progressiveCheckBox);
    saveSettingsLayout->addWidget(optimizeCheckBox);
    saveSettingsLayout->addLayout(dctLayout);
    saveSettingsLayout->addLayout(qualityLayout);
    
    jpegLayout->addLayout(jpegButtonsLayout);
    jpegLayout->addWidget(jpegStatusLabel);
    jpegLayout->addWidget(saveSettingsBox);
    
    jpegBox->setLayout(jpegLayout);
    mainLayout->addWidget(jpegBox);
}

void MainAppWindow::connectSignals() {
    connect(applyButton, &QPushButton::clicked, this, &MainAppWindow::applyImageOperation);
    connect(saveButton, &QPushButton::clicked, this, &MainAppWindow::saveResult);
    connect(resetButton, &QPushButton::clicked, this, &MainAppWindow::resetImage);
    
    connect(loadJpegButton, &QPushButton::clicked, this, &MainAppWindow::loadJpegImage);
    connect(saveJpegButton, &QPushButton::clicked, this, &MainAppWindow::saveJpegImage);
    connect(nextScanButton, &QPushButton::clicked, this, &MainAppWindow::loadNextJpegScan);
    connect(qualitySlider, &QSlider::valueChanged, [this](int value) {
        qualityLabel->setText(QString::number(value));
        JpegSettings::instance().setQuality(value);
    });
    
    auto updateTableSize = [this]() {
        int w = widthSpinBox->value();
        int h = heightSpinBox->value();
        kernelTable->setRowCount(h);
        kernelTable->setColumnCount(w);
        for (int i = 0; i < h; ++i) {
            for (int j = 0; j < w; ++j) {
                if (!kernelTable->item(i, j)) {
                    kernelTable->setItem(i, j, new QTableWidgetItem("0"));
                }
            }
        }
    };
    
    connect(widthSpinBox, static_cast<void(QSpinBox::*)(int)>(&QSpinBox::valueChanged), updateTableSize);
    connect(heightSpinBox, static_cast<void(QSpinBox::*)(int)>(&QSpinBox::valueChanged), updateTableSize);
    
    connect(jpegLoader, &JpegProgressiveLoader::scanLoaded, this, [this](int current, int total) {
        jpegStatusLabel->setText(QString("Progressive JPEG: скан %1 из %2").arg(current).arg(total));
        originalImage = jpegLoader->getCurrentImage();
        filteredImage = originalImage.copy();
        originalLabel->setPixmap(QPixmap::fromImage(originalImage));
        filteredLabel->setPixmap(QPixmap::fromImage(originalImage));
        infoWidget->setImage(originalImage);
    });
    
    connect(jpegLoader, &JpegProgressiveLoader::loadComplete, this, [this]() {
        nextScanButton->setEnabled(false);
        jpegStatusLabel->setText("JPEG загружен полностью");
        statusBar->showMessage("Загрузка завершена", 3000);
    });
}

void MainAppWindow::applyImageOperation() {
    progressBar->setVisible(true);
    progressBar->setValue(0);
    statusBar->showMessage("Обработка...");
    
    int operation = operationCombo->currentIndex();
    QImage currentOriginal = originalImage;
    
    auto processImage = [=]() -> QImage {
        auto updateProgress = [this](int value) {
            QMetaObject::invokeMethod(progressBar, [this, value]() {
                progressBar->setValue(value);
            }, Qt::QueuedConnection);
        };
        
        if (operation == 0) {
            return convertToGrayscaleBT601(currentOriginal);
        } else if (operation == 1) {
            return convertToGrayscaleBT709(currentOriginal);
        } else if (operation == 2) {
            QImage gray = convertToGrayscaleBT601(currentOriginal);
            return binarizeOtsu(gray, updateProgress);
        } else if (operation == 3) {
            QImage gray = convertToGrayscaleBT601(currentOriginal);
            return binarizeHuang(gray, updateProgress);
        } else if (operation == 4) {
            QImage gray = convertToGrayscaleBT601(currentOriginal);
            return binarizeNiblack(gray, windowSizeSpinBox->value(), kSpinBox->value(), updateProgress);
        } else if (operation == 5) {
            QImage gray = convertToGrayscaleBT601(currentOriginal);
            return binarizeIsodata(gray, updateProgress);
        } else {
            int w = widthSpinBox->value();
            int h = heightSpinBox->value();
            std::vector<double> kernel(w * h);
            for (int i = 0; i < h; ++i) {
                for (int j = 0; j < w; ++j) {
                    QTableWidgetItem *item = kernelTable->item(i, j);
                    if (item) {
                        kernel[i * w + j] = item->text().toDouble();
                    }
                }
            }
            QImage result = currentOriginal.copy();
            filter2D(result, kernel.data(), w, h);
            return result;
        }
    };
    
    QFutureWatcher<QImage> *watcher = new QFutureWatcher<QImage>(this);
    connect(watcher, &QFutureWatcher<QImage>::finished, [this, watcher]() {
        filteredImage = watcher->result();
        filteredLabel->setPixmap(QPixmap::fromImage(filteredImage));
        infoWidget->setImage(filteredImage);
        progressBar->setValue(100);
        progressBar->setVisible(false);
        statusBar->showMessage("Готово", 3000);
        watcher->deleteLater();
    });
    
    QFuture<QImage> future = QtConcurrent::run(processImage);
    watcher->setFuture(future);
}

void MainAppWindow::saveResult() {
    QString fileName = QFileDialog::getSaveFileName(this,
        "Сохранить изображение", "", "Изображения (*.png *.jpg *.bmp)");
    if (!fileName.isEmpty()) {
        if (filteredImage.save(fileName)) {
            QMessageBox::information(this, "Успех", "Изображение успешно сохранено!");
        } else {
            QMessageBox::warning(this, "Ошибка", "Не удалось сохранить изображение!");
        }
    }
}

void MainAppWindow::resetImage() {
    filteredImage = originalImage.copy();
    filteredLabel->setPixmap(QPixmap::fromImage(originalImage));
    infoWidget->setImage(originalImage);
    progressBar->setValue(0);
    progressBar->setVisible(false);
    statusBar->clearMessage();
}

void MainAppWindow::loadJpegImage() {
    QString filename = QFileDialog::getOpenFileName(this, "Открыть JPEG", "", "JPEG Images (*.jpg *.jpeg)");
    if (filename.isEmpty()) return;
    
    if (jpegLoader->openImage(filename)) {
        originalImage = jpegLoader->getCurrentImage();
        filteredImage = originalImage.copy();
        originalLabel->setPixmap(QPixmap::fromImage(originalImage));
        filteredLabel->setPixmap(QPixmap::fromImage(originalImage));
        infoWidget->setImage(originalImage);
        
        if (jpegLoader->isProgressive()) {
            nextScanButton->setEnabled(true);
            jpegStatusLabel->setText(QString("Progressive JPEG: скан 1"));
        } else {
            nextScanButton->setEnabled(false);
            jpegStatusLabel->setText("Baseline JPEG загружен");
        }
        
        statusBar->showMessage("JPEG загружен", 3000);
    } else {
        QMessageBox::warning(this, "Ошибка", "Не удалось загрузить JPEG");
    }
}

void MainAppWindow::saveJpegImage() {
    if (filteredImage.isNull()) {
        QMessageBox::warning(this, "Ошибка", "Нет изображения для сохранения");
        return;
    }
    
    QString filename = QFileDialog::getSaveFileName(this, "Сохранить JPEG", "", "JPEG Images (*.jpg *.jpeg)");
    if (filename.isEmpty()) return;
    
    bool progressive = progressiveCheckBox->isChecked();
    int quality = qualitySlider->value();
    
    IDCTStrategy *strategy = &intDCT; 
    
    if (JpegSaver::saveImage(filteredImage, filename, progressive, strategy, quality)) {
        QMessageBox::information(this, "Успех", 
            QString("JPEG сохранен\nРежим: %1\nКачество: %2")
            .arg(progressive ? "Progressive" : "Baseline")
            .arg(quality));
    } else {
        QMessageBox::warning(this, "Ошибка", "Не удалось сохранить JPEG");
    }
}

void MainAppWindow::loadNextJpegScan() {
    if (!jpegLoader->loadNextScan()) {
        nextScanButton->setEnabled(false);
        jpegStatusLabel->setText("Все сканы загружены");
    }
}

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    
    MainAppWindow window;
    window.resize(1000, 800);
    window.show();
    
    return app.exec();
}

#include "main.moc"
