#pragma once

#include "filesystemnode.h"
#include <vector>
#include <memory>

// ============================================================
// DirectoryNode — составной узел (каталог).
// Реализует паттерн «Компоновщик» (Composite):
//   - хранит дочерние узлы через shared_ptr (владение разделено,
//     т.к. модель может переиспользовать узлы при move/copy)
//   - предоставляет операции добавления/удаления дочерних узлов
// Ответственность: управление дочерними узлами объектной модели.
// Синхронизация с реальной ФС — в FileSystemOperations.
// ============================================================
class DirectoryNode : public FileSystemNode {
public:
    using NodePtr = std::shared_ptr<FileSystemNode>;

    explicit DirectoryNode(const QString& name, const QString& path);

    NodeType type() const override { return NodeType::Directory; }
    qint64 size() const override;          // рекурсивный размер содержимого
    bool isValid() const override;
    QString displaySize() const override;
    QString iconName() const override;

    // --- Управление дочерними узлами ---
    void addChild(NodePtr node);
    bool removeChild(const QString& name);
    NodePtr findChild(const QString& name) const;
    NodePtr findByPath(const QString& path) const;  // рекурсивный поиск
    const std::vector<NodePtr>& children() const;
    int childCount() const;
    int row(FileSystemNode* node) const;            // индекс узла среди дочерних

    // --- Загрузка с диска (заполнение модели из реальной ФС) ---
    void loadFromDisk(int maxDepth = 2, int currentDepth = 0);
    void refresh();                                 // перечитать один уровень

    // --- Обход ---
    void traverse(const std::function<void(FileSystemNode*, int)>& visitor,
                  int depth = 0) override;

    bool isLoaded() const;
    void setLoaded(bool loaded);

private:
    std::vector<NodePtr> m_children;
    bool m_loaded = false;
};
