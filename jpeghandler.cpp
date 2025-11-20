#include "jpeghandler.h"
#include <QDebug>
#include <cstring>

JpegProgressiveLoader::JpegProgressiveLoader(QObject *parent)
    : QObject(parent), progressiveMode(false), currentScanNumber(0),
      totalScans(0), infile(nullptr), decompressionActive(false) {
    memset(&cinfo, 0, sizeof(cinfo));
    memset(&jerr, 0, sizeof(jerr));
}

JpegProgressiveLoader::~JpegProgressiveLoader() {
    cleanupScanlines();
    if (decompressionActive) {
        jpeg_abort_decompress(&cinfo);
        jpeg_destroy_decompress(&cinfo);
        decompressionActive = false;
    }
    if (infile) {
        fclose(infile);
        infile = nullptr;
    }
}

void JpegProgressiveLoader::cleanupScanlines() {
    for (auto *line : scanlines) {
        delete[] line;
    }
    scanlines.clear();
}

bool JpegProgressiveLoader::openImage(const QString &filename) {
    currentFilename = filename;
    
    if (infile) {
        if (decompressionActive) {
            jpeg_abort_decompress(&cinfo);
            jpeg_destroy_decompress(&cinfo);
            decompressionActive = false;
        }
        fclose(infile);
        infile = nullptr;
    }
    cleanupScanlines();
    
    infile = fopen(filename.toUtf8().constData(), "rb");
    if (!infile) {
        qWarning() << "Cannot open file:" << filename;
        return false;
    }
    
    cinfo.err = jpeg_std_error(&jerr);
    jpeg_create_decompress(&cinfo);
    jpeg_stdio_src(&cinfo, infile);
    
    jpeg_read_header(&cinfo, TRUE);
    
    progressiveMode = (cinfo.progressive_mode == TRUE);
    currentScanNumber = 0;
    
    if (progressiveMode) {
        cinfo.buffered_image = TRUE;
        totalScans = 10; 
    } else {
        cinfo.buffered_image = FALSE;
        totalScans = 1;
    }
    
    jpeg_start_decompress(&cinfo);
    decompressionActive = true;
    
    int width = cinfo.output_width;
    int height = cinfo.output_height;
    int components = cinfo.output_components;
    
    if (components == 3) {
        currentImage = QImage(width, height, QImage::Format_RGB888);
    } else if (components == 1) {
        currentImage = QImage(width, height, QImage::Format_Grayscale8);
    } else {
        qWarning() << "Unsupported number of components:" << components;
        jpeg_abort_decompress(&cinfo);
        jpeg_destroy_decompress(&cinfo);
        decompressionActive = false;
        fclose(infile);
        infile = nullptr;
        return false;
    }
    
    currentImage.fill(Qt::white);
    
    if (progressiveMode) {
        if (loadScanData()) {
            currentScanNumber = 1;
            emit scanLoaded(currentScanNumber, totalScans);
            notifyObservers(currentScanNumber, totalScans);
        }
    } else {
        while (cinfo.output_scanline < cinfo.output_height) {
            uchar *row = currentImage.scanLine(cinfo.output_scanline);
            jpeg_read_scanlines(&cinfo, &row, 1);
        }
        jpeg_finish_decompress(&cinfo);
        jpeg_destroy_decompress(&cinfo);
        decompressionActive = false;
        currentScanNumber = 1;
        emit loadComplete();
        notifyComplete();
    }
    
    return true;
}

bool JpegProgressiveLoader::loadScanData() {
    if (!decompressionActive) {
        return false;
    }
    
    int status;
    do {
        status = jpeg_consume_input(&cinfo);
    } while (status != JPEG_SUSPENDED && status != JPEG_REACHED_EOI);
    
    if (!jpeg_start_output(&cinfo, cinfo.input_scan_number)) {
        return false;
    }
    
    while (cinfo.output_scanline < cinfo.output_height) {
        uchar *row = currentImage.scanLine(cinfo.output_scanline);
        if (jpeg_read_scanlines(&cinfo, &row, 1) != 1) {
            break;
        }
    }
    
    jpeg_finish_output(&cinfo);
    
    return true;
}

bool JpegProgressiveLoader::loadNextScan() {
    if (!progressiveMode || !decompressionActive) {
        return false;
    }
    
    if (jpeg_input_complete(&cinfo)) {
        jpeg_finish_decompress(&cinfo);
        jpeg_destroy_decompress(&cinfo);
        decompressionActive = false;
        emit loadComplete();
        notifyComplete();
        return false;
    }
    
    if (loadScanData()) {
        currentScanNumber++;
        emit scanLoaded(currentScanNumber, totalScans);
        notifyObservers(currentScanNumber, totalScans);
        return true;
    }
    
    return false;
}

bool JpegProgressiveLoader::hasMoreScans() {
    if (!decompressionActive) {
        return false;
    }
    return !jpeg_input_complete(&cinfo);
}

void JpegProgressiveLoader::addObserver(IProgressObserver *observer) {
    observers.push_back(observer);
}

void JpegProgressiveLoader::removeObserver(IProgressObserver *observer) {
    observers.erase(std::remove(observers.begin(), observers.end(), observer), observers.end());
}

void JpegProgressiveLoader::notifyObservers(int current, int total) {
    for (auto *obs : observers) {
        obs->onProgressUpdate(current, total);
    }
}

void JpegProgressiveLoader::notifyComplete() {
    for (auto *obs : observers) {
        obs->onOperationComplete();
    }
}

bool JpegSaver::saveImage(const QImage &image, const QString &filename,
                          bool progressive, IDCTStrategy *dctStrategy, int quality) {
    FILE *outfile = fopen(filename.toUtf8().constData(), "wb");
    if (!outfile) {
        qWarning() << "Cannot open file for writing:" << filename;
        return false;
    }
    
    struct jpeg_compress_struct cinfo;
    struct jpeg_error_mgr jerr;
    
    cinfo.err = jpeg_std_error(&jerr);
    jpeg_create_compress(&cinfo);
    jpeg_stdio_dest(&cinfo, outfile);
    
    QImage rgb = image.convertToFormat(QImage::Format_RGB888);
    
    cinfo.image_width = rgb.width();
    cinfo.image_height = rgb.height();
    cinfo.input_components = 3;
    cinfo.in_color_space = JCS_RGB;
    
    jpeg_set_defaults(&cinfo);
    jpeg_set_quality(&cinfo, quality, TRUE);
    
    if (dctStrategy) {
        dctStrategy->apply(&cinfo);
    }
    
    if (progressive) {
        jpeg_simple_progression(&cinfo);
    }
    
    jpeg_start_compress(&cinfo, TRUE);
    
    while (cinfo.next_scanline < cinfo.image_height) {
        JSAMPROW row = (JSAMPROW)rgb.scanLine(cinfo.next_scanline);
        jpeg_write_scanlines(&cinfo, &row, 1);
    }
    
    jpeg_finish_compress(&cinfo);
    jpeg_destroy_compress(&cinfo);
    fclose(outfile);
    
    return true;
}
