#ifndef IMAGEINFOWIDGET_H
#define IMAGEINFOWIDGET_H

#include <QWidget>
#include <QLabel>
#include <QVBoxLayout>
#include <QImage>
#include <QString>

class ImageInfoWidget : public QWidget {
    Q_OBJECT

public:
    explicit ImageInfoWidget(QWidget *parent = nullptr);
    void setImage(const QImage &image);
    void clear();

private:
    QLabel *sizeLabel;
    QLabel *formatLabel;
    QLabel *depthLabel;
    QLabel *colorSpaceLabel;
    QLabel *bytesLabel;
    
    void updateInfo(const QImage &image);
    QString formatToString(QImage::Format format);
};

#endif
