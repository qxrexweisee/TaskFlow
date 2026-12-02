#include "gui/mainwindow.h"
#include "gui/taskdialog.h"
#include "storage/task_storage.h"

#include <QComboBox>
#include <QAbstractItemView>
#include <QApplication>
#include <QColor>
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
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>
#include <QWidget>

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

QTableWidgetItem *makeCell(const QString &text)
{
    auto *item = new QTableWidgetItem(text);
    item->setFlags(item->flags() & ~Qt::ItemIsEditable);
    item->setTextAlignment(Qt::AlignVCenter | Qt::AlignLeft);
    return item;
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

    // Sidebar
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

    auto *overview = new QLabel(QStringLiteral("▦   Обзор задач"), sidebar);
    overview->setObjectName("activeNavItem");
    overview->setMinimumHeight(42);
    overview->setAlignment(Qt::AlignVCenter | Qt::AlignLeft);
    sideLayout->addWidget(overview);

    auto *allTasks = new QPushButton(QStringLiteral("☷   Все задачи"), sidebar);
    allTasks->setObjectName("navButton");
    allTasks->setMinimumHeight(40);
    allTasks->setCursor(Qt::PointingHandCursor);
    allTasks->setFlat(true);
    sideLayout->addWidget(allTasks);
    sideLayout->addStretch();

    auto *tip = new QLabel(QStringLiteral("Маленькие шаги каждый день — большие результаты."), sidebar);
    tip->setObjectName("sidebarTip");
    tip->setWordWrap(true);
    sideLayout->addWidget(tip);

    // Main content
    auto *content = new QWidget(central);
    auto *mainLayout = new QVBoxLayout(content);
    mainLayout->setContentsMargins(30, 26, 30, 24);
    mainLayout->setSpacing(17);

    auto *topLine = new QHBoxLayout;
    auto *headingBlock = new QVBoxLayout;
    auto *eyebrow = new QLabel(QStringLiteral("ВАШ ПЛАН НА СЕГОДНЯ"), content);
    eyebrow->setObjectName("eyebrow");
    auto *heading = new QLabel(QStringLiteral("Мои задачи"), content);
    heading->setObjectName("pageTitle");
    auto *subtitle = new QLabel(QStringLiteral("Планируйте дела, расставляйте приоритеты и следите за прогрессом."), content);
    subtitle->setObjectName("pageSubtitle");
    headingBlock->addWidget(eyebrow);
    headingBlock->addWidget(heading);
    headingBlock->addWidget(subtitle);
    topLine->addLayout(headingBlock);
    topLine->addStretch();
    auto *today = new QLabel(QDate::currentDate().toString("dd.MM.yyyy"), content);
    today->setObjectName("dateBadge");
    today->setAlignment(Qt::AlignCenter);
    topLine->addWidget(today, 0, Qt::AlignTop);
    mainLayout->addLayout(topLine);

    auto *stats = new QHBoxLayout;
    stats->setSpacing(12);
    stats->addWidget(makeStatCard(QStringLiteral("ВСЕГО ЗАДАЧ"), m_totalLabel, "#4776e6"));
    stats->addWidget(makeStatCard(QStringLiteral("ОСТАЛОСЬ ВЫПОЛНИТЬ"), m_activeLabel, "#e5a13a"));
    stats->addWidget(makeStatCard(QStringLiteral("ВЫПОЛНЕНО"), m_completedLabel, "#27a879"));
    mainLayout->addLayout(stats);

    auto *tools = new QHBoxLayout;
    tools->setSpacing(10);
    m_search = new QLineEdit(content);
    m_search->setObjectName("searchField");
    m_search->setPlaceholderText(QStringLiteral("⌕  Поиск по названию или описанию..."));
    m_search->setClearButtonEnabled(true);
    m_filter = new QComboBox(content);
    m_filter->setMinimumWidth(160);
    m_filter->addItems({QStringLiteral("Все задачи"), QStringLiteral("Новые"),
                        QStringLiteral("В процессе"), QStringLiteral("Выполненные")});
    auto *addButton = new QPushButton(QStringLiteral("＋  Добавить задачу"), content);
    addButton->setObjectName("primaryButton");
    addButton->setMinimumHeight(42);
    tools->addWidget(m_search, 1);
    tools->addWidget(m_filter);
    tools->addWidget(addButton);
    mainLayout->addLayout(tools);

    auto *tableCard = new QFrame(content);
    tableCard->setObjectName("tableCard");
    auto *tableLayout = new QVBoxLayout(tableCard);
    tableLayout->setContentsMargins(0, 0, 0, 0);
    tableLayout->setSpacing(0);
    auto *tableTitle = new QLabel(QStringLiteral("  Список задач"), tableCard);
    tableTitle->setObjectName("tableTitle");
    tableTitle->setMinimumHeight(48);
    tableLayout->addWidget(tableTitle);

    m_table = new QTableWidget(0, 4, tableCard);
    m_table->setObjectName("taskTable");
    m_table->setHorizontalHeaderLabels({QStringLiteral("Название задачи"), QStringLiteral("Приоритет"),
                                         QStringLiteral("Статус"), QStringLiteral("Срок выполнения")});
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->verticalHeader()->setVisible(false);
    m_table->verticalHeader()->setDefaultSectionSize(48);
    m_table->setShowGrid(false);
    m_table->setAlternatingRowColors(false);
    tableLayout->addWidget(m_table, 1);
    mainLayout->addWidget(tableCard, 1);

    auto *actions = new QHBoxLayout;
    auto *hint = new QLabel(QStringLiteral("Подсказка: дважды нажмите на задачу, чтобы открыть редактирование."), content);
    hint->setObjectName("bottomHint");
    auto *editButton = new QPushButton(QStringLiteral("Редактировать"), content);
    auto *doneButton = new QPushButton(QStringLiteral("✓  Выполнено"), content);
    doneButton->setObjectName("successButton");
    auto *deleteButton = new QPushButton(QStringLiteral("Удалить"), content);
    deleteButton->setObjectName("dangerButton");
    actions->addWidget(hint, 1);
    actions->addWidget(editButton);
    actions->addWidget(doneButton);
    actions->addWidget(deleteButton);
    mainLayout->addLayout(actions);

    root->addWidget(sidebar);
    root->addWidget(content, 1);
    setCentralWidget(central);

    setStyleSheet(R"(
        QMainWindow, QWidget#centralWidget { background: #f5f7fb; color: #172033; }
        QFrame#sidebar { background: #17243b; border: none; }
        QLabel#brandLogo { background: #4776e6; color: white; border-radius: 11px; font-size: 22px; font-weight: 800; }
        QLabel#brandName { color: white; font-size: 19px; font-weight: 700; }
        QLabel#sideCaption { color: #8190aa; font-size: 9px; font-weight: 700; padding-left: 7px; }
        QLabel#activeNavItem { color: white; background: #2b3c5a; border-radius: 8px; padding-left: 10px; font-weight: 600; }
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
        QTableWidget#taskTable { background: white; border: none; color: #344158; selection-background-color: #eaf0ff; selection-color: #1d3e83; outline: 0; }
        QHeaderView::section { background: #f8f9fc; color: #7a879b; padding: 12px 10px; border: none; border-bottom: 1px solid #edf0f5; font-size: 9px; font-weight: 700; }
        QPushButton { background: white; color: #43516a; border: 1px solid #dfe5ef; border-radius: 8px; padding: 9px 13px; font-weight: 600; }
        QPushButton:hover { background: #f0f4fc; border-color: #c8d5ed; }
        QPushButton#primaryButton { background: #4776e6; color: white; border: none; font-weight: 700; padding-left: 16px; padding-right: 16px; }
        QPushButton#primaryButton:hover { background: #3765d2; }
        QPushButton#successButton { color: #16835d; background: #effaf5; border-color: #cceede; }
        QPushButton#dangerButton { color: #c24d55; background: #fff7f7; border-color: #f3d9db; }
        QLabel#bottomHint { color: #8a96a8; font-size: 9px; }
    )");

    connect(addButton, &QPushButton::clicked, this, &MainWindow::addTask);
    connect(editButton, &QPushButton::clicked, this, &MainWindow::editTask);
    connect(deleteButton, &QPushButton::clicked, this, &MainWindow::deleteTask);
    connect(doneButton, &QPushButton::clicked, this, &MainWindow::completeTask);
    connect(m_search, &QLineEdit::textChanged, this, &MainWindow::refreshTable);
    connect(m_filter, qOverload<int>(&QComboBox::currentIndexChanged),
            this, &MainWindow::refreshTable);
    connect(m_table, &QTableWidget::cellDoubleClicked, this, &MainWindow::editTask);
    connect(allTasks, &QPushButton::clicked, this, [this] {
        m_search->clear();
        m_filter->setCurrentIndex(0);
        m_table->clearSelection();
        m_table->setFocus();
    });
}

void MainWindow::refreshTable()
{
    const QVector<Task> visible = m_manager.filteredTasks(m_search->text(), m_filter->currentIndex());
    m_table->setRowCount(visible.size());

    for (int row = 0; row < visible.size(); ++row) {
        const Task &task = visible[row];
        auto *title = makeCell(task.title);
        title->setData(Qt::UserRole, task.id);
        title->setToolTip(task.description.isEmpty() ? task.title : task.description);
        if (task.status == Task::Status::Completed) {
            title->setForeground(QColor("#98a2b3"));
            QFont font = title->font();
            font.setStrikeOut(true);
            title->setFont(font);
        }
        m_table->setItem(row, 0, title);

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
        m_table->setItem(row, 1, priority);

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
        m_table->setItem(row, 2, status);

        const bool overdue = task.dueDate.isValid() && task.dueDate < QDate::currentDate()
            && task.status != Task::Status::Completed;
        auto *due = makeCell(task.dueDate.isValid()
            ? task.dueDate.toString("dd.MM.yyyy") : QStringLiteral("—"));
        due->setTextAlignment(Qt::AlignCenter);
        if (overdue) {
            due->setForeground(QColor("#c2414b"));
            due->setText(QStringLiteral("Просрочено · ") + due->text());
        }
        m_table->setItem(row, 3, due);

        if (row % 2 == 1) {
            for (int column = 0; column < m_table->columnCount(); ++column) {
                if (column != 1 && column != 2)
                    m_table->item(row, column)->setBackground(QColor("#fbfcfe"));
            }
        }
    }
    refreshStatistics();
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
