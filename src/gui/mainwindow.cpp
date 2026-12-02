#include "gui/mainwindow.h"
#include "gui/taskdialog.h"
#include "storage/task_storage.h"

#include <QAbstractItemView>
#include <QApplication>
#include <QColor>
#include <QComboBox>
#include <QDate>
#include <QDir>
#include <QFont>
#include <QFrame>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QStandardPaths>
#include <QStyle>
#include <QStackedWidget>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>
#include <QWidget>
#include <algorithm>

namespace {
QFrame *makeStatCard(const QString &caption, QLabel *&valueLabel, const QString &accent)
{
    auto *card = new QFrame;
    card->setObjectName("statCard");
    card->setStyleSheet(QStringLiteral(
        "QFrame#statCard { background: white; border: 1px solid #e6eaf2; "
        "border-left: 4px solid %1; border-radius: 12px; }").arg(accent));
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(16, 12, 16, 12);
    layout->setSpacing(4);

    auto *captionLabel = new QLabel(caption, card);
    captionLabel->setObjectName("statCaption");
    valueLabel = new QLabel("0", card);
    valueLabel->setObjectName("statValue");
    layout->addWidget(captionLabel);
    layout->addWidget(valueLabel);
    return card;
}

QTableWidget *makeTaskTable(QWidget *parent)
{
    auto *table = new QTableWidget(0, 4, parent);
    table->setHorizontalHeaderLabels({QStringLiteral("Название задачи"), QStringLiteral("Приоритет"),
                                      QStringLiteral("Статус"), QStringLiteral("Срок выполнения")});
    table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    table->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->verticalHeader()->setVisible(false);
    table->verticalHeader()->setDefaultSectionSize(48);
    table->setShowGrid(false);
    table->setAlternatingRowColors(false);
    return table;
}

QTableWidgetItem *makeCell(const QString &text)
{
    auto *item = new QTableWidgetItem(text);
    item->setFlags(item->flags() & ~Qt::ItemIsEditable);
    item->setTextAlignment(Qt::AlignVCenter | Qt::AlignLeft);
    return item;
}

void fillTaskRow(QTableWidget *table, int row, const Task &task)
{
    auto *title = makeCell(task.title);
    title->setData(Qt::UserRole, task.id);
    title->setToolTip(task.description.isEmpty() ? task.title : task.description);
    if (task.status == Task::Status::Completed) {
        title->setForeground(QColor("#98a2b3"));
        QFont font = title->font();
        font.setStrikeOut(true);
        title->setFont(font);
    }
    table->setItem(row, 0, title);

    auto *priority = makeCell(Task::priorityToString(task.priority));
    priority->setTextAlignment(Qt::AlignCenter);
    if (task.priority == Task::Priority::High) {
        priority->setForeground(QColor("#bd424b"));
        priority->setBackground(QColor("#fff0f0"));
    } else if (task.priority == Task::Priority::Medium) {
        priority->setForeground(QColor("#9a6818"));
        priority->setBackground(QColor("#fff7e8"));
    } else {
        priority->setForeground(QColor("#27795d"));
        priority->setBackground(QColor("#edf9f3"));
    }
    table->setItem(row, 1, priority);

    auto *status = makeCell(Task::statusToString(task.status));
    status->setTextAlignment(Qt::AlignCenter);
    if (task.status == Task::Status::Completed) {
        status->setForeground(QColor("#16835d"));
        status->setBackground(QColor("#effaf5"));
    } else if (task.status == Task::Status::InProgress) {
        status->setForeground(QColor("#4266b0"));
        status->setBackground(QColor("#eef3ff"));
    } else {
        status->setForeground(QColor("#68758b"));
        status->setBackground(QColor("#f1f3f7"));
    }
    table->setItem(row, 2, status);

    const bool overdue = task.dueDate.isValid() && task.dueDate < QDate::currentDate()
        && task.status != Task::Status::Completed;
    auto *due = makeCell(task.dueDate.isValid()
        ? task.dueDate.toString("dd.MM.yyyy") : QStringLiteral("—"));
    due->setTextAlignment(Qt::AlignCenter);
    if (overdue) {
        due->setForeground(QColor("#c2414b"));
        due->setText(QStringLiteral("Просрочено · ") + due->text());
    }
    table->setItem(row, 3, due);

    if (row % 2 == 1) {
        for (int column = 0; column < table->columnCount(); ++column) {
            if (column != 1 && column != 2)
                table->item(row, column)->setBackground(QColor("#fbfcfe"));
        }
    }
}
}

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent)
{
    setWindowTitle(QStringLiteral("TaskFlow — менеджер задач"));
    setMinimumSize(980, 650);
    resize(1180, 760);

    const QString dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dataDir);
    m_dataPath = dataDir + QStringLiteral("/tasks.json");

    QString error;
    m_manager.replaceTasks(TaskStorage::load(m_dataPath, &error));
    createUi();
    refreshTable();
    if (!error.isEmpty())
        QMessageBox::warning(this, QStringLiteral("Ошибка загрузки"), error);
}

MainWindow::~MainWindow() { saveTasks(); }

void MainWindow::createUi()
{
    auto *central = new QWidget(this);
    central->setObjectName("centralWidget");
    auto *root = new QHBoxLayout(central);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // Sidebar navigation
    auto *sidebar = new QFrame(central);
    sidebar->setObjectName("sidebar");
    sidebar->setFixedWidth(218);
    auto *sideLayout = new QVBoxLayout(sidebar);
    sideLayout->setContentsMargins(18, 22, 18, 20);
    sideLayout->setSpacing(12);

    auto *brand = new QHBoxLayout;
    auto *logo = new QLabel(QStringLiteral("T"), sidebar);
    logo->setObjectName("brandLogo");
    logo->setAlignment(Qt::AlignCenter);
    logo->setFixedSize(38, 38);
    auto *brandText = new QLabel(QStringLiteral("TaskFlow"), sidebar);
    brandText->setObjectName("brandName");
    brand->addWidget(logo);
    brand->addSpacing(8);
    brand->addWidget(brandText);
    brand->addStretch();
    sideLayout->addLayout(brand);
    sideLayout->addSpacing(28);

    auto *navCaption = new QLabel(QStringLiteral("РАБОЧЕЕ ПРОСТРАНСТВО"), sidebar);
    navCaption->setObjectName("sideCaption");
    sideLayout->addWidget(navCaption);

    m_overviewNav = new QPushButton(QStringLiteral("▦   Обзор задач"), sidebar);
    m_overviewNav->setObjectName("activeNavButton");
    m_overviewNav->setMinimumHeight(42);
    m_overviewNav->setCursor(Qt::PointingHandCursor);
    m_overviewNav->setFlat(true);
    sideLayout->addWidget(m_overviewNav);

    m_allTasksNav = new QPushButton(QStringLiteral("☷   Все задачи"), sidebar);
    m_allTasksNav->setObjectName("navButton");
    m_allTasksNav->setMinimumHeight(42);
    m_allTasksNav->setCursor(Qt::PointingHandCursor);
    m_allTasksNav->setFlat(true);
    sideLayout->addWidget(m_allTasksNav);
    sideLayout->addStretch();

    auto *tip = new QLabel(QStringLiteral("Маленькие шаги каждый день — большие результаты."), sidebar);
    tip->setObjectName("sidebarTip");
    tip->setWordWrap(true);
    sideLayout->addWidget(tip);

    // Separate application pages
    m_pages = new QStackedWidget(central);

    // Overview page: dashboard and a short task preview
    auto *overviewPage = new QWidget(m_pages);
    auto *overviewLayout = new QVBoxLayout(overviewPage);
    overviewLayout->setContentsMargins(30, 26, 30, 24);
    overviewLayout->setSpacing(17);

    auto *overviewTop = new QHBoxLayout;
    auto *overviewHeading = new QVBoxLayout;
    auto *overviewEyebrow = new QLabel(QStringLiteral("ВАШ ПЛАН НА СЕГОДНЯ"), overviewPage);
    overviewEyebrow->setObjectName("eyebrow");
    m_pageTitle = new QLabel(QStringLiteral("Обзор задач"), overviewPage);
    m_pageTitle->setObjectName("pageTitle");
    m_pageSubtitle = new QLabel(QStringLiteral("Следите за общей загрузкой и ближайшими делами."), overviewPage);
    m_pageSubtitle->setObjectName("pageSubtitle");
    overviewHeading->addWidget(overviewEyebrow);
    overviewHeading->addWidget(m_pageTitle);
    overviewHeading->addWidget(m_pageSubtitle);
    overviewTop->addLayout(overviewHeading);
    overviewTop->addStretch();
    auto *today = new QLabel(QDate::currentDate().toString("dd.MM.yyyy"), overviewPage);
    today->setObjectName("dateBadge");
    today->setAlignment(Qt::AlignCenter);
    overviewTop->addWidget(today, 0, Qt::AlignTop);
    overviewLayout->addLayout(overviewTop);

    auto *stats = new QHBoxLayout;
    stats->setSpacing(12);
    stats->addWidget(makeStatCard(QStringLiteral("ВСЕГО ЗАДАЧ"), m_totalLabel, "#4776e6"));
    stats->addWidget(makeStatCard(QStringLiteral("ОСТАЛОСЬ ВЫПОЛНИТЬ"), m_activeLabel, "#e5a13a"));
    stats->addWidget(makeStatCard(QStringLiteral("ВЫПОЛНЕНО"), m_completedLabel, "#27a879"));
    overviewLayout->addLayout(stats);

    auto *previewCard = new QFrame(overviewPage);
    previewCard->setObjectName("tableCard");
    auto *previewLayout = new QVBoxLayout(previewCard);
    previewLayout->setContentsMargins(0, 0, 0, 0);
    previewLayout->setSpacing(0);
    auto *previewTitle = new QLabel(QStringLiteral("  Ближайшие задачи"), previewCard);
    previewTitle->setObjectName("tableTitle");
    previewTitle->setMinimumHeight(48);
    previewLayout->addWidget(previewTitle);
    m_overviewTable = makeTaskTable(previewCard);
    m_overviewTable->setObjectName("overviewTable");
    m_overviewTable->setSelectionMode(QAbstractItemView::NoSelection);
    previewLayout->addWidget(m_overviewTable, 1);
    overviewLayout->addWidget(previewCard, 1);

    auto *overviewBottom = new QHBoxLayout;
    auto *overviewHint = new QLabel(QStringLiteral("Здесь показаны ближайшие задачи. Полный список доступен в разделе «Все задачи»."), overviewPage);
    overviewHint->setObjectName("bottomHint");
    auto *goToAll = new QPushButton(QStringLiteral("Открыть все задачи  →"), overviewPage);
    goToAll->setObjectName("primaryButton");
    overviewBottom->addWidget(overviewHint, 1);
    overviewBottom->addWidget(goToAll);
    overviewLayout->addLayout(overviewBottom);
    m_pages->addWidget(overviewPage);

    // All tasks page: searchable and filterable full list
    auto *allTasksPage = new QWidget(m_pages);
    auto *allTasksLayout = new QVBoxLayout(allTasksPage);
    allTasksLayout->setContentsMargins(30, 26, 30, 24);
    allTasksLayout->setSpacing(17);

    auto *allTop = new QVBoxLayout;
    auto *allEyebrow = new QLabel(QStringLiteral("УПРАВЛЕНИЕ СПИСКОМ"), allTasksPage);
    allEyebrow->setObjectName("eyebrow");
    auto *allTitle = new QLabel(QStringLiteral("Все задачи"), allTasksPage);
    allTitle->setObjectName("pageTitle");
    auto *allSubtitle = new QLabel(QStringLiteral("Полный список задач, поиск, фильтрация и управление статусами."), allTasksPage);
    allSubtitle->setObjectName("pageSubtitle");
    allTop->addWidget(allEyebrow);
    allTop->addWidget(allTitle);
    allTop->addWidget(allSubtitle);
    allTasksLayout->addLayout(allTop);

    auto *tools = new QHBoxLayout;
    tools->setSpacing(10);
    m_search = new QLineEdit(allTasksPage);
    m_search->setObjectName("searchField");
    m_search->setPlaceholderText(QStringLiteral("⌕  Поиск по названию или описанию..."));
    m_search->setClearButtonEnabled(true);
    m_filter = new QComboBox(allTasksPage);
    m_filter->setMinimumWidth(160);
    m_filter->addItems({QStringLiteral("Все задачи"), QStringLiteral("Новые"),
                        QStringLiteral("В процессе"), QStringLiteral("Выполненные")});
    auto *addButton = new QPushButton(QStringLiteral("＋  Добавить задачу"), allTasksPage);
    addButton->setObjectName("primaryButton");
    addButton->setMinimumHeight(42);
    tools->addWidget(m_search, 1);
    tools->addWidget(m_filter);
    tools->addWidget(addButton);
    allTasksLayout->addLayout(tools);

    auto *tableCard = new QFrame(allTasksPage);
    tableCard->setObjectName("tableCard");
    auto *tableLayout = new QVBoxLayout(tableCard);
    tableLayout->setContentsMargins(0, 0, 0, 0);
    tableLayout->setSpacing(0);
    auto *tableTitle = new QLabel(QStringLiteral("  Полный список задач"), tableCard);
    tableTitle->setObjectName("tableTitle");
    tableTitle->setMinimumHeight(48);
    tableLayout->addWidget(tableTitle);
    m_table = makeTaskTable(tableCard);
    m_table->setObjectName("taskTable");
    tableLayout->addWidget(m_table, 1);
    allTasksLayout->addWidget(tableCard, 1);

    auto *actions = new QHBoxLayout;
    auto *hint = new QLabel(QStringLiteral("Выберите задачу для редактирования, завершения или удаления."), allTasksPage);
    hint->setObjectName("bottomHint");
    auto *editButton = new QPushButton(QStringLiteral("Редактировать"), allTasksPage);
    auto *doneButton = new QPushButton(QStringLiteral("✓  Выполнено"), allTasksPage);
    doneButton->setObjectName("successButton");
    auto *deleteButton = new QPushButton(QStringLiteral("Удалить"), allTasksPage);
    deleteButton->setObjectName("dangerButton");
    actions->addWidget(hint, 1);
    actions->addWidget(editButton);
    actions->addWidget(doneButton);
    actions->addWidget(deleteButton);
    allTasksLayout->addLayout(actions);
    m_pages->addWidget(allTasksPage);

    root->addWidget(sidebar);
    root->addWidget(m_pages, 1);
    setCentralWidget(central);

    setStyleSheet(R"(
        QMainWindow, QWidget#centralWidget { background: #f5f7fb; color: #172033; }
        QFrame#sidebar { background: #17243b; border: none; }
        QLabel#brandLogo { background: #4776e6; color: white; border-radius: 11px; font-size: 22px; font-weight: 800; }
        QLabel#brandName { color: white; font-size: 19px; font-weight: 700; }
        QLabel#sideCaption { color: #8190aa; font-size: 9px; font-weight: 700; padding-left: 7px; }
        QPushButton#activeNavButton { color: white; background: #2b3c5a; border: none; border-radius: 8px; padding: 0 10px; text-align: left; font-weight: 600; }
        QPushButton#navButton { color: #b7c3d7; background: transparent; border: none; border-radius: 8px; padding: 0 10px; text-align: left; font-weight: 500; }
        QPushButton#navButton:hover { color: white; background: #2b3c5a; }
        QLabel#sidebarTip { color: #aab8cf; background: #22324d; border: 1px solid #30415f; border-radius: 9px; padding: 12px; font-size: 10px; }
        QLabel#eyebrow { color: #71809a; font-size: 9px; font-weight: 700; letter-spacing: 1px; }
        QLabel#pageTitle { color: #172033; font-size: 25px; font-weight: 750; }
        QLabel#pageSubtitle { color: #7a879b; font-size: 10px; }
        QLabel#dateBadge { color: #52627c; background: white; border: 1px solid #e3e8f1; border-radius: 8px; padding: 9px 13px; font-weight: 600; }
        QLabel#statCaption { color: #7a879b; font-size: 9px; font-weight: 700; }
        QLabel#statValue { color: #172033; font-size: 24px; font-weight: 750; }
        QLineEdit, QComboBox { background: white; color: #263248; border: 1px solid #dfe5ef; border-radius: 8px; padding: 10px 12px; min-height: 20px; }
        QLineEdit:focus, QComboBox:focus { border: 1px solid #7095ed; }
        QFrame#tableCard { background: white; border: 1px solid #e4e9f1; border-radius: 12px; }
        QLabel#tableTitle { color: #25324a; font-size: 12px; font-weight: 700; border-bottom: 1px solid #edf0f5; }
        QTableWidget { background: white; border: none; color: #344158; selection-background-color: #eaf0ff; selection-color: #1d3e83; outline: 0; }
        QHeaderView::section { background: #f8f9fc; color: #7a879b; padding: 12px 10px; border: none; border-bottom: 1px solid #edf0f5; font-size: 9px; font-weight: 700; }
        QPushButton { background: white; color: #43516a; border: 1px solid #dfe5ef; border-radius: 8px; padding: 9px 13px; font-weight: 600; }
        QPushButton:hover { background: #f0f4fc; border-color: #c8d5ed; }
        QPushButton#primaryButton { background: #4776e6; color: white; border: none; font-weight: 700; padding-left: 16px; padding-right: 16px; }
        QPushButton#primaryButton:hover { background: #3765d2; }
        QPushButton#successButton { color: #16835d; background: #effaf5; border-color: #cceede; }
        QPushButton#dangerButton { color: #c24d55; background: #fff7f7; border-color: #f3d9db; }
        QLabel#bottomHint { color: #8a96a8; font-size: 9px; }
    )");

    connect(m_overviewNav, &QPushButton::clicked, this, &MainWindow::showOverview);
    connect(m_allTasksNav, &QPushButton::clicked, this, &MainWindow::showAllTasks);
    connect(goToAll, &QPushButton::clicked, this, &MainWindow::showAllTasks);
    connect(addButton, &QPushButton::clicked, this, &MainWindow::addTask);
    connect(editButton, &QPushButton::clicked, this, &MainWindow::editTask);
    connect(deleteButton, &QPushButton::clicked, this, &MainWindow::deleteTask);
    connect(doneButton, &QPushButton::clicked, this, &MainWindow::completeTask);
    connect(m_search, &QLineEdit::textChanged, this, &MainWindow::refreshTable);
    connect(m_filter, qOverload<int>(&QComboBox::currentIndexChanged),
            this, &MainWindow::refreshTable);
    connect(m_table, &QTableWidget::cellDoubleClicked, this, &MainWindow::editTask);

    updateNavigation();
}

void MainWindow::showOverview()
{
    m_pages->setCurrentIndex(0);
    updateNavigation();
}

void MainWindow::showAllTasks()
{
    m_pages->setCurrentIndex(1);
    updateNavigation();
}

void MainWindow::updateNavigation()
{
    const bool overviewActive = m_pages->currentIndex() == 0;
    m_overviewNav->setObjectName(overviewActive ? "activeNavButton" : "navButton");
    m_allTasksNav->setObjectName(overviewActive ? "navButton" : "activeNavButton");
    m_overviewNav->style()->unpolish(m_overviewNav);
    m_overviewNav->style()->polish(m_overviewNav);
    m_allTasksNav->style()->unpolish(m_allTasksNav);
    m_allTasksNav->style()->polish(m_allTasksNav);
}

void MainWindow::refreshTable()
{
    const QVector<Task> visible = m_manager.filteredTasks(m_search->text(), m_filter->currentIndex());
    m_table->setRowCount(visible.size());
    for (int row = 0; row < visible.size(); ++row)
        fillTaskRow(m_table, row, visible[row]);

    refreshStatistics();
    refreshOverviewTable();
}

void MainWindow::refreshOverviewTable()
{
    QVector<Task> upcoming;
    for (const Task &task : m_manager.tasks()) {
        if (task.status != Task::Status::Completed)
            upcoming.push_back(task);
    }
    std::sort(upcoming.begin(), upcoming.end(), [](const Task &a, const Task &b) {
        if (!a.dueDate.isValid()) return false;
        if (!b.dueDate.isValid()) return true;
        return a.dueDate < b.dueDate;
    });
    if (upcoming.size() > 5)
        upcoming.resize(5);

    m_overviewTable->setRowCount(upcoming.size());
    for (int row = 0; row < upcoming.size(); ++row)
        fillTaskRow(m_overviewTable, row, upcoming[row]);
}

void MainWindow::refreshStatistics()
{
    m_totalLabel->setText(QString::number(m_manager.totalCount()));
    m_activeLabel->setText(QString::number(m_manager.activeCount()));
    m_completedLabel->setText(QString::number(m_manager.completedCount()));
}

int MainWindow::selectedTaskId() const
{
    const int row = m_table->currentRow();
    if (row < 0 || !m_table->item(row, 0)) return -1;
    return m_table->item(row, 0)->data(Qt::UserRole).toInt();
}

void MainWindow::addTask()
{
    TaskDialog dialog(this);
    if (dialog.exec() == QDialog::Accepted) {
        m_manager.addTask(dialog.task());
        saveTasks();
        refreshTable();
    }
}

void MainWindow::editTask()
{
    const auto task = m_manager.findTask(selectedTaskId());
    if (!task) {
        QMessageBox::information(this, QStringLiteral("Выберите задачу"), QStringLiteral("Сначала выберите задачу в списке."));
        return;
    }
    TaskDialog dialog(this);
    dialog.setTask(*task);
    if (dialog.exec() == QDialog::Accepted) {
        m_manager.updateTask(dialog.task());
        saveTasks();
        refreshTable();
    }
}

void MainWindow::deleteTask()
{
    const int id = selectedTaskId();
    if (id < 0) {
        QMessageBox::information(this, QStringLiteral("Выберите задачу"), QStringLiteral("Сначала выберите задачу в списке."));
        return;
    }
    if (QMessageBox::question(this, QStringLiteral("Удаление задачи"), QStringLiteral("Удалить выбранную задачу?")) == QMessageBox::Yes) {
        m_manager.removeTask(id);
        saveTasks();
        refreshTable();
    }
}

void MainWindow::completeTask()
{
    const int id = selectedTaskId();
    if (id < 0) {
        QMessageBox::information(this, QStringLiteral("Выберите задачу"), QStringLiteral("Сначала выберите задачу в списке."));
        return;
    }
    m_manager.setStatus(id, Task::Status::Completed);
    saveTasks();
    refreshTable();
}

void MainWindow::saveTasks()
{
    QString error;
    if (!TaskStorage::save(m_dataPath, m_manager.tasks(), &error) && !error.isEmpty())
        QMessageBox::warning(this, QStringLiteral("Ошибка сохранения"), error);
}
