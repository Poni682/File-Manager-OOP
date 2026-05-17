#include <QtTest/QtTest>
#include <QTemporaryDir>
#include <QFile>
#include <memory>

// Подключаем тестируемые классы
// (предполагаем, что INCLUDEPATH настроен на src/core и src/operations)
#include "filenode.h"
#include "directorynode.h"
#include "filesystemoperations.h"
#include "filetreemodel.h"

// ============================================================
// Тесты
// ============================================================
class TestFileManager : public QObject {
    Q_OBJECT

private slots:

    // ----------------------------------------------------------
    // 1. FileNode: корректно сохраняет имя, путь и размер
    // ----------------------------------------------------------
    void test_FileNode_BasicMetadata() {
        FileNode node("readme.txt", "/home/user/readme.txt", 1024);
        QCOMPARE(node.name(), QString("readme.txt"));
        QCOMPARE(node.path(), QString("/home/user/readme.txt"));
        QCOMPARE(node.size(), qint64(1024));
        QCOMPARE(node.type(), FileSystemNode::NodeType::File);
    }

    // ----------------------------------------------------------
    // 2. FileNode: displaySize форматирует байты / KB / MB / GB
    // ----------------------------------------------------------
    void test_FileNode_DisplaySize() {
        QCOMPARE(FileNode("a", "/a", 500).displaySize(),   QString("500 B"));
        QCOMPARE(FileNode("b", "/b", 2048).displaySize(),  QString("2.0 KB"));
        QCOMPARE(FileNode("c", "/c", 1048576).displaySize(), QString("1.0 MB"));
        // 1 GB
        FileNode gb("d", "/d", 1073741824LL);
        QVERIFY(gb.displaySize().contains("GB"));
    }

    // ----------------------------------------------------------
    // 3. FileNode: iconName возвращает правильный тип по расширению
    // ----------------------------------------------------------
    void test_FileNode_IconName() {
        QCOMPARE(FileNode("img.png",  "/img.png",  0).iconName(), QString("image-x-generic"));
        QCOMPARE(FileNode("song.mp3", "/song.mp3", 0).iconName(), QString("audio-x-generic"));
        QCOMPARE(FileNode("vid.mp4",  "/vid.mp4",  0).iconName(), QString("video-x-generic"));
        QCOMPARE(FileNode("doc.pdf",  "/doc.pdf",  0).iconName(), QString("application-pdf"));
        QCOMPARE(FileNode("arc.zip",  "/arc.zip",  0).iconName(), QString("package-x-generic"));
        QCOMPARE(FileNode("src.cpp",  "/src.cpp",  0).iconName(), QString("text-x-script"));
        QCOMPARE(FileNode("unknown.xyz", "/x", 0).iconName(),     QString("text-x-generic"));
    }

    // ----------------------------------------------------------
    // 4. DirectoryNode: addChild / childCount / findChild
    // ----------------------------------------------------------
    void test_DirectoryNode_AddAndFindChild() {
        DirectoryNode dir("docs", "/docs");
        QCOMPARE(dir.childCount(), 0);

        auto file = std::make_shared<FileNode>("note.txt", "/docs/note.txt", 100);
        dir.addChild(file);

        QCOMPARE(dir.childCount(), 1);
        auto found = dir.findChild("note.txt");
        QVERIFY(found != nullptr);
        QCOMPARE(found->name(), QString("note.txt"));
    }

    // ----------------------------------------------------------
    // 5. DirectoryNode: removeChild удаляет существующий узел
    // ----------------------------------------------------------
    void test_DirectoryNode_RemoveChild() {
        DirectoryNode dir("dir", "/dir");
        dir.addChild(std::make_shared<FileNode>("file.txt", "/dir/file.txt", 0));
        QCOMPARE(dir.childCount(), 1);

        bool removed = dir.removeChild("file.txt");
        QVERIFY(removed);
        QCOMPARE(dir.childCount(), 0);

        // Попытка удалить несуществующий — возвращает false
        QVERIFY(!dir.removeChild("ghost.txt"));
    }

    // ----------------------------------------------------------
    // 6. DirectoryNode: рекурсивный size суммирует файлы
    // ----------------------------------------------------------
    void test_DirectoryNode_RecursiveSize() {
        auto root = std::make_shared<DirectoryNode>("root", "/root");
        root->addChild(std::make_shared<FileNode>("a.txt", "/root/a.txt", 300));
        root->addChild(std::make_shared<FileNode>("b.txt", "/root/b.txt", 700));

        auto sub = std::make_shared<DirectoryNode>("sub", "/root/sub");
        sub->addChild(std::make_shared<FileNode>("c.txt", "/root/sub/c.txt", 1000));
        root->addChild(sub);

        QCOMPARE(root->size(), qint64(2000));
    }

    // ----------------------------------------------------------
    // 7. DirectoryNode: findByPath ищет рекурсивно
    // ----------------------------------------------------------
    void test_DirectoryNode_FindByPath() {
        auto root = std::make_shared<DirectoryNode>("root", "/root");
        auto sub  = std::make_shared<DirectoryNode>("sub", "/root/sub");
        auto file = std::make_shared<FileNode>("deep.txt", "/root/sub/deep.txt", 0);
        sub->addChild(file);
        root->addChild(sub);

        auto found = root->findByPath("/root/sub/deep.txt");
        QVERIFY(found != nullptr);
        QCOMPARE(found->name(), QString("deep.txt"));

        QVERIFY(root->findByPath("/nonexistent") == nullptr);
    }

    // ----------------------------------------------------------
    // 8. FileSystemOperations::createFile создаёт файл на диске
    //    и добавляет FileNode в родительский каталог
    // ----------------------------------------------------------
    void test_Operations_CreateFile() {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());

        auto parent = std::make_shared<DirectoryNode>("tmp", tmp.path());
        bool ok = FileSystemOperations::createFile(parent.get(), "hello.txt");
        QVERIFY(ok);
        QVERIFY(QFile::exists(tmp.path() + "/hello.txt"));
        QCOMPARE(parent->childCount(), 1);
        QCOMPARE(parent->findChild("hello.txt")->name(), QString("hello.txt"));
    }

    // ----------------------------------------------------------
    // 9. FileSystemOperations::rename переименовывает файл
    //    и обновляет имя/путь в модели
    // ----------------------------------------------------------
    void test_Operations_RenameFile() {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());

        auto parent = std::make_shared<DirectoryNode>("tmp", tmp.path());
        FileSystemOperations::createFile(parent.get(), "old.txt");

        FileSystemNode* node = parent->findChild("old.txt").get();
        QVERIFY(node);

        bool ok = FileSystemOperations::rename(parent.get(), node, "new.txt");
        QVERIFY(ok);
        QVERIFY( QFile::exists(tmp.path() + "/new.txt"));
        QVERIFY(!QFile::exists(tmp.path() + "/old.txt"));
        QCOMPARE(node->name(), QString("new.txt"));
        QCOMPARE(node->path(), tmp.path() + "/new.txt");
    }

    // ----------------------------------------------------------
    // 10. FileTreeModel: rowCount / data / nodeFromIndex
    // ----------------------------------------------------------
    void test_FileTreeModel_BasicAccess() {
        auto root = std::make_shared<DirectoryNode>("root", "/root");
        root->addChild(std::make_shared<FileNode>("alpha.txt", "/root/alpha.txt", 42));
        root->addChild(std::make_shared<FileNode>("beta.cpp",  "/root/beta.cpp",  99));

        auto subDir = std::make_shared<DirectoryNode>("sub", "/root/sub");
        subDir->setLoaded(true);
        root->addChild(subDir);

        FileTreeModel model(root);

        // Три дочерних элемента корня
        QCOMPARE(model.rowCount(QModelIndex()), 3);

        // Имя первого элемента
        QModelIndex idx0 = model.index(0, 0, QModelIndex());
        QCOMPARE(model.data(idx0, Qt::DisplayRole).toString(), QString("alpha.txt"));

        // nodeFromIndex возвращает правильный узел
        FileSystemNode* node = model.nodeFromIndex(idx0);
        QVERIFY(node);
        QCOMPARE(node->name(), QString("alpha.txt"));

        // Подкаталог не имеет загруженных детей
        QModelIndex idxSub = model.index(2, 0, QModelIndex());
        QCOMPARE(model.rowCount(idxSub), 0);
    }
};

QTEST_MAIN(TestFileManager)
#include "tst_filemanager.moc"
