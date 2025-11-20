QT += core gui widgets concurrent

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = imageprocessor
TEMPLATE = app

CONFIG += c++11

SOURCES += \
    main.cpp \
    filter.cpp \
    imageinfowidget.cpp \
    jpeghandler.cpp

HEADERS += \
    filter.h \
    imageinfowidget.h \
    jpeghandler.h

# Подключение libjpeg для разных платформ
unix:!macx {
    LIBS += -ljpeg
    INCLUDEPATH += /usr/include
}

macx {
    # Для Apple Silicon (M1/M2/M3)
    exists(/opt/homebrew/lib/libjpeg.dylib) {
        LIBS += -L/opt/homebrew/lib -ljpeg
        INCLUDEPATH += /opt/homebrew/include
        message("Using Homebrew libjpeg (Apple Silicon)")
    }
    # Для Intel Mac
    else:exists(/usr/local/lib/libjpeg.dylib) {
        LIBS += -L/usr/local/lib -ljpeg
        INCLUDEPATH += /usr/local/include
        message("Using Homebrew libjpeg (Intel)")
    }
    else {
        error("libjpeg not found! Install with: brew install jpeg")
    }
}

win32 {
    LIBS += -ljpeg
}
