#include "filesystemoperations.h"
#include "filenode.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QDirIterator>

// ============================================================
// Список системных путей, которые нельзя трогать никогда,
// независимо от прав пользователя.
// ============================================================
static const QStringList FORBIDDEN_PATHS = {
    "/",
    "/bin",  "/sbin",  "/usr",   "/lib",  "/lib64",
    "/lib32","/libx32","/boot",  "/dev",  "/etc",
    "/proc", "/run",   "/sys",   "/root", "/var",
    "/snap", "/srv",   "/opt"
};

static bool isForbidden(const QString& path) {
    // Нормализуем путь (убираем двойные слеши, ../ и т.д.)
    QString p = QDir::cleanPath(path);

    // Точное совпадение с системным каталогом
    if (FORBIDDEN_PATHS.contains(p))
        return true;

    // Дочерний элемент запрещённого каталога (например /etc/passwd)
    for (const QString& forbidden : FORBIDDEN_PATHS) {
        if (p.startsWith(forbidden + "/"))
            return true;
    }
    return false;
}

// ---- createFile ----
bool FileSystemOperations::createFile(DirectoryNode* parent, const QString& name) {
    if (!parent) return false;
    QString fullPath = parent->path() + "/" + name;

    QFile f(fullPath);
    if (!f.open(QIODevice::WriteOnly))
        return false;
    f.close();

    QFileInfo info(fullPath);
    auto node = std::make_shared<FileNode>(name, fullPath, 0);
    node->setLastModified(info.lastModified());
    parent->addChild(node);
    return true;
}

// ---- createDirectory ----
bool FileSystemOperations::createDirectory(DirectoryNode* parent, const QString& name) {
    if (!parent) return false;
    QString fullPath = parent->path() + "/" + name;

    QDir dir;
    if (!dir.mkdir(fullPath))
        return false;

    QFileInfo info(fullPath);
    auto node = std::make_shared<DirectoryNode>(name, fullPath);
    node->setLastModified(info.lastModified());
    parent->addChild(node);
    return true;
}

// ---- remove ----
bool FileSystemOperations::remove(DirectoryNode* parent, FileSystemNode* node) {
    if (!parent || !node) return false;

    // Защита: запрещаем удаление системных путей
    if (isForbidden(node->path()))
        return false;

    bool ok = false;
    if (node->type() == FileSystemNode::NodeType::File) {
        ok = QFile::remove(node->path());
    } else {
        ok = removeRecursive(node->path());
    }

    if (ok) {
        parent->removeChild(node->name());
    }
    return ok;
}

// ---- rename ----
bool FileSystemOperations::rename(DirectoryNode* parent, FileSystemNode* node, const QString& newName) {
    if (!parent || !node || newName.isEmpty()) return false;

    // Защита: запрещаем переименование системных путей
    if (isForbidden(node->path()))
        return false;

    QString oldPath = node->path();
    QString newPath = QFileInfo(oldPath).dir().absolutePath() + "/" + newName;

    if (!QFile::rename(oldPath, newPath))
        return false;

    // Обновляем объектную модель
    node->setName(newName);
    node->setPath(newPath);

    // Если это каталог — рекурсивно обновляем пути дочерних узлов
    if (node->type() == FileSystemNode::NodeType::Directory) {
        auto* dir = static_cast<DirectoryNode*>(node);
        for (const auto& child : dir->children())
            updatePaths(child.get(), newPath);
    }

    return true;
}

// ---- move ----
bool FileSystemOperations::move(DirectoryNode* srcParent, FileSystemNode* node, DirectoryNode* dstParent) {
    if (!srcParent || !node || !dstParent) return false;
    if (srcParent == dstParent) return false;

    // Защита: запрещаем перемещение системных путей
    if (isForbidden(node->path()))
        return false;

    QString oldPath = node->path();
    QString newPath = dstParent->path() + "/" + node->name();

    // Проверка: нельзя переместить каталог внутрь себя
    if (newPath.startsWith(oldPath + "/"))
        return false;

    if (!QFile::rename(oldPath, newPath))
        return false;

    // Обновляем объектную модель
    auto shared = srcParent->findChild(node->name());
    if (!shared) return false;

    srcParent->removeChild(node->name());
    node->setPath(newPath);

    if (node->type() == FileSystemNode::NodeType::Directory) {
        auto* dir = static_cast<DirectoryNode*>(node);
        for (const auto& child : dir->children())
            updatePaths(child.get(), newPath);
    }

    dstParent->addChild(shared);
    return true;
}

// ---- copy ----
bool FileSystemOperations::copy(FileSystemNode* node, DirectoryNode* dstParent) {
    if (!node || !dstParent) return false;

    QString src = node->path();
    QString dst = dstParent->path() + "/" + node->name();

    // Обработка конфликта имён
    if (QFileInfo::exists(dst)) {
        QString base = node->name();
        QString ext;
        int dot = base.lastIndexOf('.');
        if (dot >= 0 && node->type() == FileSystemNode::NodeType::File) {
            ext  = base.mid(dot);
            base = base.left(dot);
        }
        int i = 1;
        while (QFileInfo::exists(dst)) {
            dst = dstParent->path() + "/" + base + QString(" (%1)").arg(i++) + ext;
        }
    }

    bool ok = false;
    if (node->type() == FileSystemNode::NodeType::File) {
        ok = QFile::copy(src, dst);
    } else {
        ok = copyRecursive(src, dst);
    }

    if (ok) {
        auto cloned = cloneNode(node, dstParent->path());
        if (cloned) {
            cloned->setPath(dst);
            cloned->setName(QFileInfo(dst).fileName());
            dstParent->addChild(cloned);
        }
    }
    return ok;
}

// ---- removeRecursive ----
bool FileSystemOperations::removeRecursive(const QString& path) {
    QDir dir(path);
    if (!dir.exists()) return false;

    // Сначала удалим содержимое
    const QFileInfoList entries = dir.entryInfoList(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden);
    for (const QFileInfo& fi : entries) {
        if (fi.isDir()) {
            if (!removeRecursive(fi.absoluteFilePath()))
                return false;
        } else {
            if (!QFile::remove(fi.absoluteFilePath()))
                return false;
        }
    }
    return dir.rmdir(path);
}

// ---- copyRecursive ----
bool FileSystemOperations::copyRecursive(const QString& src, const QString& dst) {
    QDir srcDir(src);
    if (!srcDir.exists()) return false;

    QDir dstDir;
    if (!dstDir.mkpath(dst)) return false;

    const QFileInfoList entries = srcDir.entryInfoList(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden);
    for (const QFileInfo& fi : entries) {
        QString srcPath = fi.absoluteFilePath();
        QString dstPath = dst + "/" + fi.fileName();
        if (fi.isDir()) {
            if (!copyRecursive(srcPath, dstPath))
                return false;
        } else {
            if (!QFile::copy(srcPath, dstPath))
                return false;
        }
    }
    return true;
}

// ---- updatePaths (рекурсивно обновляет пути после rename/move) ----
void FileSystemOperations::updatePaths(FileSystemNode* node, const QString& newBasePath) {
    QString newPath = newBasePath + "/" + node->name();
    node->setPath(newPath);

    if (node->type() == FileSystemNode::NodeType::Directory) {
        auto* dir = static_cast<DirectoryNode*>(node);
        for (const auto& child : dir->children())
            updatePaths(child.get(), newPath);
    }
}

// ---- cloneNode (глубокое клонирование объектной модели) ----
std::shared_ptr<FileSystemNode> FileSystemOperations::cloneNode(FileSystemNode* node,
                                                                  const QString& newParentPath) {
    if (!node) return nullptr;
    QString newPath = newParentPath + "/" + node->name();

    if (node->type() == FileSystemNode::NodeType::File) {
        auto f = std::make_shared<FileNode>(node->name(), newPath,
                                            static_cast<FileNode*>(node)->size());
        f->setLastModified(node->lastModified());
        return f;
    } else {
        auto d = std::make_shared<DirectoryNode>(node->name(), newPath);
        d->setLastModified(node->lastModified());
        auto* srcDir = static_cast<DirectoryNode*>(node);
        for (const auto& child : srcDir->children()) {
            auto childClone = cloneNode(child.get(), newPath);
            if (childClone) d->addChild(childClone);
        }
        return d;
    }
}
