#pragma once
#include <QString>

// ============================================================
// DemoInit — создаёт тестовую структуру каталогов DemoFolder
// для демонстрации возможностей менеджера при первом запуске.
// ============================================================
class DemoInit {
public:
    DemoInit() = delete;
    // Возвращает путь к созданной DemoFolder (или пустую строку при ошибке)
    static QString createDemo(const QString& parentPath);
};
