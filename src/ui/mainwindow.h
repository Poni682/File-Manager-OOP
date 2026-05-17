#pragma once

#include <QMainWindow>
#include <QTreeView>
#include <QListWidget>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSplitter>
#include <QToolBar>
#include <QStatusBar>
#include <memory>
#include "filetreemodel.h"
#include "directorynode.h"

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override = default;

private slots:
    // Навигация
    void onTreeClicked(const QModelIndex& index);
    void onTreeExpanded(const QModelIndex& index);
    void onListDoubleClicked(QListWidgetItem* item);
    void onNavigateUp();

    // Операции (вызываются из тулбара / контекстного меню)
    void onCreateFile();
    void onCreateDir();
    void onDeleteSelected();
    void onRenameSelected();
    void onMoveCopySelected();
    void onRefresh();
    void onNavigateHome();

    // Контекстное меню в дереве
    void showTreeContextMenu(const QPoint& pos);
    // Контекстное меню в списке
    void showListContextMenu(const QPoint& pos);

    // F2
    void onF2Pressed();

private:
    void setupUi();
    void setupToolBar();
    void setupMenuBar();
    void setupConnections();

    // Обновление правой панели
    void populateFileList(DirectoryNode* dir);

    // Вспомогательные
    FileSystemNode* selectedTreeNode() const;
    FileSystemNode* selectedListNode() const;
    DirectoryNode*  currentDirectory() const;
    void            navigateTo(DirectoryNode* dir);
    void            statusMsg(const QString& msg);

    // UI widgets
    QSplitter*      m_splitter       = nullptr;
    QTreeView*      m_treeView       = nullptr;
    QListWidget*    m_fileList       = nullptr;
    QLineEdit*      m_pathEdit       = nullptr;
    QPushButton*    m_copyPathBtn    = nullptr;
    QToolBar*       m_toolBar        = nullptr;

    // Model
    std::shared_ptr<DirectoryNode> m_rootNode;
    FileTreeModel*                 m_treeModel  = nullptr;

    // State
    DirectoryNode* m_currentDir = nullptr;

    // Actions
    QAction* m_actCreateFile = nullptr;
    QAction* m_actCreateDir  = nullptr;
    QAction* m_actDelete     = nullptr;
    QAction* m_actRename     = nullptr;
    QAction* m_actMoveCopy   = nullptr;
    QAction* m_actRefresh    = nullptr;
    QAction* m_actUp         = nullptr;
    QAction* m_actHome       = nullptr;
};
