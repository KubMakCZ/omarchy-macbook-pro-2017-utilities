QT += core gui qml quick quickcontrols2 testlib
CONFIG += c++17 testcase
TARGET = tbar_tests
SOURCES += tbar_tests.cpp ../src/backend.cpp
HEADERS += ../src/backend.h
DEFINES += TBAR_QML=\\\"$$PWD/../src/Main.qml\\\"
