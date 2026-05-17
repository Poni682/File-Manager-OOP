QT       += core gui widgets

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17

TARGET = filemanager
TEMPLATE = app



BUILD_DIR = $$PWD/build
OBJECTS_DIR = $$BUILD_DIR/obj
MOC_DIR     = $$BUILD_DIR/moc
RCC_DIR     = $$BUILD_DIR/rcc
UI_DIR      = $$BUILD_DIR/ui
DESTDIR     = $$BUILD_DIR/bin

SOURCES += \
    src/core/filesystemnode.cpp \
    src/core/filenode.cpp \
    src/core/directorynode.cpp \
    src/operations/filesystemoperations.cpp \
    src/ui/filetreemodel.cpp \
    src/ui/mainwindow.cpp \
    src/ui/operationdialog.cpp \
    src/utils/demoinit.cpp

HEADERS += \
    src/core/filesystemnode.h \
    src/core/filenode.h \
    src/core/directorynode.h \
    src/operations/filesystemoperations.h \
    src/ui/filetreemodel.h \
    src/ui/mainwindow.h \
    src/ui/operationdialog.h \
    src/utils/demoinit.h

INCLUDEPATH += \
    src/core \
    src/operations \
    src/ui \
    src/utils

SOURCES += src/main.cpp

qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

QMAKE_CLEAN += -r $$BUILD_DIR
