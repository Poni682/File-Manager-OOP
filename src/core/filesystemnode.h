#pragma once

#include <QString>
#include <QDateTime>
#include <memory>

// ============================================================
// FileSystemNode — абстрактный базовый класс иерархии ФС.
// Принцип единой ответственности: хранит общие метаданные
// (имя, путь, дата изменения) и объявляет интерфейс операций.
// Принцип открытости/закрытости: расширяется через наследование.
// ============================================================
class FileSystemNode {
public:
    enum class NodeType { File, Directory };

    explicit FileSystemNode(const QString& name, const QString& path);
    virtual ~FileSystemNode() = default;

    // --- Геттеры ---
    QString name() const;
    QString path() const;
    QDateTime lastModified() const;
    virtual NodeType type() const = 0;
    virtual qint64 size() const = 0;         // байты
    virtual bool isValid() const = 0;        // существует ли на диске

    // --- Мутаторы (меняют только объектную модель; синхронизация с ФС — через FileSystemOperations) ---
    void setName(const QString& name);
    void setPath(const QString& path);
    void setLastModified(const QDateTime& dt);

    // --- Полиморфные операции отображения ---
    virtual QString displaySize() const = 0;
    virtual QString iconName() const = 0;

    // --- Обход ---
    // Шаблонный метод: обходит узел и всех потомков, вызывая visitor
    virtual void traverse(const std::function<void(FileSystemNode*, int depth)>& visitor,
                          int depth = 0) = 0;

protected:
    QString     m_name;
    QString     m_path;         // полный абсолютный путь
    QDateTime   m_lastModified;
};
