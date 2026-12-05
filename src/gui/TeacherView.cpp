#include "TeacherView.h"
#include "Exception.h"

#include <QAbstractItemView>
#include <QFileDialog>
#include <QFileInfo>
#include <QFont>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QSplitter>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

TeacherView::TeacherView(FileManager* fileManager, QWidget* parent) :
    QWidget(parent), fileManager(fileManager) {
    setupUi(); clearTaskForm();
}

void TeacherView::setupUi() {
    auto* mainLayout = new QHBoxLayout(this);
    mainLayout->setContentsMargins(6, 6, 6, 6);

    auto* splitter = new QSplitter(Qt::Horizontal, this);

    //левая панель
    auto* leftPanel = new QWidget(splitter);
    auto* leftLayout = new QVBoxLayout(leftPanel);
    leftLayout->setContentsMargins(4, 4, 4, 4);

    auto* leftTitle = new QLabel("Каталог задач", leftPanel);
    QFont boldFont = leftTitle->font();
    boldFont.setBold(true);
    leftTitle->setFont(boldFont);

    taskListWidget = new QListWidget(leftPanel);
    exportButton = new QPushButton("Экспортировать задачу в пакет", leftPanel);
    importButton = new QPushButton("Загрузить задачу из файла", leftPanel);

    leftLayout->addWidget(leftTitle);
    leftLayout->addWidget(taskListWidget, 1);
    leftLayout->addWidget(exportButton);
    leftLayout->addWidget(importButton);

    //правая панель
    auto* rightPanel = new QWidget(splitter);
    auto* rightLayout = new QVBoxLayout(rightPanel);
    rightLayout->setContentsMargins(4, 4, 4, 4);

    auto* rightTitle = new QLabel("Создание новой задачи", rightPanel);
    QFont headerFont = rightTitle->font();
    headerFont.setPointSize(headerFont.pointSize() + 1);
    headerFont.setBold(true);
    rightTitle->setFont(headerFont);
    rightLayout->addWidget(rightTitle);

    //базовые параметры
    auto* formLayout = new QFormLayout();
    titleEdit = new QLineEdit(rightPanel);
    titleEdit->setPlaceholderText("Например: Сумма двух чисел");

    difficultySpin = new QSpinBox(rightPanel);
    difficultySpin->setRange(1, 10);
    difficultySpin->setValue(1);

    pointsSpin = new QSpinBox(rightPanel);
    pointsSpin->setRange(1, 1000);
    pointsSpin->setValue(10);

    timeLimitSpin = new QSpinBox(rightPanel);
    timeLimitSpin->setRange(100, 60000);
    timeLimitSpin->setSingleStep(100);
    timeLimitSpin->setSuffix(" мс");
    timeLimitSpin->setValue(1000);

    auto* numbersRow = new QHBoxLayout();
    numbersRow->addWidget(new QLabel("Сложность:", rightPanel));
    numbersRow->addWidget(difficultySpin);
    numbersRow->addSpacing(12);
    numbersRow->addWidget(new QLabel("Баллы:", rightPanel));
    numbersRow->addWidget(pointsSpin);
    numbersRow->addSpacing(12);
    numbersRow->addWidget(new QLabel("Лимит времени:", rightPanel));
    numbersRow->addWidget(timeLimitSpin);
    numbersRow->addStretch(1);

    formLayout->addRow("Название задачи:", titleEdit);
    formLayout->addRow("Параметры:", numbersRow);
    rightLayout->addLayout(formLayout);

    //текстовые поля
    QFont monoFont("Consolas");
    monoFont.setStyleHint(QFont::Monospace);
    monoFont.setPointSize(10);

    auto* textsRow = new QHBoxLayout();

    auto* statementCol = new QVBoxLayout();
    statementCol->addWidget(new QLabel("Условие задачи:", rightPanel));
    statementEdit = new QPlainTextEdit(rightPanel);
    statementEdit->setPlaceholderText("Введите текст условия и формат ввода/вывода...");
    statementCol->addWidget(statementEdit);

    auto* examplesCol = new QVBoxLayout();
    examplesCol->addWidget(new QLabel("Примеры (ввод / вывод):", rightPanel));
    examplesEdit = new QPlainTextEdit(rightPanel);
    examplesEdit->setFont(monoFont);
    examplesEdit->setPlaceholderText("Ввод:\n2 3\nВывод:\n5");
    examplesCol->addWidget(examplesEdit);

    auto* templateCol = new QVBoxLayout();
    templateCol->addWidget(new QLabel("Шаблон кода (необязательно):", rightPanel));
    templateEdit = new QPlainTextEdit(rightPanel);
    templateEdit->setFont(monoFont);
    templateCol->addWidget(templateEdit);

    textsRow->addLayout(statementCol, 2);
    textsRow->addLayout(examplesCol, 1);
    textsRow->addLayout(templateCol, 1);
    rightLayout->addLayout(textsRow, 1);

    //таблица тестов
    auto* testsHeaderRow = new QHBoxLayout();
    auto* testsLabel = new QLabel("Тестовые наборы (Входные данные / Эталонный ответ):", rightPanel);
    testsLabel->setFont(boldFont);
    addTestButton = new QPushButton("+ Добавить тест", rightPanel);
    removeTestButton = new QPushButton("- Удалить выбранный тест", rightPanel);

    testsHeaderRow->addWidget(testsLabel);
    testsHeaderRow->addStretch(1);
    testsHeaderRow->addWidget(addTestButton);
    testsHeaderRow->addWidget(removeTestButton);
    rightLayout->addLayout(testsHeaderRow);

    testsTable = new QTableWidget(0, 2, rightPanel);
    testsTable->setHorizontalHeaderLabels({"Входные данные (input)", "Эталонный ответ (output)"});
    testsTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    testsTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    testsTable->setSelectionMode(QAbstractItemView::SingleSelection);
    testsTable->setFont(monoFont);
    rightLayout->addWidget(testsTable, 1);

    // сохранение задачи
    saveTaskButton = new QPushButton("Сохранить задачу в каталог", rightPanel);
    saveTaskButton->setMinimumHeight(34);
    rightLayout->addWidget(saveTaskButton);

    splitter->addWidget(leftPanel);
    splitter->addWidget(rightPanel);
    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 3);

    mainLayout->addWidget(splitter);

    //
    connect(addTestButton, &QPushButton::clicked,
            this, &TeacherView::onAddTestRow);
    connect(removeTestButton, &QPushButton::clicked,
            this, &TeacherView::onRemoveTestRow);
    connect(saveTaskButton, &QPushButton::clicked,
            this, &TeacherView::onSaveTaskClicked);
    connect(exportButton, &QPushButton::clicked,
            this, &TeacherView::onExportTaskClicked);
    connect(importButton, &QPushButton::clicked,
            this, &TeacherView::onImportTaskClicked);
}

void TeacherView::setTasks(const std::vector<Task>& tasks) {
        currentTasks = tasks;
        taskListWidget->clear();

        for (std::size_t i = 0; i < currentTasks.size(); ++i) {
                const Task& t = currentTasks[i];
                const QString itemText = QString::fromStdString(t.getTitle()) +
                                         QString(" [Слож. %1 | %2 б. | %3 т.]")
                                             .arg(t.getDifficulty())
                                             .arg(t.getPoints())
                                             .arg(t.getTestCount());
                taskListWidget->addItem(itemText);
        }

        if (!currentTasks.empty()) {
                taskListWidget->setCurrentRow(0);
        }
}

void TeacherView::onAddTestRow() {
        const int newRow = testsTable->rowCount();
        testsTable->insertRow(newRow);
        testsTable->setItem(newRow, 0, new QTableWidgetItem(""));
        testsTable->setItem(newRow, 1, new QTableWidgetItem(""));
        testsTable->setCurrentCell(newRow, 0);
}

void TeacherView::onRemoveTestRow() {
        const int row = testsTable->currentRow();
        if (row < 0) {
                QMessageBox::information(this, "Удаление теста", "Выберите строку теста в таблице для удаления.");
                return;
        }
        testsTable->removeRow(row);
}

void TeacherView::onSaveTaskClicked() {
    if (fileManager == nullptr) {
        QMessageBox::critical(this, "Ошибка", "Файловый менеджер не инициализирован.");
        return;
    }

    const QString title = titleEdit->text().trimmed();
    if (title.isEmpty()) {
        QMessageBox::warning(this, "Проверка данных", "Введите название задачи.");
        titleEdit->setFocus();
        return;
    }

    const QString statement = statementEdit->toPlainText().trimmed();
    if (statement.isEmpty()) {
        QMessageBox::warning(this, "Проверка данных", "Введите текст условия задачи.");
        statementEdit->setFocus();
        return;
    }

    const int testCount = testsTable->rowCount();
    if (testCount <= 0) {
        QMessageBox::warning(this, "Проверка данных", "Добавьте хотя бы один тест.");
        return;
    }

    try {
        Task newTask(
            title.toStdString(),
            difficultySpin->value(),
            pointsSpin->value(),
            timeLimitSpin->value(),
            testCount,
            statement.toStdString(),
            examplesEdit->toPlainText().toStdString(),
            templateEdit->toPlainText().toStdString()
        );

        for (int i = 0; i < testCount; ++i) {
            const QTableWidgetItem* inItem = testsTable->item(i, 0);
            const QTableWidgetItem* outItem = testsTable->item(i, 1);

            const std::string inText = (inItem != nullptr) ? inItem->text().toStdString() : "";
            const std::string outText = (outItem != nullptr) ? outItem->text().toStdString() : "";

            if (outText.empty()) {
                QMessageBox::warning(
                    this,
                    "Проверка тестов",
                    QString("Эталонный ответ в тесте #%1 пуст. Заполните его перед сохранением.").arg(i + 1)
                );
                return;
            }

            newTask.setTest(i, inText, outText);
        }

        fileManager->saveTask(newTask);
        QMessageBox::information(this, "Сохранение задачи", "Задача успешно сохранена в каталог.");
        clearTaskForm();
        emit tasksChanged();
    } catch (const SystemException& ex) {
        QMessageBox::critical(this, "Ошибка сохранения", ex.what());
    }
}

void TeacherView::onExportTaskClicked() {
    if (fileManager == nullptr) {
        return;
    }

    const int row = taskListWidget->currentRow();
    if (row < 0 || row >= static_cast<int>(currentTasks.size())) {
        QMessageBox::information(this, "Экспорт задачи", "Выберите задачу в списке слева.");
        return;
    }

    const Task& selectedTask = currentTasks[static_cast<std::size_t>(row)];
    const QString suggestedName = QString::fromStdString(selectedTask.getTitle())
                                      .simplified()
                                      .replace(' ', '_') + ".otk";

    const QString savePath = QFileDialog::getSaveFileName(
        this,
        "Экспортировать задачу в пакет",
        "data/exports/" + suggestedName,
        "Пакет олимпиадной задачи (*.otk);;Все файлы (*.*)"
    );

    if (savePath.isEmpty()) {
        return;
    }

    try {
        const QFileInfo fileInfo(savePath);
        fileManager->exportTask(selectedTask, fileInfo.fileName().toStdString());
        QMessageBox::information(
            this,
            "Экспорт завершён",
            "Задача успешно экспортирована в пакет:\n" + fileInfo.fileName()
        );
    } catch (const SystemException& ex) {
        QMessageBox::critical(this, "Ошибка экспорта", ex.what());
    }
}

void TeacherView::onImportTaskClicked() {
    if (fileManager == nullptr) {
        return;
    }

    const QString openPath = QFileDialog::getOpenFileName(
        this,
        "Загрузить задачу из файла-пакета",
        "data/exports",
        "Пакет олимпиадной задачи (*.otk);;Все файлы (*.*)"
    );

    if (openPath.isEmpty()) {
        return;
    }

    try {
        const Task imported = fileManager->importAndSaveTask(openPath.toStdString());
        QMessageBox::information(
            this,
            "Импорт завершён",
            QString("Задача «%1» успешно загружена и добавлена в каталог.")
                .arg(QString::fromStdString(imported.getTitle()))
        );
        emit tasksChanged();
    } catch (const SystemException& ex) {
        QMessageBox::critical(this, "Ошибка импорта пакета", ex.what());
    }
}

void TeacherView::clearTaskForm() {
    titleEdit->clear();
    difficultySpin->setValue(1);
    pointsSpin->setValue(10);
    timeLimitSpin->setValue(1000);
    statementEdit->clear();
    examplesEdit->clear();
    templateEdit->setPlainText(
        "#include <iostream>\n"
        "using namespace std;\n\n"
        "int main() {\n"
        "    \n"
        "    return 0;\n"
        "}\n"
    );

    testsTable->setRowCount(0);
    onAddTestRow();
}