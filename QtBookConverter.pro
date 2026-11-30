QT = core xml
TEMPLATE = lib
CONFIG += shared c++20
CONFIG -= app_bundle
TARGET = QtBookConverter
VERSION = 0.9.1
DEFINES += QBC_BUILD
INCLUDEPATH += include
SOURCES += src/djvutext.cpp \
    src/djvu.cpp \
    src/kf8indexwriter.cpp \
    src/kf8writer.cpp \
    src/kf8prepare.cpp \
    src/epubtoc.cpp \
    src/kf8css.cpp \
    src/kf8anchors.cpp \
    src/converter.cpp \
    src/zip.cpp \
    src/inflate.cpp \
    src/c_api.cpp \
    src/mobi.cpp \
    src/palmdoc.cpp \
    src/huffcdic.cpp \
    src/kf8.cpp \
    src/kf8trailer.cpp \
    src/kf8index.cpp \
    src/kf8records.cpp \
    src/kf8chapters.cpp \
    src/kf8book.cpp \
    src/kf8toc.cpp \
    src/kf8links.cpp
HEADERS += $$files(include/QtBookConverter/*.h) $$files(src/*.h)

HEADERS += src/workcontrol.h
