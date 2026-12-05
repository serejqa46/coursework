#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "FileManager.h"
#include "Task.h"
#include "TestEngine.h"

#include <QMainWindow>
#include <QString>
#include <vector>

class StudentView;
class TeacherView;

QT_BEGIN_NAMESPACE
namespace Ui {
    class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

public slots:
    void reloadTasks();

private slots:
    void handleCheckSolution(int taskIndex, const QString& sourceCode);
    void handleTasksChanged();
    void handleTabChanged(int index);

private:
    void setupViews();
    bool ensureTeacherAuthenticated();

    Ui::MainWindow* ui = nullptr;
    StudentView* studentView = nullptr;
    TeacherView* teacherView = nullptr;

    int studentTabIndex = 0;
    int teacherTabIndex = 1;
    bool teacherAuthenticated = false;

    FileManager fileManager;
    TestEngine testEngine;
    std::vector<Task> tasks;
};

#endif