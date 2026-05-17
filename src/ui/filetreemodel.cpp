#include "filetreemodel.h"
#include "filenode.h"
#include <QIcon>
#include <QDateTime>
#include <QStyle>
#include <QApplication>

FileTreeModel::FileTreeModel(std::shared_ptr<DirectoryNode> root, QObject* parent)
    : QAbstractItemModel(parent), m_root(std::move(root))
{}

void FileTreeModel::setRoot(std::shared_ptr<DirectoryNode> root) {
    beginResetModel();
    m_root = std::move(root);
    endResetModel();
}

// --- index ---
QModelIndex FileTreeModel::index(int row, int column, const QModelIndex& parent) const {
    if (!hasIndex(row, column, parent))
        return {};

    DirectoryNode* parentDir = parent.isValid()
                                   ? dynamic_cast<DirectoryNode*>(static_cast<FileSystemNode*>(parent.internalPointer()))
                                   : m_root.get();

    if (!parentDir || row >= parentDir->childCount())
        return {};

    FileSystemNode* child = parentDir->children().at(row).get();
    return createIndex(row, column, child);
}

// --- parent ---
QModelIndex FileTreeModel::parent(const QModelIndex& child) const {
    if (!child.isValid()) return {};

    FileSystemNode* node = static_cast<FileSystemNode*>(child.internalPointer());
    DirectoryNode* parentDir = parentDirOf(node);

    if (!parentDir || parentDir == m_root.get())
        return {};

    DirectoryNode* grandParent = parentDirOf(parentDir);
    if (!grandParent) return {};

    int row = grandParent->row(parentDir);
    if (row < 0) return {};

    return createIndex(row, 0, parentDir);
}

// --- rowCount ---
int FileTreeModel::rowCount(const QModelIndex& parent) const {
    if (parent.column() > 0) return 0;

    DirectoryNode* dir = parent.isValid()
                             ? dynamic_cast<DirectoryNode*>(static_cast<FileSystemNode*>(parent.internalPointer()))
                             : m_root.get();

    return dir ? dir->childCount() : 0;
}

// --- columnCount ---
int FileTreeModel::columnCount(const QModelIndex&) const {
    return ColCount;
}

// --- data ---
QVariant FileTreeModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid()) return {};
    FileSystemNode* node = static_cast<FileSystemNode*>(index.internalPointer());

    if (role == Qt::DisplayRole) {
        switch (index.column()) {
        case ColName:     return node->name();
        case ColSize:     return node->displaySize();
        case ColType:     return (node->type() == FileSystemNode::NodeType::Directory)
                       ? QStringLiteral("Folder") : QStringLiteral("File");
        case ColModified: return node->lastModified().toString("dd.MM.yyyy hh:mm");
        }
    }

    if (role == Qt::DecorationRole && index.column() == ColName) {
        QStyle* style = QApplication::style();
        if (node->type() == FileSystemNode::NodeType::Directory)
            return style->standardIcon(QStyle::SP_DirIcon);
        return style->standardIcon(QStyle::SP_FileIcon);
    }

    if (role == Qt::ToolTipRole)
        return node->path();

    return {};
}

// --- headerData ---
QVariant FileTreeModel::headerData(int section, Qt::Orientation orientation, int role) const {
    if (orientation == Qt::Horizontal && role == Qt::DisplayRole) {
        switch (section) {
        case ColName:     return "Name";
        case ColSize:     return "Size";
        case ColType:     return "Type";
        case ColModified: return "Modified";
        }
    }
    return {};
}

// --- flags ---
Qt::ItemFlags FileTreeModel::flags(const QModelIndex& index) const {
    if (!index.isValid()) return Qt::NoItemFlags;
    return Qt::ItemIsEnabled | Qt::ItemIsSelectable;
}

// --- nodeFromIndex ---
FileSystemNode* FileTreeModel::nodeFromIndex(const QModelIndex& index) const {
    if (!index.isValid()) return m_root.get();
    return static_cast<FileSystemNode*>(index.internalPointer());
}

// --- parentDirOf (ищет родителя рекурсивно) ---
DirectoryNode* FileTreeModel::parentDirOf(FileSystemNode* node) const {
    if (!node) return nullptr;

    std::function<DirectoryNode*(DirectoryNode*, FileSystemNode*)> findParent;
    findParent = [&](DirectoryNode* dir, FileSystemNode* target) -> DirectoryNode* {
        for (const auto& child : dir->children()) {
            if (child.get() == target) return dir;
            if (child->type() == FileSystemNode::NodeType::Directory) {
                auto* sub = static_cast<DirectoryNode*>(child.get());
                auto* found = findParent(sub, target);
                if (found) return found;
            }
        }
        return nullptr;
    };

    return findParent(m_root.get(), node);
}

// --- indexForNode ---
QModelIndex FileTreeModel::indexForNode(FileSystemNode* node) const {
    if (!node || node == m_root.get()) return {};
    return indexForNodeHelper(node, m_root.get());
}

QModelIndex FileTreeModel::indexForNodeHelper(FileSystemNode* node, DirectoryNode* searchIn) const {
    for (int i = 0; i < searchIn->childCount(); ++i) {
        FileSystemNode* child = searchIn->children()[i].get();
        if (child == node)
            return createIndex(i, 0, child);
        if (child->type() == FileSystemNode::NodeType::Directory) {
            auto result = indexForNodeHelper(node, static_cast<DirectoryNode*>(child));
            if (result.isValid()) return result;
        }
    }
    return {};
}

// --- refreshNode ---
void FileTreeModel::refreshNode(DirectoryNode* dir) {
    if (!dir) return;

    QModelIndex idx = (dir == m_root.get()) ? QModelIndex() : indexForNode(dir);

    // ✅ СНАЧАЛА сохраняем старый count
    int oldCount = dir->childCount();

    // ✅ Сигнализируем об удалении старых строк
    if (oldCount > 0) {
        beginRemoveRows(idx, 0, oldCount - 1);
        endRemoveRows();
    }

    // ✅ ТОЛЬКО ПОСЛЕ этого загружаем новые данные с диска
    dir->loadFromDisk(0, 0);

    // ✅ Сигнализируем о добавлении новых строк
    int newCount = dir->childCount();
    if (newCount > 0) {
        beginInsertRows(idx, 0, newCount - 1);
        endInsertRows();
    }
}

// --- loadChildren (публичный — вызывается из MainWindow) ---
void FileTreeModel::loadChildren(const QModelIndex& parent) {
    if (!parent.isValid()) return;
    FileSystemNode* node = static_cast<FileSystemNode*>(parent.internalPointer());
    if (node->type() != FileSystemNode::NodeType::Directory) return;

    auto* dir = static_cast<DirectoryNode*>(node);
    if (dir->isLoaded()) return;

    dir->loadFromDisk(0, 0);

    if (dir->childCount() > 0) {
        beginInsertRows(parent, 0, dir->childCount() - 1);
        endInsertRows();
    }
}

// --- fetchMore ---
bool FileTreeModel::canFetchMore(const QModelIndex& parent) const {
    if (!parent.isValid()) return false;
    FileSystemNode* node = static_cast<FileSystemNode*>(parent.internalPointer());
    if (node->type() != FileSystemNode::NodeType::Directory) return false;
    auto* dir = static_cast<DirectoryNode*>(node);
    return !dir->isLoaded();
}

void FileTreeModel::fetchMore(const QModelIndex& parent) {
    loadChildren(parent);
}

bool FileTreeModel::hasChildren(const QModelIndex& parent) const {
    if (!parent.isValid()) return m_root && m_root->childCount() > 0;
    FileSystemNode* node = static_cast<FileSystemNode*>(parent.internalPointer());
    if (node->type() != FileSystemNode::NodeType::Directory) return false;
    auto* dir = static_cast<DirectoryNode*>(node);
    if (!dir->isLoaded()) return true; // предполагаем, что каталог не пуст до загрузки
    return dir->childCount() > 0;
}
