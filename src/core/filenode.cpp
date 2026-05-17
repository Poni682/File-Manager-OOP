#include "filenode.h"
#include <QFileInfo>

FileNode::FileNode(const QString& name, const QString& path, qint64 size)
    : FileSystemNode(name, path), m_size(size)
{}

qint64 FileNode::size() const { return m_size; }
void FileNode::setSize(qint64 size) { m_size = size; }

bool FileNode::isValid() const {
    return QFileInfo::exists(m_path);
}

QString FileNode::displaySize() const {
    if (m_size < 1024)
        return QString("%1 B").arg(m_size);
    if (m_size < 1024 * 1024)
        return QString("%1 KB").arg(m_size / 1024.0, 0, 'f', 1);
    if (m_size < 1024LL * 1024 * 1024)
        return QString("%1 MB").arg(m_size / (1024.0 * 1024), 0, 'f', 1);
    return QString("%1 GB").arg(m_size / (1024.0 * 1024 * 1024), 0, 'f', 2);
}

QString FileNode::iconName() const {
    // Определяем иконку по расширению
    QString ext = m_name.section('.', -1).toLower();
    if (ext == "png" || ext == "jpg" || ext == "jpeg" || ext == "gif" || ext == "bmp" || ext == "svg")
        return "image-x-generic";
    if (ext == "mp3" || ext == "wav" || ext == "ogg" || ext == "flac")
        return "audio-x-generic";
    if (ext == "mp4" || ext == "avi" || ext == "mkv" || ext == "mov")
        return "video-x-generic";
    if (ext == "pdf")
        return "application-pdf";
    if (ext == "cpp" || ext == "h" || ext == "py" || ext == "js" || ext == "ts" || ext == "java")
        return "text-x-script";
    if (ext == "txt" || ext == "md" || ext == "log")
        return "text-x-generic";
    if (ext == "zip" || ext == "tar" || ext == "gz" || ext == "bz2" || ext == "xz" || ext == "7z")
        return "package-x-generic";
    return "text-x-generic";
}

void FileNode::traverse(const std::function<void(FileSystemNode*, int)>& visitor, int depth) {
    visitor(this, depth);
}
