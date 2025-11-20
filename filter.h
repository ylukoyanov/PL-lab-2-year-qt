#ifndef FILTER_H
#define FILTER_H

#include <QImage>
#include <cstddef>
#include <functional>

void filter2D(QImage &image, double *kernel, size_t kWidth, size_t kHeight);

// Преобразования в полутоновое изображение
QImage convertToGrayscaleBT601(const QImage &image);
QImage convertToGrayscaleBT709(const QImage &image);

// Алгоритмы бинаризации
QImage binarizeOtsu(const QImage &grayImage, std::function<void(int)> progressCallback = nullptr);
QImage binarizeHuang(const QImage &grayImage, std::function<void(int)> progressCallback = nullptr);
QImage binarizeNiblack(const QImage &grayImage, int windowSize = 15, double k = -0.2, 
                       std::function<void(int)> progressCallback = nullptr);
QImage binarizeIsodata(const QImage &grayImage, std::function<void(int)> progressCallback = nullptr);

#endif
