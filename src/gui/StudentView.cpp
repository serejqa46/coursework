#include "StudentView.h"

#include <QFont>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSplitter>
#include <QTextBrowser>
#include <QVBoxLayout>

StudentView::StudentView(QWidget* parent) : QWidget(parent) {
    setupUi(); clearTaskDetails(); clearResultView();
}

void StudentView::setupUi() {
    auto* mainLayout = new QHBoxLayout(this);
    mainLayout -> setContentsMargins(6, 6, 6, 6);

    auto* horizontalSplitter = new QSplitter(Qt::Horizontal, this);

    //левая панель
    auto* leftPanel = new QWidget(horizontalSplitter);
    auto* leftLayout = new QVBoxLayout(leftPanel);
    leftLayout -> setContentsMargins(4,4,4,4);

    auto* tasksHeaderLabel = new QLabel("Доступные задачи", leftPanel);
    QFont headerFont = tasksHeaderLabel->font();
    headerFont.setBold(true);
    tasksHeaderLabel -> setFont(headerFont);

    taskListWidget = new QListWidget(leftPanel);

    leftLayout->addWidget(tasksHeaderLabel);
    leftLayout->addWidget(taskListWidget);

    //правая панель
    auto* rightPanel = new QWidget(horizontalSplitter);
    auto* rightLayout = new QVBoxLayout(rightPanel);
    rightLayout->setContentsMargins(0,0,0,0);

    auto* verticalSplitter = new QSplitter(Qt::Vertical, rightPanel);

    //верхняя часть правой панели
    auto* topPanel = new QWidget(verticalSplitter);
    auto* topLayout = new QVBoxLayout(topPanel);
    topLayout->setContentsMargins(0,0,0,0);

    taskTitleLabel = new QLabel("Задача не выбрана", topPanel);
    QFont titleFont = taskTitleLabel->font();
    titleFont.setPointSize(titleFont.pointSize() + 2);
    titleFont.setBold(true);
    taskTitleLabel->setFont(titleFont);

    taskMetaLabel = new QLabel("", topPanel);
    statementBrowser = new QTextBrowser(topPanel);
    statementBrowser -> setOpenExternalLinks(false);

    topLayout->addWidget(statementBrowser);
    topLayout->addWidget(taskTitleLabel);
    topLayout->addWidget(taskMetaLabel);

    //нижняя часть правой панели
    auto* bottomPanel = new QWidget(topPanel);
    auto* bottomLayout = new QVBoxLayout(bottomPanel);
    bottomLayout->setContentsMargins(0,0,0,0);

    auto* editorLabel = new QLabel("Ваш код :", bottomPanel);
    editorLabel->setFont(headerFont);

    codeEditor = new QPlainTextEdit(bottomPanel);
    QFont monoFont("Consolas");
    monoFont.setStyleHint(QFont::Monospace);
    monoFont.setPointSize(10);
    codeEditor -> setFont(monoFont);
    codeEditor -> setTabStopDistance(4 * codeEditor -> fontMetrics().horizontalAdvance(' '));
    codeEditor -> setPlaceholderText("Введите решение на C++...");

    auto* actionLayout = new QHBoxLayout();
    checkButton = new QPushButton("Проверить", bottomPanel);
    verdictLabel = new QLabel("Вердикт: -", bottomPanel);
    verdictLabel->setFont(headerFont);

    actionLayout->addWidget(checkButton);
    actionLayout->addSpacing(12);
    actionLayout->addWidget(verdictLabel, 1);

    resultDetailsBrowser = new QTextBrowser(bottomPanel);
    resultDetailsBrowser -> setMaximumHeight(160);
    resultDetailsBrowser -> setFont(monoFont);

    bottomLayout -> addWidget(editorLabel);
    bottomLayout -> addWidget(codeEditor, 1);
    bottomLayout -> addLayout(actionLayout);
    bottomLayout -> addWidget(resultDetailsBrowser);

    verticalSplitter -> addWidget(topPanel);
    verticalSplitter -> addWidget(bottomPanel);
    verticalSplitter -> setStretchFactor(0, 1);
    verticalSplitter -> setStretchFactor(1, 2);

    rightLayout -> addWidget(verticalSplitter);

    horizontalSplitter -> addWidget(leftPanel);
    horizontalSplitter -> addWidget(rightPanel);
    horizontalSplitter -> setStretchFactor(0, 1);
    horizontalSplitter -> setStretchFactor(1, 3);

    mainLayout -> addWidget(horizontalSplitter);

    connect(taskListWidget, &QListWidget::currentRowChanged, this, &StudentView::onTaskSelected);
    connect(checkButton, &QPushButton::clicked, this, &StudentView::onCheckClicked);
}

void StudentView::setTasks(const std::vector<Task>& tasks) {
    currentTasks = tasks;
    currentTaskIndex = -1;

    taskListWidget->blockSignals(true);
    taskListWidget->clear();

    for (std::size_t i = 0; i < currentTasks.size(); ++i) {
        const Task& t = currentTasks[i];
        const QString itemText = QString::fromStdString(t.getTitle()) +
                                 QString(" [Слож. %1 | %2 6.]").arg(t.getDifficulty()).arg(t.getPoints());
        taskListWidget->addItem(itemText);
    }

    taskListWidget->blockSignals(false);

    if (!currentTasks.empty()) {
        taskListWidget->setCurrentRow(0);
        onTaskSelected(0);
    } else {
        clearTaskDetails();
        clearResultView();
    }
}

void StudentView::onTaskSelected(int currentRow) {
    if (currentRow < 0 || currentRow >= static_cast<int>(currentTasks.size())) {
        currentTaskIndex = -1;
        clearTaskDetails();
        return;
    }

    currentTaskIndex = currentRow;
    const Task& task = currentTasks[static_cast<std::size_t>(currentTaskIndex)];

    taskTitleLabel -> setText(QString::fromStdString(task.getTitle()));
    taskMetaLabel -> setText(
        QString("Лимити времени: %1 мс | Сложность: %2 | Баллы: %3 | Тестов: %4")
        .arg(task.getTimeLimit()).arg(task.getDifficulty()).arg(task.getPoints()).arg(task.getTestCount())
        );

    QString html;
    html += "<b>Условие задачи:</b><br>";
    html += QString::fromStdString(task.getStatement()).toHtmlEscaped().replace('\n', "<br>");

    if (!task.getExamples().empty()) {
        html += "<br><br><b>Примеры:</b><br>";
        html += "<pre>" + QString::fromStdString(task.getExamples()).toHtmlEscaped() + "</pre>";
    }

    statementBrowser -> setHtml(html);

    if (!task.getCodeTemplate().empty()) {
        codeEditor -> setPlainText(QString::fromStdString(task.getCodeTemplate()));
    } else {
        codeEditor -> clear();
    }

    clearResultView();
}

void StudentView::onCheckClicked() {
    if (currentTaskIndex < 0 || currentTaskIndex >= static_cast<int>(currentTasks.size())) {
        QMessageBox::information(this, "Проверка решения", "Сначала выберите задачу из списка.");
        return;
    }

    const QString sourceCode = codeEditor->toPlainText();
    if (sourceCode.trimmed().isEmpty()) {
        QMessageBox::warning(this, "Проверка решения", "Редактор кода пуст. Напишите решение перед проверкой.");
        return;
    }

    verdictLabel->setText("Вердикт: проверка...");
    resultDetailsBrowser->clear();
    emit checkRequested(currentTaskIndex, sourceCode);
}

void StudentView::showTestResult(const TestResult& result) {
    const QString verdictStr = QString::fromStdString(verdictToString(result.verdict));

    QString color = "#333333";
    if (result.verdict == Verdict::OK) {
        color = "#1b7a2b";
    } else if (result.verdict == Verdict::PE) {
        color = "#b26a00";
    } else {
        color = "#b00020";
    }

    verdictLabel->setText(
        QString("Вердикт: <span style='color:%1;'>%2</span> (%3)")
            .arg(color, verdictStr, QString::fromStdString(result.message))
    );

    QString details;
    details += QString("Пройдено тестов: %1 из %2  |  Набрано баллов: %3\n")
                   .arg(result.passedTests)
                   .arg(result.totalTests)
                   .arg(result.earnedPoints);

    if (result.compilerError) {
        details += "\n--- Лог компилятора ---\n";
        details += QString::fromStdString(result.actualOutput);
    } else if (result.verdict != Verdict::OK) {
        details += QString("Тест с ошибкой: #%1\n").arg(result.failedTestNumber);
        if (!result.actualOutput.empty()) {
            details += "\n--- Ваш вывод ---\n" + QString::fromStdString(result.actualOutput);
        }
        if (!result.expectedOutput.empty()) {
            details += "\n--- Ожидаемый вывод ---\n" + QString::fromStdString(result.expectedOutput);
        }
    }

    resultDetailsBrowser->setPlainText(details);
}

void StudentView::clearTaskDetails() {
    taskTitleLabel->setText("Задача не выбрана");
    taskMetaLabel->clear();
    statementBrowser->clear();
    codeEditor->clear();
}

void StudentView::clearResultView() {
    verdictLabel->setText("Вердикт: —");
    resultDetailsBrowser->clear();
}