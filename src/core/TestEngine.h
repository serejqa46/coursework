#ifndef TEST_ENGINE_H
#define TEST_ENGINE_H

#include "Task.h"
#include <string>

enum class Verdict {
    OK,
    WA,
    PE
};

struct TestResult {
    Verdict verdict = Verdict::WA;
    int failedTestNumber = 0;
    int passedTests = 0;
    int totalTests = 0;
    int earnedPoints = 0;
    std::string actualOutput;
    std::string expectedOutput;
    std::string message;
    bool timeLimitExceeded = false;
    bool compilerError = false;
};

class TestEngine {
private:
    std::string compilerCmd;

    static std::string readFileContent(const std::string& filePath);
    static void writeFileContent(const std::string& filePath, const std::string& content);

public:
    explicit TestEngine(std::string compilerCmd = "g++");
    virtual ~TestEngine() = default;

    static std::string normalizeLineEndings(const std::string& text);
    static std::string normalizeWhitespace(const std::string& text);
    static Verdict compareOutputs(const std::string& actual, const std::string& expected);

    TestResult evaluate(const Task& task, const std::string& sourceCode) const;

protected:
    virtual std::string runOnInput(const std::string& executablePath,
                                 const std::string& input,
                                 int timeLimitMs,
                                 bool& tleOut,
                                 int& exitCodeOut) const;
};

std::string verdictToString(Verdict verdict);

#endif