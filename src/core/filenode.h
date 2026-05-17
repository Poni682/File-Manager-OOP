#pragma once

#include "filesystemnode.h"

// ============================================================
// FileNode — листовой узел (файл).
// Отвечает исключительно за хранение метаданных файла.
// Операции над реальной ФС делегированы FileSystemOperations.
// ============================================================
class FileNode : public FileSystemNode {
public:
    explicit FileNode(const QString& name, const QString& path, qint64 size = 0);

    NodeType type() const override { return NodeType::File; }
    qint64 size() const override;
    bool isValid() const override;
    QString displaySize() const override;
    QString iconName() const override;

    void setSize(qint64 size);

    void traverse(const std::function<void(FileSystemNode*, int)>& visitor,
                  int depth = 0) override;

private:
    qint64 m_size;
};
