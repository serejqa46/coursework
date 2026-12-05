#ifndef TEACHERVIEW_H
#define TEACHERVIEW_H

#include "FileManager.h"
#include "Task.h"

#include <QWidget>
#include <vector>

class QLineEdit;
class QListWidget;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;
class QTableWidget;

class TeacherView : public QWidget {
    Q_OBJECT

public:
    explicit TeacherView(FileManager* fileManager, QWidget* parent = nullptr);

    void setTasks(const std::vector<Task>& tasks);

    signals:
    void tasksChanged();

private slots:
    void onAddTestRow();
    void onRemoveTestRow();
    void onSaveTaskClicked();
    void onExportTaskClicked();
    void onImportTaskClicked();

private:
    void setupUi();
    void clearTaskForm();

    FileManager* fileManager = nullptr;
    std::vector<Task> currentTasks;

    // Левая панель (существующие задачи, экспорт и импорт)
    QListWidget* taskListWidget = nullptr;
    QPushButton* exportButton = nullptr;
    QPushButton* importButton = nullptr;

    // Правая панель (создание новой задачи)
    QLineEdit* titleEdit = nullptr;
    QSpinBox* difficultySpin = nullptr;
    QSpinBox* pointsSpin = nullptr;
    QSpinBox* timeLimitSpin = nullptr;

    QPlainTextEdit* statementEdit = nullptr;
    QPlainTextEdit* examplesEdit = nullptr;
    QPlainTextEdit* templateEdit = nullptr;

    QTableWidget* testsTable = nullptr;
    QPushButton* addTestButton = nullptr;
    QPushButton* removeTestButton = nullptr;
    QPushButton* saveTaskButton = nullptr;
};

#endif