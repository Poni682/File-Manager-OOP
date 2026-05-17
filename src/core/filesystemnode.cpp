#include "filesystemnode.h"

FileSystemNode::FileSystemNode(const QString& name, const QString& path)
    : m_name(name), m_path(path), m_lastModified(QDateTime::currentDateTime())
{}

QString FileSystemNode::name() const { return m_name; }
QString FileSystemNode::path() const { return m_path; }
QDateTime FileSystemNode::lastModified() const { return m_lastModified; }

void FileSystemNode::setName(const QString& name) { m_name = name; }
void FileSystemNode::setPath(const QString& path) { m_path = path; }
void FileSystemNode::setLastModified(const QDateTime& dt) { m_lastModified = dt; }
