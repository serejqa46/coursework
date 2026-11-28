#include "TestEngine.h"
#include "Exception.h"
#include <cctype>

std::string TestEngine::normalizeLineEndings(const std::string& text) {
    std::string result;
    result.reserve(text.size());
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (text[i] == '\r') {
            if (i + 1 < text.size() && text[i + 1] == '\n') {
                ++i;
            }
            result.push_back('\n');
        } else {
            result.push_back(text[i]);
        }
    }
    return result;
}

std::string TestEngine::normalizeWhitespace(const std::string& text) {
    std::string normalizedLines = normalizeLineEndings(text);
    std::string result;
    result.reserve(normalizedLines.size());

    bool inSpace = false;
    for (unsigned char ch : normalizedLines) {
        if (std::isspace(ch)) {
            if (!inSpace && !result.empty()) {
                result.push_back(' ');
                inSpace = true;
            }
        } else {
            result.push_back(static_cast<char>(ch));
            inSpace = false;
        }
    }

    if (!result.empty() && result.back() == ' ') {
        result.pop_back();
    }
    return result;
}

Verdict TestEngine::compareOutputs(const std::string& actual, const std::string& expected) {
    if (normalizeLineEndings(actual) == normalizeLineEndings(expected)) {
        return Verdict::OK;
    }
    if (normalizeWhitespace(actual) == normalizeWhitespace(expected)) {
        return Verdict::PE;
    }
    return Verdict::WA;
}

std::string TestEngine::runOnInput(const std::string& /*sourcCode*/, const std::string& input, int /*timeLimitMs*/) const {
    return input;
}

TestResult TestEngine::evaluate(const Task& task, const std::string& sourceCode) const {
    int testCount = task.getTestCount();
    if (testCount < 0) {
        throw SystemException::invalidTestCount(testCount);
    }

    TestResult result;
    result.totalTests = testCount;

    if (testCount == 0) {
        result.verdict = Verdict::OK;
        result.earnedPoints = task.getPoints();
        result.message = "Тесты отсутствуют - задача решена";
        return result;
    }

    bool hasPE = false;
    int firstPEIndex = 0;
    std::string firstPEActual;
    std::string firstPEExpected;

    for (int i = 0; i < testCount; ++i) {
        const TestCase& tc = task[i];
        std::string actual = runOnInput(sourceCode, tc.input, task.getTimeLimit());
        Verdict v = compareOutputs(actual, tc.expectedOutput);

        if (v == Verdict::OK) {
            ++result.passedTests;
        } else if (v == Verdict::WA) {
            result.verdict = Verdict::WA;
            result.failedTestNumber = i + 1;
            result.actualOutput = actual;
            result.expectedOutput = tc.expectedOutput;
            result.earnedPoints = 0;
            result.message = "Неверный ответ на тесте #" + std::to_string(i + 1);
            return result;
        } else if (v == Verdict::PE && !hasPE) {
            hasPE = true;
            firstPEIndex = i + 1;
            firstPEActual = actual;
            firstPEExpected = tc.expectedOutput;
        }
    }

    if (hasPE) {
        result.verdict = Verdict::PE;
        result.failedTestNumber = firstPEIndex;
        result.actualOutput = firstPEActual;
        result.expectedOutput = firstPEExpected;
        result.earnedPoints = 0;
        result.message = "Ошибка форматирования вывода на тесте #" + std::to_string(firstPEIndex);
        return result;
    }

    result.verdict = Verdict::OK;
    result.earnedPoints = task.getPoints();
    result.message = "Все тесты пройдены (" + std::to_string(result.passedTests) + "/" +
        std::to_string(result.totalTests) + ")";
    return result;
}

std::string verdictToString(Verdict verdict) {
    switch (verdict) {
        case Verdict::OK: return "OK";
        case Verdict::WA: return "WA";
        case Verdict::PE: return "PE";
    }
    return "WA";
}