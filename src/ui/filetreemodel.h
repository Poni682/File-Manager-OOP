#pragma once

#include <QAbstractItemModel>
#include <memory>
#include "directorynode.h"

// ============================================================
// FileTreeModel — мост между объектной моделью (FileSystemNode)
// и Qt Model/View архитектурой (QTreeView).
//
// Ответственность: предоставить QModelIndex для каждого узла
// и уведомить View об изменениях (beginInsertRows и т.д.).
//
// Принцип единственной ответственности: модель не выполняет
// операций над ФС — только отображает иерархию и обновляется
// извне (через refresh/addNode/removeNode/renameNode).
// ============================================================
class FileTreeModel : public QAbstractItemModel {
    Q_OBJECT
public:
    enum Columns { ColName = 0, ColSize, ColType, ColModified, ColCount };

    explicit FileTreeModel(std::shared_ptr<DirectoryNode> root, QObject* parent = nullptr);

    // --- QAbstractItemModel interface ---
    QModelIndex index(int row, int column,
                      const QModelIndex& parent = QModelIndex()) const override;
    QModelIndex parent(const QModelIndex& child) const override;
    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    int columnCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation,
                        int role = Qt::DisplayRole) const override;
    Qt::ItemFlags flags(const QModelIndex& index) const override;

    // --- Вспомогательные ---
    FileSystemNode* nodeFromIndex(const QModelIndex& index) const;
    DirectoryNode*  parentDirOf(FileSystemNode* node) const;
    QModelIndex     indexForNode(FileSystemNode* node) const;

    // --- Обновление модели ---
    void refreshNode(DirectoryNode* dir);
    void setRoot(std::shared_ptr<DirectoryNode> root);
    DirectoryNode* rootNode() const { return m_root.get(); }

    // Загрузить дочерние элементы узла (вызывается из MainWindow при раскрытии)
    void loadChildren(const QModelIndex& parent);

    // --- Ленивая загрузка ---
    bool canFetchMore(const QModelIndex& parent) const override;
    void fetchMore(const QModelIndex& parent) override;
    bool hasChildren(const QModelIndex& parent = QModelIndex()) const override;

private:
    DirectoryNode* dirNode(const QModelIndex& index) const;
    QModelIndex indexForNodeHelper(FileSystemNode* node, DirectoryNode* searchIn) const;

    std::shared_ptr<DirectoryNode> m_root;
};
