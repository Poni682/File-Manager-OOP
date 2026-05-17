#include "mainwindow.h"
#include "filenode.h"
#include "filesystemoperations.h"
#include "operationdialog.h"
#include "demoinit.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSplitter>
#include <QTreeView>
#include <QListWidget>
#include <QListWidgetItem>
#include <QToolBar>
#include <QMenuBar>
#include <QStatusBar>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QAction>
#include <QMessageBox>
#include <QInputDialog>
#include <QFileDialog>
#include <QContextMenuEvent>
#include <QMenu>
#include <QHeaderView>
#include <QKeySequence>
#include <QDir>
#include <QStandardPaths>
#include <QApplication>
#include <QStyle>
#include <QClipboard>

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setWindowTitle("Qt6 File Manager");
    resize(1100, 700);

    QString homePath = QStandardPaths::writableLocation(QStandardPaths::HomeLocation);
    DemoInit::createDemo(homePath);

    m_rootNode = std::make_shared<DirectoryNode>("/", "/");
    m_rootNode->loadFromDisk(1, 0);

    m_treeModel = new FileTreeModel(m_rootNode, this);

    setupUi();
    setupToolBar();
    setupMenuBar();
    setupConnections();

    m_currentDir = m_rootNode.get();
    statusMsg("Ready. Demo folder created at " + homePath + "/DemoFolder");
}

void MainWindow::setupUi() {
    QWidget* central = new QWidget(this);
    setCentralWidget(central);

    QVBoxLayout* mainLayout = new QVBoxLayout(central);
    mainLayout->setContentsMargins(4, 4, 4, 4);
    mainLayout->setSpacing(4);

    QWidget*     pathBar    = new QWidget(this);
    QHBoxLayout* pathLayout = new QHBoxLayout(pathBar);
    pathLayout->setContentsMargins(0, 0, 0, 0);
    pathLayout->setSpacing(4);

    QLabel* pathIcon = new QLabel(this);
    pathIcon->setPixmap(style()->standardIcon(QStyle::SP_DirOpenIcon).pixmap(16, 16));
    pathLayout->addWidget(pathIcon);

    m_pathEdit = new QLineEdit("/", this);
    m_pathEdit->setReadOnly(true);
    m_pathEdit->setStyleSheet(
        "QLineEdit {"
        "  background: palette(base);"
        "  border: 1px solid palette(mid);"
        "  border-radius: 4px;"
        "  padding: 3px 6px;"
        "  font-family: monospace;"
        "  font-size: 12px;"
        "}"
        "QLineEdit:focus {"
        "  border-color: palette(highlight);"
        "}"
        );
    pathLayout->addWidget(m_pathEdit, 1);

    m_copyPathBtn = new QPushButton(this);
    m_copyPathBtn->setIcon(style()->standardIcon(QStyle::SP_DialogSaveButton));
    m_copyPathBtn->setText("Copy path");
    m_copyPathBtn->setToolTip("Copy current path to clipboard (Ctrl+Shift+C)");
    m_copyPathBtn->setFixedHeight(m_pathEdit->sizeHint().height());
    m_copyPathBtn->setShortcut(QKeySequence("Ctrl+Shift+C"));
    m_copyPathBtn->setStyleSheet(
        "QPushButton {"
        "  border: 1px solid palette(mid);"
        "  border-radius: 4px;"
        "  padding: 3px 10px;"
        "  background: palette(button);"
        "}"
        "QPushButton:hover  { background: palette(light); }"
        "QPushButton:pressed{ background: palette(mid);   }"
        );
    pathLayout->addWidget(m_copyPathBtn);

    mainLayout->addWidget(pathBar);

    m_splitter = new QSplitter(Qt::Horizontal, this);

    m_treeView = new QTreeView(m_splitter);
    m_treeView->setModel(m_treeModel);
    m_treeView->setHeaderHidden(false);
    m_treeView->header()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_treeView->header()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_treeView->header()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_treeView->header()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    m_treeView->setSelectionMode(QAbstractItemView::SingleSelection);
    m_treeView->setContextMenuPolicy(Qt::CustomContextMenu);
    m_treeView->setAnimated(true);
    m_treeView->setIndentation(20);
    m_treeView->setSortingEnabled(true);
    m_treeView->setMinimumWidth(320);

    m_fileList = new QListWidget(m_splitter);
    m_fileList->setViewMode(QListView::ListMode);
    m_fileList->setIconSize(QSize(32, 32));
    m_fileList->setSelectionMode(QAbstractItemView::SingleSelection);
    m_fileList->setContextMenuPolicy(Qt::CustomContextMenu);
    m_fileList->setSpacing(2);
    m_fileList->setResizeMode(QListView::Adjust);

    m_splitter->addWidget(m_treeView);
    m_splitter->addWidget(m_fileList);
    m_splitter->setStretchFactor(0, 2);
    m_splitter->setStretchFactor(1, 3);
    m_splitter->setSizes({380, 700});

    mainLayout->addWidget(m_splitter, 1);
}

void MainWindow::setupToolBar() {
    m_toolBar = addToolBar("Main");
    m_toolBar->setMovable(false);
    m_toolBar->setIconSize(QSize(20, 20));
    m_toolBar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);

    QStyle* s = style();

    m_actUp = new QAction(s->standardIcon(QStyle::SP_ArrowUp), "Up", this);
    m_actUp->setShortcut(QKeySequence(Qt::ALT | Qt::Key_Up));
    m_toolBar->addAction(m_actUp);

    m_actHome = new QAction(s->standardIcon(QStyle::SP_DirHomeIcon), "Home", this);
    m_toolBar->addAction(m_actHome);

    m_actRefresh = new QAction(s->standardIcon(QStyle::SP_BrowserReload), "Refresh", this);
    m_actRefresh->setShortcut(QKeySequence(Qt::Key_F5));
    m_toolBar->addAction(m_actRefresh);

    m_toolBar->addSeparator();

    m_actCreateFile = new QAction(s->standardIcon(QStyle::SP_FileIcon), "New File", this);
    m_toolBar->addAction(m_actCreateFile);

    m_actCreateDir = new QAction(s->standardIcon(QStyle::SP_DirIcon), "New Folder", this);
    m_toolBar->addAction(m_actCreateDir);

    m_toolBar->addSeparator();

    m_actRename = new QAction(s->standardIcon(QStyle::SP_FileDialogDetailedView), "Rename", this);
    m_actRename->setShortcut(QKeySequence(Qt::Key_F2));
    m_toolBar->addAction(m_actRename);

    m_actMoveCopy = new QAction(s->standardIcon(QStyle::SP_FileDialogNewFolder), "Move/Copy", this);
    m_toolBar->addAction(m_actMoveCopy);

    m_actDelete = new QAction(s->standardIcon(QStyle::SP_TrashIcon), "Delete", this);
    m_actDelete->setShortcut(QKeySequence(Qt::Key_Delete));
    m_toolBar->addAction(m_actDelete);
}

void MainWindow::setupMenuBar() {
    QMenu* fileMenu = menuBar()->addMenu("&File");
    fileMenu->addAction(m_actCreateFile);
    fileMenu->addAction(m_actCreateDir);
    fileMenu->addSeparator();
    fileMenu->addAction(m_actDelete);
    fileMenu->addSeparator();
    QAction* exitAct = fileMenu->addAction("E&xit");
    connect(exitAct, &QAction::triggered, qApp, &QApplication::quit);

    QMenu* editMenu = menuBar()->addMenu("&Edit");
    editMenu->addAction(m_actRename);
    editMenu->addAction(m_actMoveCopy);
    editMenu->addSeparator();
    editMenu->addAction(m_actRefresh);

    QMenu* viewMenu = menuBar()->addMenu("&View");
    viewMenu->addAction(m_actUp);
    viewMenu->addAction(m_actHome);

    QMenu* helpMenu = menuBar()->addMenu("&Help");
    QAction* aboutAct = helpMenu->addAction("About");
    connect(aboutAct, &QAction::triggered, this, [this]{
        QMessageBox::about(this, "About Qt6 File Manager",
                           "<b>Qt6 File Manager</b><br>"
                           "Demonstrates OOP hierarchy: <code>FileSystemNode → FileNode / DirectoryNode</code><br>"
                           "Operations via <code>FileSystemOperations</code> (service class)<br>"
                           "Qt Model/View via <code>FileTreeModel</code><br><br>"
                           "Build with: <code>qmake &amp;&amp; make</code>");
    });
}

void MainWindow::setupConnections() {
    connect(m_treeView, &QTreeView::clicked,   this, &MainWindow::onTreeClicked);
    connect(m_treeView, &QTreeView::expanded,  this, &MainWindow::onTreeExpanded);
    connect(m_treeView, &QTreeView::customContextMenuRequested,
            this, &MainWindow::showTreeContextMenu);

    connect(m_fileList, &QListWidget::itemDoubleClicked, this, &MainWindow::onListDoubleClicked);
    connect(m_fileList, &QListWidget::customContextMenuRequested,
            this, &MainWindow::showListContextMenu);

    connect(m_actCreateFile, &QAction::triggered, this, &MainWindow::onCreateFile);
    connect(m_actCreateDir,  &QAction::triggered, this, &MainWindow::onCreateDir);
    connect(m_actDelete,     &QAction::triggered, this, &MainWindow::onDeleteSelected);
    connect(m_actRename,     &QAction::triggered, this, &MainWindow::onRenameSelected);
    connect(m_actMoveCopy,   &QAction::triggered, this, &MainWindow::onMoveCopySelected);
    connect(m_actRefresh,    &QAction::triggered, this, &MainWindow::onRefresh);
    connect(m_actUp,         &QAction::triggered, this, &MainWindow::onNavigateUp);
    connect(m_actHome,       &QAction::triggered, this, &MainWindow::onNavigateHome);

    connect(m_copyPathBtn, &QPushButton::clicked, this, [this]() {
        QApplication::clipboard()->setText(m_pathEdit->text());
        statusMsg("Path copied: " + m_pathEdit->text());
    });
}

// ---- Навигация ----
void MainWindow::onTreeClicked(const QModelIndex& index) {
    FileSystemNode* node = m_treeModel->nodeFromIndex(index);
    if (!node) return;

    if (node->type() == FileSystemNode::NodeType::Directory) {
        auto* dir = static_cast<DirectoryNode*>(node);
        if (!dir->isLoaded()) {
            m_treeModel->fetchMore(index);
        }
        navigateTo(dir);
    }
}

void MainWindow::onTreeExpanded(const QModelIndex& index) {
    FileSystemNode* node = m_treeModel->nodeFromIndex(index);
    if (!node || node->type() != FileSystemNode::NodeType::Directory) return;
    auto* dir = static_cast<DirectoryNode*>(node);

    for (const auto& child : dir->children()) {
        if (child->type() == FileSystemNode::NodeType::Directory) {
            auto* childDir = static_cast<DirectoryNode*>(child.get());
            if (!childDir->isLoaded()) {
                QModelIndex childIdx = m_treeModel->indexForNode(child.get());
                m_treeModel->loadChildren(childIdx);
            }
        }
    }
}

void MainWindow::onListDoubleClicked(QListWidgetItem* item) {
    if (!item) return;
    FileSystemNode* node = reinterpret_cast<FileSystemNode*>(item->data(Qt::UserRole).value<quintptr>());
    if (!node) return;

    if (node->type() == FileSystemNode::NodeType::Directory) {
        auto* dir = static_cast<DirectoryNode*>(node);
        if (!dir->isLoaded()) dir->loadFromDisk(0, 0);

        QModelIndex idx = m_treeModel->indexForNode(dir);
        if (idx.isValid()) {
            m_treeView->expand(idx);
            m_treeView->setCurrentIndex(idx);
        }
        navigateTo(dir);
    }
}

void MainWindow::onNavigateUp() {
    if (!m_currentDir || m_currentDir == m_rootNode.get()) return;
    DirectoryNode* parent = m_treeModel->parentDirOf(m_currentDir);
    if (parent) navigateTo(parent);
}

void MainWindow::onNavigateHome() {
    QString homePath = QStandardPaths::writableLocation(QStandardPaths::HomeLocation);
    auto* node = dynamic_cast<DirectoryNode*>(m_rootNode->findByPath(homePath).get());
    if (node) {
        navigateTo(node);
    }
}

void MainWindow::navigateTo(DirectoryNode* dir) {
    if (!dir) return;
    m_currentDir = dir;
    m_pathEdit->setText(dir->path());
    populateFileList(dir);
    statusMsg("Navigated to: " + dir->path());
}

// ---- Правая панель ----
void MainWindow::populateFileList(DirectoryNode* dir) {
    m_fileList->clear();
    if (!dir) return;

    QStyle* s = style();

    std::vector<FileSystemNode*> sorted;
    for (const auto& c : dir->children())
        sorted.push_back(c.get());
    std::stable_sort(sorted.begin(), sorted.end(), [](FileSystemNode* a, FileSystemNode* b){
        if (a->type() != b->type())
            return a->type() == FileSystemNode::NodeType::Directory;
        return a->name().toLower() < b->name().toLower();
    });

    for (FileSystemNode* node : sorted) {
        QIcon icon = (node->type() == FileSystemNode::NodeType::Directory)
        ? s->standardIcon(QStyle::SP_DirIcon)
        : s->standardIcon(QStyle::SP_FileIcon);

        QString label = node->name() + "\n" + node->displaySize();
        QListWidgetItem* item = new QListWidgetItem(icon, label, m_fileList);
        item->setData(Qt::UserRole, QVariant::fromValue(reinterpret_cast<quintptr>(node)));
        item->setToolTip(node->path() + "\n" + node->lastModified().toString("dd.MM.yyyy hh:mm"));
    }
}

// ---- Операции ----
void MainWindow::onCreateFile() {
    DirectoryNode* dir = currentDirectory();
    if (!dir) { statusMsg("Select a folder first."); return; }

    OperationDialog dlg(OperationDialog::Mode::CreateFile, {}, this);
    if (dlg.exec() != QDialog::Accepted) return;

    QString name = dlg.name();
    if (name.isEmpty()) return;

    if (FileSystemOperations::createFile(dir, name)) {
        m_treeModel->refreshNode(dir);
        populateFileList(dir);
        statusMsg("File created: " + name);
    } else {
        QMessageBox::warning(this, "Error", "Cannot create file: " + name);
    }
}

void MainWindow::onCreateDir() {
    DirectoryNode* dir = currentDirectory();
    if (!dir) { statusMsg("Select a folder first."); return; }

    OperationDialog dlg(OperationDialog::Mode::CreateDir, {}, this);
    if (dlg.exec() != QDialog::Accepted) return;

    QString name = dlg.name();
    if (name.isEmpty()) return;

    if (FileSystemOperations::createDirectory(dir, name)) {
        m_treeModel->refreshNode(dir);
        populateFileList(dir);
        statusMsg("Directory created: " + name);
    } else {
        QMessageBox::warning(this, "Error", "Cannot create directory: " + name);
    }
}

void MainWindow::onDeleteSelected() {
    FileSystemNode* node = selectedListNode();
    if (!node) node = selectedTreeNode();
    if (!node || node == m_rootNode.get()) return;

    DirectoryNode* parent = m_treeModel->parentDirOf(node);
    if (!parent) return;

    QString nodeName = node->name();
    bool isCurrentDir = (m_currentDir == node);

    auto answer = QMessageBox::question(this, "Delete",
                                        QString("Delete \"%1\"?\nThis operation cannot be undone.").arg(nodeName),
                                        QMessageBox::Yes | QMessageBox::No);

    if (answer != QMessageBox::Yes) return;

    if (FileSystemOperations::remove(parent, node)) {
        m_treeModel->refreshNode(parent);
        if (isCurrentDir) {
            navigateTo(parent);
        } else {
            populateFileList(m_currentDir);
        }
        statusMsg("Deleted: " + nodeName);
    } else {
        QMessageBox::warning(this, "Cannot Delete",
                             QString("Cannot delete \"%1\".\n\n"
                                     "This may be a protected system path, or you may not have permission.")
                                 .arg(nodeName));
    }
}

void MainWindow::onRenameSelected() {
    FileSystemNode* node = selectedListNode();
    if (!node) node = selectedTreeNode();
    if (!node || node == m_rootNode.get()) return;

    DirectoryNode* parent = m_treeModel->parentDirOf(node);
    if (!parent) return;

    QString oldName = node->name();

    OperationDialog dlg(OperationDialog::Mode::Rename, oldName, this);
    if (dlg.exec() != QDialog::Accepted) return;

    QString newName = dlg.name();
    if (newName.isEmpty() || newName == oldName) return;

    if (FileSystemOperations::rename(parent, node, newName)) {
        m_treeModel->refreshNode(parent);
        populateFileList(m_currentDir);
        statusMsg("Renamed to: " + newName);
    } else {
        QMessageBox::warning(this, "Cannot Rename",
                             QString("Cannot rename \"%1\".\n\n"
                                     "This may be a protected system path, or you may not have permission.")
                                 .arg(node->path()));
    }
}

void MainWindow::onMoveCopySelected() {
    FileSystemNode* node = selectedListNode();
    if (!node) node = selectedTreeNode();
    if (!node || node == m_rootNode.get()) return;

    DirectoryNode* srcParent = m_treeModel->parentDirOf(node);
    if (!srcParent) return;

    QString nodePath = node->path();
    QString nodeName = node->name();
    QString currentDirPath = m_currentDir ? m_currentDir->path() : "/";

    OperationDialog dlg(OperationDialog::Mode::MoveCopy, nodeName, this);
    if (dlg.exec() != QDialog::Accepted) return;

    QString dstPath = dlg.name();
    bool    doCopy  = dlg.isCopy();
    if (dstPath.isEmpty()) return;

    auto dstNodePtr = m_rootNode->findByPath(dstPath);
    DirectoryNode* dstDir = nullptr;
    if (dstNodePtr && dstNodePtr->type() == FileSystemNode::NodeType::Directory) {
        dstDir = static_cast<DirectoryNode*>(dstNodePtr.get());
    } else {
        QDir d(dstPath);
        if (!d.exists()) {
            QMessageBox::warning(this, "Error", "Destination path does not exist:\n" + dstPath);
            return;
        }
        auto tmpDir = std::make_shared<DirectoryNode>(d.dirName(), dstPath);
        tmpDir->loadFromDisk(0, 0);
        m_rootNode->addChild(tmpDir);
        dstDir = tmpDir.get();
    }

    if (!node || srcParent->findChild(nodeName) != srcParent->findChild(nodeName)) {
        QMessageBox::warning(this, "Error", "Source node is no longer available");
        return;
    }

    bool ok = false;
    if (doCopy) {
        ok = FileSystemOperations::copy(node, dstDir);
        if (ok) statusMsg("Copied to: " + dstPath);
    } else {
        ok = FileSystemOperations::move(srcParent, node, dstDir);
        if (ok) statusMsg("Moved to: " + dstPath);
    }

    if (ok) {
        // Важно! ВСЕ указатели устарели, только через findByPath!
        m_treeModel->refreshNode(srcParent);
        if (srcParent != dstDir)
            m_treeModel->refreshNode(dstDir);

        // m_currentDir и node могли устареть после обновления дерева!
        auto newCurrentDirPtr = m_rootNode->findByPath(currentDirPath);
        DirectoryNode* newCurrentDir = newCurrentDirPtr && newCurrentDirPtr->type() == FileSystemNode::NodeType::Directory
                                           ? static_cast<DirectoryNode*>(newCurrentDirPtr.get()) : m_rootNode.get();

        // если переместили текущую папку — переключаемся на новый путь
        if (!doCopy && nodePath == currentDirPath) {
            // Новый путь = <dstParent>/<nodeName>
            QString movedPath = dstDir->path() + "/" + nodeName;
            auto movedDirPtr = m_rootNode->findByPath(movedPath);
            if (movedDirPtr && movedDirPtr->type() == FileSystemNode::NodeType::Directory)
                newCurrentDir = static_cast<DirectoryNode*>(movedDirPtr.get());
            else
                newCurrentDir = dstDir;
        }
        navigateTo(newCurrentDir);
    } else {
        QMessageBox::warning(this, "Cannot " + QString(doCopy ? "Copy" : "Move"),
                             QString("Cannot %1 \"%2\".\n\n"
                                     "This may be a protected system path, or you may not have permission.")
                                 .arg(doCopy ? "copy" : "move", nodePath));
    }
}

void MainWindow::onRefresh() {
    DirectoryNode* dir = currentDirectory();
    if (!dir) dir = m_rootNode.get();
    m_treeModel->refreshNode(dir);
    populateFileList(dir);
    statusMsg("Refreshed: " + dir->path());
}

void MainWindow::onF2Pressed() {
    onRenameSelected();
}

// ---- Контекстные меню ----
void MainWindow::showTreeContextMenu(const QPoint& pos) {
    QModelIndex idx = m_treeView->indexAt(pos);
    FileSystemNode* node = m_treeModel->nodeFromIndex(idx);

    QMenu menu(this);
    menu.addAction(m_actCreateFile);
    menu.addAction(m_actCreateDir);
    if (node && node != m_rootNode.get()) {
        menu.addSeparator();
        menu.addAction(m_actRename);
        menu.addAction(m_actMoveCopy);
        menu.addSeparator();
        menu.addAction(m_actDelete);
    }
    menu.addSeparator();
    menu.addAction(m_actRefresh);
    menu.exec(m_treeView->viewport()->mapToGlobal(pos));
}

void MainWindow::showListContextMenu(const QPoint& pos) {
    QListWidgetItem* item = m_fileList->itemAt(pos);
    QMenu menu(this);
    menu.addAction(m_actCreateFile);
    menu.addAction(m_actCreateDir);
    if (item) {
        menu.addSeparator();
        menu.addAction(m_actRename);
        menu.addAction(m_actMoveCopy);
        menu.addSeparator();
        menu.addAction(m_actDelete);
    }
    menu.addSeparator();
    menu.addAction(m_actRefresh);
    menu.exec(m_fileList->viewport()->mapToGlobal(pos));
}

FileSystemNode* MainWindow::selectedTreeNode() const {
    QModelIndex idx = m_treeView->currentIndex();
    return m_treeModel->nodeFromIndex(idx);
}

FileSystemNode* MainWindow::selectedListNode() const {
    QListWidgetItem* item = m_fileList->currentItem();
    if (!item) return nullptr;
    return reinterpret_cast<FileSystemNode*>(item->data(Qt::UserRole).value<quintptr>());
}

DirectoryNode* MainWindow::currentDirectory() const {
    return m_currentDir;
}

void MainWindow::statusMsg(const QString& msg) {
    statusBar()->showMessage(msg, 5000);
}
