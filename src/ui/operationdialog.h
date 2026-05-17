#pragma once

#include <QDialog>
#include <QLineEdit>
#include <QComboBox>
#include <QLabel>

// ============================================================
// OperationDialog — диалоговое окно для операций:
//   - создание файла / каталога
//   - переименование
//   - копирование / перемещение (ввод пути назначения)
// ============================================================
class OperationDialog : public QDialog {
    Q_OBJECT
public:
    enum class Mode { CreateFile, CreateDir, Rename, MoveCopy };

    explicit OperationDialog(Mode mode, const QString& currentName = QString(),
                             QWidget* parent = nullptr);

    QString name() const;
    bool isCopy() const;  // для MoveCopy: true = copy, false = move

private:
    QLineEdit* m_nameEdit   = nullptr;
    QComboBox* m_opCombo    = nullptr;
    Mode       m_mode;
};
