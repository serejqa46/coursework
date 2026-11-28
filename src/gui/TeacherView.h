#ifndef TEACHERVIEW_H
#define TEACHERVIEW_H

#include "FileManager.h"
#include "Task.h"

#include <QWidget>
#include <vector>

class TeacherView : public QWidget {
    Q_OBJECT

public:
    explicit TeacherView(FileManager* fileManager, QWidget* parent = nullptr);

    void setTasks(const std::vector<Task>& tasks);

    signals:
        void tasksChanged();

private:
    FileManager* fileManager = nullptr;
};

#endif