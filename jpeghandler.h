#ifndef JPEGHANDLER_H
#define JPEGHANDLER_H

#include <QObject>
#include <QImage>
#include <QString>
#include <vector>
#include <jpeglib.h>
#include <cstdio>

class IProgressObserver {
public:
    virtual ~IProgressObserver() = default;
    virtual void onProgressUpdate(int current, int total) = 0;
    virtual void onOperationComplete() = 0;
};

class IDCTStrategy {
public:
    virtual ~IDCTStrategy() = default;
    virtual void apply(j_compress_ptr cinfo) = 0;
    virtual QString name() const = 0;
};

class IntegerDCT : public IDCTStrategy {
public:
    void apply(j_compress_ptr cinfo) override {
        cinfo->dct_method = JDCT_ISLOW;
    }
    QString name() const override { return "Integer DCT (ISLOW)"; }
};

class FastDCT : public IDCTStrategy {
public:
    void apply(j_compress_ptr cinfo) override {
        cinfo->dct_method = JDCT_IFAST;
    }
    QString name() const override { return "Fast DCT (IFAST)"; }
};

class FloatDCT : public IDCTStrategy {
public:
    void apply(j_compress_ptr cinfo) override {
        cinfo->dct_method = JDCT_FLOAT;
    }
    QString name() const override { return "Float DCT"; }
};

class JpegProgressiveLoader : public QObject {
    Q_OBJECT
public:
    explicit JpegProgressiveLoader(QObject *parent = nullptr);
    ~JpegProgressiveLoader();
    
    bool openImage(const QString &filename);
    QImage getCurrentImage() const { return currentImage; }
    bool loadNextScan();
    bool hasMoreScans(); // Убираем const!
    int getCurrentScan() const { return currentScanNumber; }
    bool isProgressive() const { return progressiveMode; }
    
    void addObserver(IProgressObserver *observer);
    void removeObserver(IProgressObserver *observer);
    
signals:
    void scanLoaded(int current, int total);
    void loadComplete();
    
private:
    QString currentFilename;
    QImage currentImage;
    bool progressiveMode;
    int currentScanNumber;
    int totalScans;
    
    struct jpeg_decompress_struct cinfo;
    struct jpeg_error_mgr jerr;
    FILE *infile;
    bool decompressionActive;
    
    std::vector<IProgressObserver*> observers;
    std::vector<unsigned char*> scanlines;
    
    void notifyObservers(int current, int total);
    void notifyComplete();
    bool loadScanData();
    void cleanupScanlines();
};

class JpegSaver {
public:
    static bool saveImage(const QImage &image, const QString &filename,
                         bool progressive, IDCTStrategy *dctStrategy, int quality);
};

class JpegSettings {
public:
    static JpegSettings& instance() {
        static JpegSettings inst;
        return inst;
    }
    
    JpegSettings(const JpegSettings&) = delete;
    JpegSettings& operator=(const JpegSettings&) = delete;
    
    int quality() const { return m_quality; }
    void setQuality(int q) { m_quality = q; }
    
    bool progressive() const { return m_progressive; }
    void setProgressive(bool p) { m_progressive = p; }
    
    int dctMode() const { return m_dctMode; }
    void setDCTMode(int mode) { m_dctMode = mode; }
    
private:
    JpegSettings() : m_quality(90), m_progressive(false), m_dctMode(0) {}
    
    int m_quality;
    bool m_progressive;
    int m_dctMode;
};

#endif
