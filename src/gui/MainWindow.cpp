#include "MainWindow.h"
#include "ui_MainWindow.h"

#include "Exception.h"
#include "StudentView.h"
#include "TeacherView.h"

#include <QMessageBox>

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow) {
    ui->setupUi(this);
    setupViews();
    reloadTasks();
}

MainWindow::~MainWindow() {
    delete ui;
}

void MainWindow::setupViews() {
    studentView = new StudentView(this);
    teacherView = new TeacherView(&fileManager, this);

    ui->modeTabWidget->addTab(studentView, "Режим студента");
    ui->modeTabWidget->addTab(teacherView, "Режим преподавателя");

    connect(studentView, &StudentView::checkRequested,
            this, &MainWindow::handleCheckSolution);
    connect(teacherView, &TeacherView::tasksChanged,
            this, &MainWindow::handleTasksChanged);
}

void MainWindow::reloadTasks() {
    try {
        tasks = fileManager.loadAllTasks();
        if (studentView != nullptr) {
            studentView->setTasks(tasks);
        }
        if (teacherView != nullptr) {
            teacherView->setTasks(tasks);
        }
    } catch (const SystemException& ex) {
        QMessageBox::critical(this, "Ошибка загрузки задач", ex.what());
    }
}

void MainWindow::handleCheckSolution(int taskIndex, const QString& sourceCode) {
    if (taskIndex < 0 || taskIndex >= static_cast<int>(tasks.size())) {
        QMessageBox::information(this, "Проверка решения", "Выберите задачу в списке.");
        return;
    }

    try {
        TestResult result = testEngine.evaluate(
            tasks[static_cast<std::size_t>(taskIndex)],
            sourceCode.toStdString()
        );
        if (studentView != nullptr) {
            studentView->showTestResult(result);
        }
    } catch (const SystemException& ex) {
        QMessageBox::critical(this, "Ошибка движка проверки", ex.what());
    }
}

void MainWindow::handleTasksChanged() {
    reloadTasks();
}