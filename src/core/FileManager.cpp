#include "FileManager.h"
#include "Exception.h"
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace fs = std::filesystem;

namespace {
    constexpr char PACKAGE_SIGNATURE[8] = {'O', 'L', 'Y', 'M', 'P', 'T', 'K', '1'};
    constexpr std::uint32_t MAX_FIELD_BYTES = 10000000u;

    void writeTextFile(const fs::path& filePath, const std::string& content) {
        std::ofstream out(filePath, std::ios::binary);
        if (!out.is_open()) {
            throw SystemException::fileOpenError(filePath.string(), true);
        }
        if (!content.empty()) {
            out.write(content.data(), static_cast<std::streamsize>(content.size()));
        }
        if (!out.good()) {
            throw SystemException("Ошибка при записи файла '" + filePath.string() + "'",
                                  SystemException::FileWriteErr);
        }
    }

    std::string readTextFileIfExists(const fs::path& filePath) {
        if (!fs::exists(filePath)) {
            return "";
        }
        std::ifstream in(filePath, std::ios::binary);
        if (!in.is_open()) {
            throw SystemException::fileOpenError(filePath.string(), false);
        }
        std::ostringstream buffer;
        buffer << in.rdbuf();
        if (in.bad()) {
            throw SystemException(
                "Ошибка при чтении файла '" + filePath.string() + "'",
                SystemException::FileReadErr
            );
        }
        return buffer.str();
    }

    std::string readRequiredTextFile(const fs::path& filePath, const std::string& label) {
        if (!fs::exists(filePath)) {
            throw SystemException::corruptedPackage(
                "Отсутствует " + label + ": " + filePath.string()
            );
        }
        std::ifstream in(filePath, std::ios::binary);
        if (!in.is_open()) {
            throw SystemException::fileOpenError(filePath.string(), false);
        }
        std::ostringstream buffer;
        buffer << in.rdbuf();
        if (in.bad()) {
            throw SystemException(
                "Ошибка при чтении файла '" + filePath.string() + "'",
                SystemException::FileReadErr
            );
        }
        return buffer.str();
    }

    void writeLengthPrefixedString(std::ofstream& out,
                                   const std::string& str,
                                   const std::string& fileLabel,
                                   const std::string& packagePath) {
        if (str.size() > MAX_FIELD_BYTES) {
            throw SystemException::corruptedPackage(
                "Превышен максимальный размер поля '" + fileLabel + "' в '" + packagePath + "'"
            );
        }
        const auto len = static_cast<std::uint32_t>(str.size());
        out.write(reinterpret_cast<const char*>(&len), sizeof(len));
        if (len > 0) {
            out.write(str.data(), static_cast<std::streamsize>(len));
        }
        if (!out.good()) {
            throw SystemException(
                "Ошибка при записи поля (" + fileLabel + ") в пакет '" + packagePath + "'",
                SystemException::FileWriteErr
            );
        }
    }

    std::string readLengthPrefixedString(std::ifstream& in,
                                         const std::string& fieldName,
                                         const std::string& pathStr) {
        std::uint32_t len = 0;
        in.read(reinterpret_cast<char*>(&len), sizeof(len));
        if (!in.good() || len > MAX_FIELD_BYTES) {
            throw SystemException::corruptedPackage(
                "Неверная длина поля '" + fieldName + "' в " + pathStr
            );
        }
        std::string result(len, '\0');
        if (len > 0) {
            in.read(&result[0], static_cast<std::streamsize>(len));
            if (in.gcount() != static_cast<std::streamsize>(len)) {
                throw SystemException::corruptedPackage(
                    "Конец файла при чтении поля '" + fieldName + "' в " + pathStr
                );
            }
        }
        return result;
    }
} // namespace

FileManager::FileManager(const std::string& tasksDir, const std::string& exportsDir)
    : tasksDir(tasksDir), exportsDir(exportsDir) {}

void FileManager::saveTask(const Task& task) const {
    if (task.getTestCount() < 0) {
        throw SystemException::invalidTestCount(task.getTestCount());
    }

    std::error_code ec;
    fs::create_directories(tasksDir, ec);
    if (ec) {
        throw SystemException("Ошибка при создании директории задач '" + tasksDir.string() + "': " + ec.message(),
                              SystemException::DirectoryCreateErr);
    }

    // 6-значный номер папки
    int nextId = 1;
    while (nextId < 1000000) {
        std::ostringstream nameStream;
        nameStream << std::setw(6) << std::setfill('0') << nextId;
        fs::path candidate = tasksDir / nameStream.str();
        if (!fs::exists(candidate)) {
            break;
        }
        ++nextId;
    }

    std::ostringstream folderName;
    folderName << std::setw(6) << std::setfill('0') << nextId;
    fs::path taskFolder = tasksDir / folderName.str();

    fs::create_directories(taskFolder, ec);
    if (ec) {
        throw SystemException(
            "Ошибка при создании директории задачи '" + taskFolder.string() + "': " + ec.message(),
            SystemException::DirectoryCreateErr
        );
    }

    // meta
    fs::path metaPath = taskFolder / "meta.txt";
    std::ofstream metaOut(metaPath);
    if (!metaOut.is_open()) {
        throw SystemException::fileOpenError(metaPath.string(), true);
    }

    metaOut << task.getTitle() << '\n';
    metaOut << task.getDifficulty() << ' '
            << task.getPoints() << ' '
            << task.getTimeLimit() << ' '
            << task.getTestCount() << '\n';

    if (!metaOut.good()) {
        throw SystemException("Ошибка при записи метаданных в '" + metaPath.string() + "'",
                              SystemException::FileWriteErr);
    }

    writeTextFile(taskFolder / "statement.txt", task.getStatement());
    writeTextFile(taskFolder / "examples.txt", task.getExamples());
    writeTextFile(taskFolder / "template.txt", task.getCodeTemplate());

    // каждый тест в отдельный файл
    for (int i = 0; i < task.getTestCount(); ++i) {
        const TestCase& tc = task[i];
        fs::path inPath = taskFolder / ("input_" + std::to_string(i) + ".txt");
        fs::path outPath = taskFolder / ("output_" + std::to_string(i) + ".txt");
        writeTextFile(inPath, tc.input);
        writeTextFile(outPath, tc.expectedOutput);
    }
}

std::vector<Task> FileManager::loadAllTasks() const {
    std::vector<Task> tasks;

    if (!fs::exists(tasksDir) || !fs::is_directory(tasksDir)) {
        return tasks;
    }

    std::vector<fs::path> taskDirs;
    for (const auto& entry : fs::directory_iterator(tasksDir)) {
        if (!entry.is_directory()) {
            continue;
        }
        fs::path metaPath = entry.path() / "meta.txt";
        if (fs::exists(metaPath)) {
            taskDirs.push_back(entry.path());
        }
    }

    std::sort(taskDirs.begin(), taskDirs.end(), [](const fs::path& a, const fs::path& b) {
        return a.filename().string() < b.filename().string();
    });

    for (const auto& taskFolder : taskDirs) {
        fs::path metaPath = taskFolder / "meta.txt";

        std::ifstream metaIn(metaPath);
        if (!metaIn.is_open()) {
            throw SystemException::fileOpenError(metaPath.string(), false);
        }

        std::string title;
        if (!std::getline(metaIn, title)) {
            throw SystemException::corruptedPackage("Отсутствует название задачи в " + metaPath.string());
        }

        int difficulty = 0;
        int points = 0;
        int timeLimit = 0;
        int testCount = 0;

        if (!(metaIn >> difficulty >> points >> timeLimit >> testCount)) {
            throw SystemException::corruptedPackage("Неверные параметры задачи в " + metaPath.string());
        }

        if (testCount < 0) {
            throw SystemException::invalidTestCount(testCount);
        }

        std::string statement = readTextFileIfExists(taskFolder / "statement.txt");
        std::string examples = readTextFileIfExists(taskFolder / "examples.txt");
        std::string codeTemplate = readTextFileIfExists(taskFolder / "template.txt");

        Task loadedTask(title, difficulty, points, timeLimit, testCount, statement, examples, codeTemplate);

        for (int i = 0; i < testCount; ++i) {
            fs::path inPath = taskFolder / ("input_" + std::to_string(i) + ".txt");
            fs::path outPath = taskFolder / ("output_" + std::to_string(i) + ".txt");
            std::string inputData = readRequiredTextFile(inPath, "входного файла теста #" + std::to_string(i));
            std::string expectedOut = readRequiredTextFile(outPath, "файла эталонного ответа теста #" + std::to_string(i));
            loadedTask.setTest(i, inputData, expectedOut);
        }

        tasks.push_back(loadedTask);
    }

    return tasks;
}

void FileManager::exportTask(const Task& task, const std::string& packageName) const {
    if (task.getTestCount() < 0) {
        throw SystemException::invalidTestCount(task.getTestCount());
    }

    std::error_code ec;
    fs::create_directories(exportsDir, ec);
    if (ec) {
        throw SystemException("Ошибка при создании директории экспорта '" + exportsDir.string() + "': " + ec.message(),
                              SystemException::DirectoryCreateErr);
    }

    fs::path packagePath = exportsDir / packageName;
    const std::string pathStr = packagePath.string();
    std::ofstream out(packagePath, std::ios::binary);
    if (!out.is_open()) {
        throw SystemException::fileOpenError(pathStr, true);
    }

    // 1. сигнатура
    out.write(PACKAGE_SIGNATURE, sizeof(PACKAGE_SIGNATURE));
    if (!out.good()) {
        throw SystemException(
            "Ошибка при записи заголовка пакета '" + pathStr + "'",
            SystemException::FileWriteErr
        );
    }

    // 2. текстовые поля задачи
    writeLengthPrefixedString(out, task.getTitle(), "title", pathStr);
    writeLengthPrefixedString(out, task.getStatement(), "statement", pathStr);
    writeLengthPrefixedString(out, task.getExamples(), "examples", pathStr);
    writeLengthPrefixedString(out, task.getCodeTemplate(), "codeTemplate", pathStr);

    // 3. числовые параметры
    int difficulty = task.getDifficulty();
    int points = task.getPoints();
    int timeLimit = task.getTimeLimit();
    int testCount = task.getTestCount();

    out.write(reinterpret_cast<const char*>(&difficulty), sizeof(difficulty));
    out.write(reinterpret_cast<const char*>(&points), sizeof(points));
    out.write(reinterpret_cast<const char*>(&timeLimit), sizeof(timeLimit));
    out.write(reinterpret_cast<const char*>(&testCount), sizeof(testCount));

    if (!out.good()) {
        throw SystemException(
            "Ошибка при записи параметров задачи в пакет '" + pathStr + "'",
            SystemException::FileWriteErr
        );
    }

    // 4. тесты
    for (int i = 0; i < testCount; ++i) {
        const TestCase& tc = task[i];
        writeLengthPrefixedString(out, tc.input, "test_input_" + std::to_string(i), pathStr);
        writeLengthPrefixedString(out, tc.expectedOutput, "test_expected_" + std::to_string(i), pathStr);
    }
}

Task FileManager::importTask(const std::string& packagePath) const {
    fs::path inputPath(packagePath);
    const std::string pathStr = inputPath.string();
    std::ifstream in(inputPath, std::ios::binary);
    if (!in.is_open()) {
        throw SystemException::fileOpenError(pathStr, false);
    }

    // сигнатура
    char sig[sizeof(PACKAGE_SIGNATURE)] = {};
    in.read(sig, sizeof(sig));
    if (in.gcount() != static_cast<std::streamsize>(sizeof(sig)) ||
        std::memcmp(sig, PACKAGE_SIGNATURE, sizeof(PACKAGE_SIGNATURE)) != 0) {
        throw SystemException("Неверная сигнатура пакета в '" + pathStr + "'",
                              SystemException::InvalidPackageSig);
    }

    std::string title = readLengthPrefixedString(in, "title", pathStr);
    std::string statement = readLengthPrefixedString(in, "statement", pathStr);
    std::string examples = readLengthPrefixedString(in, "examples", pathStr);
    std::string codeTemplate = readLengthPrefixedString(in, "codeTemplate", pathStr);

    int difficulty = 0;
    int points = 0;
    int timeLimit = 0;
    int testCount = 0;

    in.read(reinterpret_cast<char*>(&difficulty), sizeof(difficulty));
    in.read(reinterpret_cast<char*>(&points), sizeof(points));
    in.read(reinterpret_cast<char*>(&timeLimit), sizeof(timeLimit));
    in.read(reinterpret_cast<char*>(&testCount), sizeof(testCount));

    if (in.fail() || in.bad()) {
        throw SystemException::corruptedPackage("Ошибка при чтении параметров задачи в '" + pathStr + "'");
    }

    if (testCount < 0) {
        throw SystemException::invalidTestCount(testCount);
    }

    Task importedTask(title, difficulty, points, timeLimit, testCount, statement, examples, codeTemplate);

    for (int i = 0; i < testCount; ++i) {
        std::string inData = readLengthPrefixedString(in, "test_input_" + std::to_string(i), pathStr);
        std::string outData = readLengthPrefixedString(in, "test_expected_" + std::to_string(i), pathStr);
        importedTask.setTest(i, inData, outData);
    }

    return importedTask;
}

Task FileManager::importAndSaveTask(const std::string& packagePath) const {
    Task imported = importTask(packagePath);
    saveTask(imported);
    return imported;
}