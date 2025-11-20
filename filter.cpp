#include "filter.h"
#include <QImage>
#include <QRgb>
#include <QThreadPool>
#include <QThread>
#include <QRunnable>
#include <algorithm>
#include <cmath>
#include <vector>
#include <limits>
#include <functional>

void filter2D(QImage &image, double *kernel, size_t kWidth, size_t kHeight) {
    if (image.isNull() || kWidth == 0 || kHeight == 0 || kernel == nullptr) {
        return;
    }
    QImage result = image.convertToFormat(QImage::Format_RGB32);
    QImage temp = result.copy();
    int width = result.width();
    int height = result.height();
    int kCenterX = static_cast<int>(kWidth) / 2;
    int kCenterY = static_cast<int>(kHeight) / 2;
    for (int y = 0; y < height; ++y) {
        QRgb *line = reinterpret_cast<QRgb*>(result.scanLine(y));
        for (int x = 0; x < width; ++x) {
            double red = 0.0;
            double green = 0.0;
            double blue = 0.0;
            for (size_t ky = 0; ky < kHeight; ++ky) {
                for (size_t kx = 0; kx < kWidth; ++kx) {
                    int px = x + static_cast<int>(kx) - kCenterX;
                    int py = y + static_cast<int>(ky) - kCenterY;
                    if (px < 0) px = -px;
                    if (px >= width) px = 2 * width - px - 1;
                    if (py < 0) py = -py;
                    if (py >= height) py = 2 * height - py - 1;
                    QRgb pixel = temp.pixel(px, py);
                    double k = kernel[ky * kWidth + kx];
                    red += qRed(pixel) * k;
                    green += qGreen(pixel) * k;
                    blue += qBlue(pixel) * k;
                }
            }
            int r = std::min(std::max(static_cast<int>(red), 0), 255);
            int g = std::min(std::max(static_cast<int>(green), 0), 255);
            int b = std::min(std::max(static_cast<int>(blue), 0), 255);
            line[x] = qRgb(r, g, b);
        }
    }
    image = result;
}

QImage convertToGrayscaleBT601(const QImage &image) {
    QImage gray(image.width(), image.height(), QImage::Format_Grayscale8);
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            QRgb pixel = image.pixel(x, y);
            int r = qRed(pixel);
            int g = qGreen(pixel);
            int b = qBlue(pixel);
            int grayValue = static_cast<int>(0.299 * r + 0.587 * g + 0.114 * b);
            gray.setPixel(x, y, qRgb(grayValue, grayValue, grayValue));
        }
    }
    return gray;
}

QImage convertToGrayscaleBT709(const QImage &image) {
    QImage gray(image.width(), image.height(), QImage::Format_Grayscale8);
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            QRgb pixel = image.pixel(x, y);
            int r = qRed(pixel);
            int g = qGreen(pixel);
            int b = qBlue(pixel);
            int grayValue = static_cast<int>(0.2126 * r + 0.7152 * g + 0.0722 * b);
            gray.setPixel(x, y, qRgb(grayValue, grayValue, grayValue));
        }
    }
    return gray;
}

std::vector<int> computeHistogram(const QImage &image) {
    std::vector<int> histogram(256, 0);
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            int gray = qGray(image.pixel(x, y));
            histogram[gray]++;
        }
    }
    return histogram;
}

QImage binarizeOtsu(const QImage &grayImage, std::function<void(int)> progressCallback) {
    std::vector<int> histogram = computeHistogram(grayImage);
    int totalPixels = grayImage.width() * grayImage.height();
    double sum = 0;
    for (int i = 0; i < 256; ++i) {
        sum += i * histogram[i];
    }
    double sumB = 0;
    int wB = 0;
    int wF = 0;
    double varMax = 0;
    int threshold = 0;
    for (int t = 0; t < 256; ++t) {
        wB += histogram[t];
        if (wB == 0) continue;
        wF = totalPixels - wB;
        if (wF == 0) break;
        sumB += t * histogram[t];
        double mB = sumB / wB;
        double mF = (sum - sumB) / wF;
        double varBetween = wB * wF * (mB - mF) * (mB - mF);
        if (varBetween > varMax) {
            varMax = varBetween;
            threshold = t;
        }
        if (progressCallback && t % 10 == 0) {
            progressCallback((t * 100) / 256);
        }
    }
    QImage result(grayImage.width(), grayImage.height(), QImage::Format_Mono);
    for (int y = 0; y < grayImage.height(); ++y) {
        for (int x = 0; x < grayImage.width(); ++x) {
            int gray = qGray(grayImage.pixel(x, y));
            result.setPixel(x, y, gray > threshold ? 1 : 0);
        }
    }
    if (progressCallback) progressCallback(100);
    return result.convertToFormat(QImage::Format_RGB32);
}

QImage binarizeHuang(const QImage &grayImage, std::function<void(int)> progressCallback) {
    std::vector<int> histogram = computeHistogram(grayImage);
    int totalPixels = grayImage.width() * grayImage.height();
    std::vector<double> p(256);
    for (int i = 0; i < 256; ++i) {
        p[i] = static_cast<double>(histogram[i]) / totalPixels;
    }
    auto entropy = [](const std::vector<double>& prob, int start, int end) -> double {
        double ent = 0.0;
        for (int i = start; i <= end; ++i) {
            if (prob[i] > 0) {
                ent -= prob[i] * std::log(prob[i]);
            }
        }
        return ent;
    };
    double minFuzziness = std::numeric_limits<double>::max();
    int threshold = 0;
    for (int t = 0; t < 256; ++t) {
        double e1 = entropy(p, 0, t);
        double e2 = entropy(p, t + 1, 255);
        double fuzziness = e1 + e2;
        if (fuzziness < minFuzziness) {
            minFuzziness = fuzziness;
            threshold = t;
        }
        if (progressCallback && t % 10 == 0) {
            progressCallback((t * 100) / 256);
        }
    }
    QImage result(grayImage.width(), grayImage.height(), QImage::Format_Mono);
    for (int y = 0; y < grayImage.height(); ++y) {
        for (int x = 0; x < grayImage.width(); ++x) {
            int gray = qGray(grayImage.pixel(x, y));
            result.setPixel(x, y, gray > threshold ? 1 : 0);
        }
    }
    if (progressCallback) progressCallback(100);
    return result.convertToFormat(QImage::Format_RGB32);
}

class NiblackWorker : public QRunnable {
public:
    NiblackWorker(const QImage *input, QImage *output, int startY, int endY,
                  int windowSize, double k)
        : inputImage(input), outputImage(output), startY(startY),
          endY(endY), windowSize(windowSize), k(k) {}
    void run() override {
        int w = windowSize / 2;
        int width = inputImage->width();
        int height = inputImage->height();
        for (int y = startY; y < endY; ++y) {
            for (int x = 0; x < width; ++x) {
                double sum = 0.0;
                double sumSq = 0.0;
                int count = 0;
                for (int dy = -w; dy <= w; ++dy) {
                    for (int dx = -w; dx <= w; ++dx) {
                        int nx = std::min(std::max(x + dx, 0), width - 1);
                        int ny = std::min(std::max(y + dy, 0), height - 1);
                        int gray = qGray(inputImage->pixel(nx, ny));
                        sum += gray;
                        sumSq += gray * gray;
                        count++;
                    }
                }
                double mean = sum / count;
                double variance = (sumSq / count) - (mean * mean);
                double stdDev = std::sqrt(std::max(variance, 0.0));
                double localThreshold = mean + k * stdDev;
                int gray = qGray(inputImage->pixel(x, y));
                outputImage->setPixel(x, y, gray > localThreshold ? qRgb(255, 255, 255) : qRgb(0, 0, 0));
            }
        }
    }
private:
    const QImage *inputImage;
    QImage *outputImage;
    int startY, endY;
    int windowSize;
    double k;
};

QImage binarizeNiblack(const QImage &grayImage, int windowSize, double k,
                       std::function<void(int)> progressCallback) {
    QImage result(grayImage.width(), grayImage.height(), QImage::Format_RGB32);
    int numThreads = QThread::idealThreadCount();
    int rowsPerThread = grayImage.height() / numThreads;
    QThreadPool pool;
    std::vector<NiblackWorker*> workers;
    for (int i = 0; i < numThreads; ++i) {
        int startY = i * rowsPerThread;
        int endY = (i == numThreads - 1) ? grayImage.height() : (i + 1) * rowsPerThread;
        auto *worker = new NiblackWorker(&grayImage, &result, startY, endY, windowSize, k);
        worker->setAutoDelete(true);
        pool.start(worker);
    }
    pool.waitForDone();
    if (progressCallback) progressCallback(100);
    return result;
}

QImage binarizeIsodata(const QImage &grayImage, std::function<void(int)> progressCallback) {
    std::vector<int> histogram = computeHistogram(grayImage);
    int threshold = 128;
    int prevThreshold = 0;
    int iteration = 0;
    const int maxIterations = 100;
    while (std::abs(threshold - prevThreshold) > 1 && iteration < maxIterations) {
        prevThreshold = threshold;
        double sum1 = 0.0, sum2 = 0.0;
        int count1 = 0, count2 = 0;
        for (int i = 0; i <= threshold; ++i) {
            sum1 += i * histogram[i];
            count1 += histogram[i];
        }
        for (int i = threshold + 1; i < 256; ++i) {
            sum2 += i * histogram[i];
            count2 += histogram[i];
        }
        double mean1 = (count1 > 0) ? sum1 / count1 : 0;
        double mean2 = (count2 > 0) ? sum2 / count2 : 255;
        threshold = static_cast<int>((mean1 + mean2) / 2.0);
        iteration++;
        if (progressCallback && iteration % 5 == 0) {
            progressCallback((iteration * 100) / maxIterations);
        }
    }
    QImage result(grayImage.width(), grayImage.height(), QImage::Format_Mono);
    for (int y = 0; y < grayImage.height(); ++y) {
        for (int x = 0; x < grayImage.width(); ++x) {
            int gray = qGray(grayImage.pixel(x, y));
            result.setPixel(x, y, gray > threshold ? 1 : 0);
        }
    }
    if (progressCallback) progressCallback(100);
    return result.convertToFormat(QImage::Format_RGB32);
}
