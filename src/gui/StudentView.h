#ifndef STUDENTVIEW_H
#define STUDENTVIEW_H

#include "Task.h"
#include "TestEngine.h"

#include <QString>
#include <QWidget>
#include <vector>

class QLabel;
class QListWidget;
class QPlainTextEdit;
class QPushButton;
class QTextBrowser;

class StudentView : public QWidget {
    Q_OBJECT

public:
    explicit StudentView(QWidget* parent = nullptr);

    void setTasks(const std::vector<Task>& tasks);
    void showTestResult(const TestResult& result);

    signals:
        void checkRequested(int taskIndex, const QString& sourceCode);

private slots:
    void onTaskSelected(int currentRow);
    void onCheckClicked();

private:
    void setupUi();
    void clearTaskDetails();
    void clearResultView();

    std::vector<Task> currentTasks;
    int currentTaskIndex = -1;

    QListWidget* taskListWidget = nullptr;
    QLabel* taskTitleLabel = nullptr;
    QLabel* taskMetaLabel = nullptr;
    QTextBrowser* statementBrowser = nullptr;
    QPlainTextEdit* codeEditor = nullptr;
    QPushButton* checkButton = nullptr;
    QLabel* verdictLabel = nullptr;
    QTextBrowser* resultDetailsBrowser = nullptr;
};

#endif