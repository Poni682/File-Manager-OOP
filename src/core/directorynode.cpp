#include "directorynode.h"
#include "filenode.h"
#include <QDir>
#include <QFileInfo>
#include <QFileInfoList>

DirectoryNode::DirectoryNode(const QString& name, const QString& path)
    : FileSystemNode(name, path)
{}

qint64 DirectoryNode::size() const {
    qint64 total = 0;
    for (const auto& child : m_children)
        total += child->size();
    return total;
}

bool DirectoryNode::isValid() const {
    return QDir(m_path).exists();
}

QString DirectoryNode::displaySize() const {
    qint64 s = size();
    if (s < 1024)       return QString("%1 B").arg(s);
    if (s < 1024*1024)  return QString("%1 KB").arg(s/1024.0, 0, 'f', 1);
    return QString("%1 MB").arg(s/(1024.0*1024), 0, 'f', 1);
}

QString DirectoryNode::iconName() const {
    return "folder";
}

void DirectoryNode::addChild(NodePtr node) {
    m_children.push_back(std::move(node));
}

bool DirectoryNode::removeChild(const QString& name) {
    auto it = std::find_if(m_children.begin(), m_children.end(),
        [&name](const NodePtr& n){ return n->name() == name; });
    if (it != m_children.end()) {
        m_children.erase(it);
        return true;
    }
    return false;
}

DirectoryNode::NodePtr DirectoryNode::findChild(const QString& name) const {
    for (const auto& c : m_children)
        if (c->name() == name) return c;
    return nullptr;
}

DirectoryNode::NodePtr DirectoryNode::findByPath(const QString& path) const {
    for (const auto& c : m_children) {
        if (c->path() == path) return c;
        if (c->type() == NodeType::Directory) {
            auto sub = std::static_pointer_cast<DirectoryNode>(c)->findByPath(path);
            if (sub) return sub;
        }
    }
    return nullptr;
}

const std::vector<DirectoryNode::NodePtr>& DirectoryNode::children() const {
    return m_children;
}

int DirectoryNode::childCount() const {
    return static_cast<int>(m_children.size());
}

int DirectoryNode::row(FileSystemNode* node) const {
    for (int i = 0; i < (int)m_children.size(); ++i)
        if (m_children[i].get() == node) return i;
    return -1;
}

void DirectoryNode::loadFromDisk(int maxDepth, int currentDepth) {
    if (currentDepth > maxDepth) return;
    m_children.clear();

    QDir dir(m_path);
    dir.setFilter(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden);
    dir.setSorting(QDir::DirsFirst | QDir::Name | QDir::IgnoreCase);

    const QFileInfoList entries = dir.entryInfoList();
    for (const QFileInfo& info : entries) {
        if (info.isDir()) {
            auto childDir = std::make_shared<DirectoryNode>(info.fileName(), info.absoluteFilePath());
            childDir->setLastModified(info.lastModified());
            if (currentDepth < maxDepth)
                childDir->loadFromDisk(maxDepth, currentDepth + 1);
            childDir->setLoaded(currentDepth < maxDepth);
            m_children.push_back(childDir);
        } else {
            auto childFile = std::make_shared<FileNode>(info.fileName(), info.absoluteFilePath(), info.size());
            childFile->setLastModified(info.lastModified());
            m_children.push_back(childFile);
        }
    }
    m_loaded = true;
}

void DirectoryNode::refresh() {
    loadFromDisk(0, 0);
}

void DirectoryNode::traverse(const std::function<void(FileSystemNode*, int)>& visitor, int depth) {
    visitor(this, depth);
    for (const auto& child : m_children)
        child->traverse(visitor, depth + 1);
}

bool DirectoryNode::isLoaded() const { return m_loaded; }
void DirectoryNode::setLoaded(bool loaded) { m_loaded = loaded; }
