#ifndef STUDENTVIEW_H
#define STUDENTVIEW_H

#include "Task.h"
#include "TestEngine.h"

#include <QString>
#include <QWidget>
#include <vector>

class StudentView : public QWidget {
    Q_OBJECT

public:
    explicit StudentView(QWidget* parent = nullptr);

    void setTasks(const std::vector<Task>& tasks);
    void showTestResult(const TestResult& result);

    signals:
        void checkRequested(int taskIndex, const QString& sourceCode);
};

#endif