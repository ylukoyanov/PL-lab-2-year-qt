#include "imageinfowidget.h"
#include <QVBoxLayout>
#include <QGroupBox>
#include <QLabel>
#include <QFont>
#include <QImage>

#if QT_VERSION < QT_VERSION_CHECK(5, 5, 0)
#define Format_Grayscale8 QImage::Format_Indexed8
#endif
#if QT_VERSION < QT_VERSION_CHECK(5, 12, 0)
#define Format_Grayscale16 QImage::Format_Invalid
#define Format_RGBX64 QImage::Format_Invalid
#define Format_RGBA64 QImage::Format_Invalid
#define Format_RGBA64_Premultiplied QImage::Format_Invalid
#endif


ImageInfoWidget::ImageInfoWidget(QWidget *parent) : QWidget(parent) {
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    QGroupBox *infoBox = new QGroupBox("Информация об изображении", this);
    QVBoxLayout *layout = new QVBoxLayout(infoBox);

    sizeLabel = new QLabel("Размер: -", this);
    formatLabel = new QLabel("Формат: -", this);
    depthLabel = new QLabel("Глубина цвета: -", this);
    colorSpaceLabel = new QLabel("Цветовое пространство: -", this);
    bytesLabel = new QLabel("Размер в памяти: -", this);

    QFont font = sizeLabel->font();
    font.setPointSize(10);
    sizeLabel->setFont(font);
    formatLabel->setFont(font);
    depthLabel->setFont(font);
    colorSpaceLabel->setFont(font);
    bytesLabel->setFont(font);

    layout->addWidget(sizeLabel);
    layout->addWidget(formatLabel);
    layout->addWidget(depthLabel);
    layout->addWidget(colorSpaceLabel);
    layout->addWidget(bytesLabel);
    layout->addStretch();

    infoBox->setLayout(layout);
    mainLayout->addWidget(infoBox);

    setLayout(mainLayout);
}

void ImageInfoWidget::setImage(const QImage &image) {
    if (image.isNull()) {
        clear();
        return;
    }
    updateInfo(image);
}

void ImageInfoWidget::clear() {
    sizeLabel->setText("Размер: -");
    formatLabel->setText("Формат: -");
    depthLabel->setText("Глубина цвета: -");
    colorSpaceLabel->setText("Цветовое пространство: -");
    bytesLabel->setText("Размер в памяти: -");
}

void ImageInfoWidget::updateInfo(const QImage &image) {
    sizeLabel->setText(QString("Размер: %1 × %2 пикселей")
                       .arg(image.width())
                       .arg(image.height()));

    QString formatStr = formatToString(image.format());
    formatLabel->setText(QString("Формат: %1").arg(formatStr));

    depthLabel->setText(QString("Глубина цвета: %1 бит на пиксель")
                        .arg(image.depth()));

    if (image.hasAlphaChannel()) {
        colorSpaceLabel->setText("Цветовое пространство: Содержит альфа-канал");
    } else if (image.isGrayscale()) {
        colorSpaceLabel->setText("Цветовое пространство: Оттенки серого");
    } else {
        colorSpaceLabel->setText("Цветовое пространство: RGB");
    }

#if QT_VERSION >= QT_VERSION_CHECK(5, 10, 0)
    qint64 bytes = image.sizeInBytes();
#else
    qint64 bytes = image.byteCount(); 
    if (bytes == 0) { 
        bytes = image.height() * image.bytesPerLine();
    }
#endif

    QString sizeStr;
    if (bytes < 1024) {
        sizeStr = QString("%1 байт").arg(bytes);
    } else if (bytes < 1024 * 1024) {
        sizeStr = QString("%1 КБ").arg(bytes / 1024.0, 0, 'f', 2);
    } else {
        sizeStr = QString("%1 МБ").arg(bytes / (1024.0 * 1024.0), 0, 'f', 2);
    }
    bytesLabel->setText(QString("Размер в памяти: %1").arg(sizeStr));
}

QString ImageInfoWidget::formatToString(QImage::Format format) {
    switch (format) {
        case QImage::Format_Invalid: return "Invalid";
        case QImage::Format_Mono: return "Mono";
        case QImage::Format_MonoLSB: return "MonoLSB";
        case QImage::Format_Indexed8: return "Indexed8";
        case QImage::Format_RGB32: return "RGB32";
        case QImage::Format_ARGB32: return "ARGB32";
        case QImage::Format_ARGB32_Premultiplied: return "ARGB32 Premultiplied";
        case QImage::Format_RGB16: return "RGB16";
        case QImage::Format_RGB666: return "RGB666";
        case QImage::Format_ARGB6666_Premultiplied: return "ARGB6666 Premultiplied";
        case QImage::Format_RGB555: return "RGB555";
        case QImage::Format_ARGB8555_Premultiplied: return "ARGB8555 Premultiplied";
        case QImage::Format_RGB888: return "RGB888";
        case QImage::Format_RGB444: return "RGB444";
        case QImage::Format_ARGB4444_Premultiplied: return "ARGB4444 Premultiplied";
#if QT_VERSION >= QT_VERSION_CHECK(5, 2, 0)
        case QImage::Format_RGBX8888: return "RGBX8888";
        case QImage::Format_RGBA8888: return "RGBA8888";
        case QImage::Format_RGBA8888_Premultiplied: return "RGBA8888 Premultiplied";
#endif
#if QT_VERSION >= QT_VERSION_CHECK(5, 4, 0)
        case QImage::Format_Alpha8: return "Alpha8";
#endif
#if QT_VERSION >= QT_VERSION_CHECK(5, 5, 0)
        case QImage::Format_Grayscale8: return "Grayscale8";
#endif
#if QT_VERSION >= QT_VERSION_CHECK(5, 12, 0)
        case QImage::Format_RGBX64: return "RGBX64";
        case QImage::Format_RGBA64: return "RGBA64";
        case QImage::Format_RGBA64_Premultiplied: return "RGBA64 Premultiplied";
#endif
#if QT_VERSION >= QT_VERSION_CHECK(5, 13, 0)
        case QImage::Format_Grayscale16: return "Grayscale16";
#endif
#if QT_VERSION >= QT_VERSION_CHECK(5, 14, 0)
        case QImage::Format_BGR30: return "BGR30";
        case QImage::Format_A2BGR30_Premultiplied: return "A2BGR30 Premultiplied";
        case QImage::Format_RGB30: return "RGB30";
        case QImage::Format_A2RGB30_Premultiplied: return "A2RGB30 Premultiplied";
#endif
        default: return QString("Unknown (%1)").arg(static_cast<int>(format));
    }
}
