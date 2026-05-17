#include <QApplication>
#include "mainwindow.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);

    app.setApplicationName("File Manager");
    app.setApplicationVersion("1.0");
    app.setOrganizationName("OOP");

    // Устанавливаем системный стиль для лучшего вида на Linux
    // app.setStyle("Fusion");

    MainWindow w;
    w.show();

    return app.exec();
}
