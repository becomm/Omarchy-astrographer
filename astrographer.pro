QT += core gui qml quick quickcontrols2 network

CONFIG += c++17 release
TARGET = astrographer
TEMPLATE = app

HEADERS += \
    src/astro.h \
    src/backend.h \
    src/catalog.h \
    src/planner.h \
    src/skydata.h \
    src/theme.h \
    src/translator.h

SOURCES += \
    src/main.cpp \
    src/astro.cpp \
    src/backend.cpp \
    src/catalog.cpp \
    src/planner.cpp \
    src/skydata.cpp \
    src/theme.cpp \
    src/translator.cpp

RESOURCES += src/resources.qrc
