#include "StudentView.h"

StudentView::StudentView(QWidget* parent)
    : QWidget(parent) {}

void StudentView::setTasks(const std::vector<Task>& tasks) {
    (void)tasks;
}

void StudentView::showTestResult(const TestResult& result) {
    (void)result;
}