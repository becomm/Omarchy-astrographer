QT += core gui quick quickcontrols2 testlib network
CONFIG += c++17 testcase
TARGET = astrographer_tests
TEMPLATE = app

INCLUDEPATH += ../src

HEADERS += ../src/astro.h ../src/catalog.h ../src/lightpollution.h ../src/planner.h ../src/skydata.h ../src/theme.h ../src/translator.h
SOURCES += astrographer_tests.cpp ../src/astro.cpp ../src/catalog.cpp ../src/lightpollution.cpp ../src/planner.cpp ../src/skydata.cpp ../src/theme.cpp \
           ../src/translator.cpp
LIBS += -lz
