#include "Task.h"
#include "Exception.h"
#include <iostream>
#include <string>
#include <utility>

Task::Task()
    : title("Untitled Task"), timeLimit(1000), testCount(0), difficulty(1), points(10),
      tests(nullptr), statement(""), examples(""), codeTemplate("") {}

Task::Task(std::string title, int difficulty, int points, int timeLimit, int testCount,
           std::string statement, std::string examples, std::string codeTemplate)
    : title(std::move(title)), timeLimit(timeLimit), testCount(testCount),
      difficulty(difficulty), points(points), tests(nullptr),
      statement(std::move(statement)), examples(std::move(examples)),
      codeTemplate(std::move(codeTemplate)) {
    if (testCount < 0) {
        throw SystemException::invalidTestCount(testCount);
    }

    if (testCount > 0) {
        tests = new TestCase[testCount];
    } else {
        tests = nullptr;
    }
}

Task::Task(const Task& other)
    : title(other.title), timeLimit(other.timeLimit), testCount(other.testCount),
      difficulty(other.difficulty), points(other.points), tests(nullptr),
      statement(other.statement), examples(other.examples), codeTemplate(other.codeTemplate) {
    if (testCount > 0) {
        tests = new TestCase[testCount];
        for (int i = 0; i < testCount; ++i) {
            tests[i] = other.tests[i];
        }
    } else {
        tests = nullptr;
    }
}

Task::~Task() {
    delete[] tests;
}

void Task::setTest(int index, const std::string& input, const std::string& expectedOutput) {
    if (index < 0 || index >= testCount) {
        throw SystemException::outOfRange(index, testCount);
    }
    if (tests != nullptr) {
        tests[index].input = input;
        tests[index].expectedOutput = expectedOutput;
    }
}

void Task::printInfo() const {
    std::cout << "Task: " << title << " | TL: " << timeLimit << "ms" << '\n';
    std::cout << "Tests count: " << testCount << '\n';
    for (int i = 0; i < testCount; ++i) {
        std::cout << "  Test #" << i + 1
                  << " | IN: " << tests[i].input
                  << " | OUT: " << tests[i].expectedOutput << '\n';
    }
}

Task& Task::operator=(const Task& other) {
    if (this == &other) {
        return *this;
    }

    TestCase* newTests = nullptr;
    if (other.testCount > 0) {
        newTests = new TestCase[other.testCount];
        for (int i = 0; i < other.testCount; ++i) {
            newTests[i] = other.tests[i];
        }
    }

    delete[] tests;
    title = other.title;
    timeLimit = other.timeLimit;
    testCount = other.testCount;
    difficulty = other.difficulty;
    points = other.points;
    tests = newTests;
    statement = other.statement;
    examples = other.examples;
    codeTemplate = other.codeTemplate;

    return *this;
}

TestCase& Task::operator[](int index) {
    if (index < 0 || index >= testCount) {
        throw SystemException::outOfRange(index, testCount);
    }
    return tests[index];
}

const TestCase& Task::operator[](int index) const {
    if (index < 0 || index >= testCount) {
        throw SystemException::outOfRange(index, testCount);
    }
    return tests[index];
}

std::ostream& operator<<(std::ostream& os, const Task& task) {
    os << "== Задача: " << task.title << " ===" << '\n';
    os << "=== Ограничение по времени: " << task.timeLimit << " ms" << '\n';
    os << "=== Количество тестов: " << task.testCount << " tests" << '\n';

    if (task.testCount > 0 && task.tests != nullptr) {
        os << "Тесты:" << '\n';
        for (int i = 0; i < task.testCount; ++i) {
            os << "  Тест #" << i + 1
               << " [IN: " << task.tests[i].input
               << " | OUT: " << task.tests[i].expectedOutput << "]" << '\n';
        }
    } else {
        os << "Тесты отсутствуют" << '\n';
    }
    return os;
}

bool Task::operator==(const Task& other) const {
    if (title != other.title || timeLimit != other.timeLimit || testCount != other.testCount ||
        difficulty != other.difficulty || points != other.points || statement != other.statement ||
        examples != other.examples || codeTemplate != other.codeTemplate) {
        return false;
    }
    for (int i = 0; i < testCount; ++i) {
        if (tests[i] != other.tests[i]) {
            return false;
        }
    }
    return true;
}

bool Task::operator!=(const Task& other) const {
    return !(*this == other);
}

int Task::getTestCount() const { return testCount; }

std::istream& operator>>(std::istream& is, Task& otherTask) {
    std::string title;
    if (is.peek() == '\n') {
        is.get();
    }
    if (!std::getline(is, title)) {
        return is;
    }

    int timeLimit = 0;
    int testCount = 0;
    int points = 0;
    int difficulty = 0;

    if (!(is >> timeLimit >> testCount >> points >> difficulty)) {
        return is;
    }
    if (testCount < 0) {
        is.setstate(std::ios::failbit);
        return is;
    }

    TestCase* newTests = nullptr;
    if (testCount > 0) {
        newTests = new TestCase[testCount];
        for (int i = 0; i < testCount; ++i) {
            if (!(is >> newTests[i].input >> newTests[i].expectedOutput)) {
                delete[] newTests;
                is.setstate(std::ios::failbit);
                return is;
            }
        }
    }

    delete[] otherTask.tests;
    otherTask.title = std::move(title);
    otherTask.timeLimit = timeLimit;
    otherTask.testCount = testCount;
    otherTask.points = points;
    otherTask.difficulty = difficulty;
    otherTask.tests = newTests;

    return is;
}

bool Task::operator<(const Task& otherTask) const {
    return this->difficulty < otherTask.difficulty;
}