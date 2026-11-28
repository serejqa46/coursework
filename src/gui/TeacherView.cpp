#include "TeacherView.h"

TeacherView::TeacherView(FileManager* fileManager, QWidget* parent)
    : QWidget(parent)
    , fileManager(fileManager) {}

void TeacherView::setTasks(const std::vector<Task>& tasks) {
    (void)tasks;
}