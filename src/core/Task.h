#ifndef TASK_H
#define TASK_H

#include <iostream>
#include <string>

struct TestCase {
    std::string input;
    std::string expectedOutput;

    bool operator==(const TestCase& other) const {
        return input == other.input && expectedOutput == other.expectedOutput;
    }

    bool operator!=(const TestCase& other) const {
        return !(*this == other);
    }
};

class Task {
private:
    std::string title;
    int timeLimit;
    int testCount;
    int difficulty;
    int points;
    TestCase* tests;
    std::string statement;
    std::string examples;
    std::string codeTemplate;

public:
    Task();
    Task(std::string title, int difficulty, int points, int timeLimit, int testCount,
         std::string statement = "", std::string examples = "", std::string codeTemplate = "");
    Task(const Task& other);
    ~Task();

    void setTest(int index, const std::string& input, const std::string& expectedOutput);
    void printInfo() const;

    Task& operator=(const Task& other);
    TestCase& operator[](int index);
    const TestCase& operator[](int index) const;
    friend std::ostream& operator<<(std::ostream& os, const Task& task);
    friend std::istream& operator>>(std::istream& is, Task& otherTask);
    bool operator<(const Task& other) const;
    bool operator==(const Task& other) const;
    bool operator!=(const Task& other) const;

    const std::string& getTitle() const { return title; }
    int getTimeLimit() const { return timeLimit; }
    int getTestCount() const;

    int getDifficulty() const { return difficulty; }
    int getPoints() const { return points; }
    const std::string& getStatement() const { return statement; }
    const std::string& getExamples() const { return examples; }
    const std::string& getCodeTemplate() const { return codeTemplate; }

    void setTitle(const std::string& newTitle) { title = newTitle; }
    void setTimeLimit(int newTimeLimit) { timeLimit = newTimeLimit; }
    void setDifficulty(int newDifficulty) { difficulty = newDifficulty; }
    void setPoints(int newPoints) { points = newPoints; }
    void setStatement(const std::string& newStatement) { statement = newStatement; }
    void setExamples(const std::string& newExamples) { examples = newExamples; }
    void setCodeTemplate(const std::string& newCodeTemplate) { codeTemplate = newCodeTemplate; }
};

#endif