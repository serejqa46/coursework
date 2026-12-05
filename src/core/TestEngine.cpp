#include "TestEngine.h"
#include "Exception.h"
#include <cctype>
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace fs = std::filesystem;

namespace {
    std::string trimTrailingNewlines(std::string text) {
        while (!text.empty() && text.back() == '\n') {
            text.pop_back();
        }
        return text;
    }
} // namespace

TestEngine::TestEngine(std::string compilerCmd)
    : compilerCmd(std::move(compilerCmd)) {}

std::string TestEngine::readFileContent(const std::string& filePath) {
    std::ifstream in(filePath, std::ios::binary);
    if (!in.is_open()) {
        return "";
    }
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

void TestEngine::writeFileContent(const std::string& filePath, const std::string& content) {
    std::ofstream out(filePath, std::ios::binary);
    if (!out.is_open()) {
        throw SystemException::fileOpenError(filePath, true);
    }
    out.write(content.data(), static_cast<std::streamsize>(content.size()));
    if (!out.good()) {
        throw SystemException("Ошибка записи временного файла '" + filePath + "'",
                              SystemException::FileWriteErr);
    }
}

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
    const std::string normalizedLines = normalizeLineEndings(text);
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
    const std::string normActual = trimTrailingNewlines(normalizeLineEndings(actual));
    const std::string normExpected = trimTrailingNewlines(normalizeLineEndings(expected));

    if (normActual == normExpected) {
        return Verdict::OK;
    }
    if (normalizeWhitespace(actual) == normalizeWhitespace(expected)) {
        return Verdict::PE;
    }
    return Verdict::WA;
}

std::string TestEngine::runOnInput(const std::string& executablePath,
                                 const std::string& input,
                                 int timeLimitMs,
                                 bool& tleOut,
                                 int& exitCodeOut) const {
    tleOut = false;
    exitCodeOut = 0;

    const fs::path tempDir = fs::temp_directory_path() / "olymp_judge_run";
    std::error_code ec;
    fs::create_directories(tempDir, ec);

    const fs::path inFile = tempDir / "input.txt";
    const fs::path outFile = tempDir / "output.txt";

    fs::remove(outFile, ec);
    writeFileContent(inFile.string(), input);

    const std::string runCmd = "\"" + executablePath + "\" < \"" + inFile.string() +
                             "\" > \"" + outFile.string() + "\"";

    const auto startTime = std::chrono::steady_clock::now();
    const int exitCode = std::system(runCmd.c_str());
    const auto endTime = std::chrono::steady_clock::now();

    exitCodeOut = exitCode;

    const auto elapsedMs = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime).count();
    if (timeLimitMs > 0 && elapsedMs > timeLimitMs) {
        tleOut = true;
        return "";
    }

    return readFileContent(outFile.string());
}

TestResult TestEngine::evaluate(const Task& task, const std::string& sourceCode) const {
    const int testCount = task.getTestCount();
    if (testCount < 0) {
        throw SystemException::invalidTestCount(testCount);
    }

    TestResult result;
    result.totalTests = testCount;

    if (testCount == 0) {
        result.verdict = Verdict::OK;
        result.earnedPoints = task.getPoints();
        result.message = "Тесты отсутствуют — задача засчитана";
        return result;
    }

    const fs::path workDir = fs::temp_directory_path() / "olymp_judge_build";
    std::error_code ec;
    fs::create_directories(workDir, ec);

    const fs::path srcFile = workDir / "solution.cpp";
#ifdef _WIN32
    const fs::path exeFile = workDir / "solution.exe";
#else
    const fs::path exeFile = workDir / "solution.out";
#endif
    const fs::path compileLog = workDir / "compile_err.txt";

    fs::remove(exeFile, ec);
    fs::remove(compileLog, ec);
    writeFileContent(srcFile.string(), sourceCode);

    const std::string compileCmd = compilerCmd + " -O2 -std=c++17 \"" + srcFile.string() +
                                   "\" -o \"" + exeFile.string() + "\" 2> \"" + compileLog.string() + "\"";
    const int compileStatus = std::system(compileCmd.c_str());

    if (compileStatus != 0 || !fs::exists(exeFile)) {
        result.verdict = Verdict::WA;
        result.compilerError = true;
        result.actualOutput = readFileContent(compileLog.string());
        result.message = "Ошибка компиляции решения";
        return result;
    }

    bool hasPE = false;
    int firstPEIndex = 0;
    std::string firstPEActual;
    std::string firstPEExpected;

    for (int i = 0; i < testCount; ++i) {
        const TestCase& tc = task[i];
        bool tle = false;
        int exitCode = 0;
        const std::string actual = runOnInput(exeFile.string(), tc.input, task.getTimeLimit(), tle, exitCode);

        if (tle) {
            result.verdict = Verdict::WA;
            result.timeLimitExceeded = true;
            result.failedTestNumber = i + 1;
            result.actualOutput = actual;
            result.expectedOutput = tc.expectedOutput;
            result.earnedPoints = 0;
            result.message = "Превышен лимит времени на тесте #" + std::to_string(i + 1);
            return result;
        }

        if (exitCode != 0) {
            result.verdict = Verdict::WA;
            result.failedTestNumber = i + 1;
            result.actualOutput = actual;
            result.expectedOutput = tc.expectedOutput;
            result.earnedPoints = 0;
            result.message = "Ошибка выполнения (код " + std::to_string(exitCode) +
                             ") на тесте #" + std::to_string(i + 1);
            return result;
        }

        const Verdict v = compareOutputs(actual, tc.expectedOutput);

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