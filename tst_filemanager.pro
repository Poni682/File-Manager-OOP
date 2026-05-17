QT += core testlib widgets
CONFIG += c++17 testcase

TARGET = tst_filemanager
TEMPLATE = app

# Путь к исходникам основного проекта (подстройте при необходимости)
MAIN_SRC = src   # предполагаем структуру: проект/tests/ и проект/src/

INCLUDEPATH += \
    $$MAIN_SRC/core \
    $$MAIN_SRC/operations \
    $$MAIN_SRC/ui \
    $$MAIN_SRC/utils

SOURCES += \
    tst_filemanager.cpp \
    $$MAIN_SRC/core/filesystemnode.cpp \
    $$MAIN_SRC/core/filenode.cpp \
    $$MAIN_SRC/core/directorynode.cpp \
    $$MAIN_SRC/operations/filesystemoperations.cpp \
    $$MAIN_SRC/ui/filetreemodel.cpp

HEADERS += \
    $$MAIN_SRC/core/filesystemnode.h \
    $$MAIN_SRC/core/filenode.h \
    $$MAIN_SRC/core/directorynode.h \
    $$MAIN_SRC/operations/filesystemoperations.h \
    $$MAIN_SRC/ui/filetreemodel.h
