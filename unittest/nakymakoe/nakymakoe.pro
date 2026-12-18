# Näkymäkoe ei ole mukana kitsasproject.pro:ssa, koska se ei ole hyväksytty/hylätty-testi
# vaan tuottaa kuvia katsottavaksi. Käännös: qmake nakymakoe.pro && make

QT += gui widgets sql printsupport network svg xml pdf pdfwidgets webenginewidgets

equals(QT_MAJOR_VERSION,6) {
    QT += core5compat
    QT += svgwidgets
}

linux {
    DEFINES += USE_ZIPLIB
    LIBS += -lzip
}

CONFIG += c++14 console
CONFIG -= app_bundle
TEMPLATE = app
TARGET = nakymakoe

INCLUDEPATH += $$PWD/../../kitsas
VPATH += $$PWD/../../kitsas

include(../../kitsas/sources.pri)
include(../../kitsas/pdftuonti.pri)

SOURCES -= main.cpp
SOURCES += $$PWD/main.cpp
RESOURCES += ../data/testidata.qrc
