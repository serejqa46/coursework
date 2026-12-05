#include "MainWindow.h"
#include "ui_MainWindow.h"

#include "Exception.h"
#include "StudentView.h"
#include "Teacher.h"
#include "TeacherView.h"

#include <QInputDialog>
#include <QLineEdit>
#include <QMessageBox>

namespace {
    // базовый пароль
    constexpr const char* TEACHER_PASSWORD = "admin";
}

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

    studentTabIndex = ui->modeTabWidget->addTab(studentView, "Режим студента");
    teacherTabIndex = ui->modeTabWidget->addTab(teacherView, "Режим преподавателя");

    connect(studentView, &StudentView::checkRequested,
            this, &MainWindow::handleCheckSolution);
    connect(teacherView, &TeacherView::tasksChanged,
            this, &MainWindow::handleTasksChanged);
    connect(ui->modeTabWidget, &QTabWidget::currentChanged,
            this, &MainWindow::handleTabChanged);
}

void MainWindow::reloadTasks() {
    try {
        tasks = fileManager.loadAllTasks();
        studentView->setTasks(tasks);
        teacherView->setTasks(tasks);
    } catch (const SystemException& ex) {
        QMessageBox::critical(this, "Ошибка загрузки задач", ex.what());
    }
}

void MainWindow::handleCheckSolution(int taskIndex, const QString& sourceCode) {
    if (taskIndex < 0 || taskIndex >= static_cast<int>(tasks.size())) {
        QMessageBox::warning(this, "Ошибка", "Выбрана некорректная задача.");
        return;
    }

    try {
        const TestResult result = testEngine.evaluate(
            tasks[static_cast<std::size_t>(taskIndex)],
            sourceCode.toStdString()
        );
        studentView->showTestResult(result);
    } catch (const SystemException& ex) {
        QMessageBox::critical(this, "Ошибка проверки", ex.what());
    }
}

void MainWindow::handleTasksChanged() {
    reloadTasks();
}

bool MainWindow::ensureTeacherAuthenticated() {
    if (teacherAuthenticated) {
        return true;
    }

    bool ok = false;
    const QString entered = QInputDialog::getText(
        this,
        "Вход в режим преподавателя",
        "Введите пароль преподавателя:",
        QLineEdit::Password,
        "",
        &ok
    );

    if (!ok) {
        return false;
    }

    Teacher guard(0, "teacher", TEACHER_PASSWORD, "CS");
    if (!guard.verifyPassword(entered.toStdString())) {
        QMessageBox::warning(this, "Доступ запрещён", "Неверный пароль преподавателя.");
        return false;
    }

    teacherAuthenticated = true;
    return true;
}

void MainWindow::handleTabChanged(int index) {
    if (index == teacherTabIndex && !teacherAuthenticated) {
        if (!ensureTeacherAuthenticated()) {
            ui->modeTabWidget->blockSignals(true);
            ui->modeTabWidget->setCurrentIndex(studentTabIndex);
            ui->modeTabWidget->blockSignals(false);
        }
    }
}