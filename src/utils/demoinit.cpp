#include "demoinit.h"
#include <QDir>
#include <QFile>
#include <QTextStream>

static bool writeFile(const QString& path, const QString& content) {
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) return false;
    QTextStream out(&f);
    out << content;
    return true;
}

QString DemoInit::createDemo(const QString& parentPath) {
    QDir parent(parentPath);
    if (!parent.exists()) return {};

    // Если уже существует — не создаём повторно
    if (parent.exists("DemoFolder"))
        return parent.absoluteFilePath("DemoFolder");

    // --- Структура: ---
    // DemoFolder/
    //   README.md
    //   notes.txt
    //   Images/
    //     photo1.jpg   (пустой, для демо)
    //     photo2.png
    //   Sources/
    //     main.cpp
    //     utils.h
    //     SubModule/
    //       module.cpp
    //   Archive/
    //     data.zip     (пустой)

    if (!parent.mkdir("DemoFolder")) return {};
    QString base = parent.absoluteFilePath("DemoFolder");
    QDir d(base);

    writeFile(base + "/README.md",
              "# DemoFolder\n\nThis folder was created automatically to demonstrate "
              "the Qt6 File Manager OOP model.\n\n## Contents\n- notes.txt\n- Images/\n- Sources/\n- Archive/\n");
    writeFile(base + "/notes.txt",
              "Demo notes file.\nYou can rename, move, copy or delete this file using the toolbar or context menu.\n");

    d.mkdir("Images");
    writeFile(base + "/Images/photo1.jpg",  "DEMO_JPEG_PLACEHOLDER");
    writeFile(base + "/Images/photo2.png",  "DEMO_PNG_PLACEHOLDER");

    d.mkdir("Sources");
    writeFile(base + "/Sources/main.cpp",
              "#include <iostream>\nint main() {\n    std::cout << \"Hello from DemoFolder!\" << std::endl;\n    return 0;\n}\n");
    writeFile(base + "/Sources/utils.h",
              "#pragma once\n// Utility helpers\nvoid helper();\n");

    QDir(base + "/Sources").mkdir("SubModule");
    writeFile(base + "/Sources/SubModule/module.cpp",
              "#include \"utils.h\"\nvoid helper() { /* TODO */ }\n");

    d.mkdir("Archive");
    writeFile(base + "/Archive/data.zip", "PK_DEMO_PLACEHOLDER");

    return base;
}
