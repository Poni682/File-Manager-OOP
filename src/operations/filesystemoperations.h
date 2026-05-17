#pragma once

#include "directorynode.h"
#include <QString>
#include <functional>

// ============================================================
// FileSystemOperations — сервисный класс (принцип единой
// ответственности): вся логика взаимодействия с реальной ФС
// сосредоточена здесь. Классы FileNode/DirectoryNode не знают
// ничего о QFile/QDir — они только хранят модель.
//
// Каждая операция:
//   1) выполняет действие на диске (std::filesystem / QDir / QFile)
//   2) обновляет объектную модель переданных узлов
//
// Принцип открытости/закрытости: добавление новой операции —
// новый статический метод, без изменения NodeXxx-классов.
// ============================================================
class FileSystemOperations {
public:
    FileSystemOperations() = delete; // только статические методы

    // Создание
    static bool createFile(DirectoryNode* parent, const QString& name);
    static bool createDirectory(DirectoryNode* parent, const QString& name);

    // Удаление (рекурсивное для каталогов)
    static bool remove(DirectoryNode* parent, FileSystemNode* node);

    // Переименование
    static bool rename(DirectoryNode* parent, FileSystemNode* node, const QString& newName);

    // Перемещение (меняет родительский каталог)
    static bool move(DirectoryNode* srcParent, FileSystemNode* node, DirectoryNode* dstParent);

    // Копирование (глубокое)
    static bool copy(FileSystemNode* node, DirectoryNode* dstParent);

    // Вспомогательные
    static bool removeRecursive(const QString& path);   // только диск
    static bool copyRecursive(const QString& src, const QString& dst); // только диск

private:
    // Обновление путей поддерева после перемещения/переименования
    static void updatePaths(FileSystemNode* node, const QString& newBasePath);

    // Построение объектной модели скопированного поддерева
    static std::shared_ptr<FileSystemNode> cloneNode(FileSystemNode* node,
                                                      const QString& newParentPath);
};
