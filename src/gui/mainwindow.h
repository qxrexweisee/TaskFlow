#pragma once

#include "core/task_manager.h"
#include <QMainWindow>

class QTableWidget;
class QLineEdit;
class QComboBox;
class QLabel;
class QPushButton;
class QStackedWidget;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private:
    void createUi();
    void refreshStatistics();
    void refreshOverviewTable();
    int selectedTaskId() const;
    void saveTasks();
    void updateNavigation();

    TaskManager m_manager;
    QTableWidget *m_table = nullptr;
    QTableWidget *m_overviewTable = nullptr;
    QLineEdit *m_search = nullptr;
    QComboBox *m_filter = nullptr;
    QLabel *m_totalLabel = nullptr;
    QLabel *m_activeLabel = nullptr;
    QLabel *m_completedLabel = nullptr;
    QLabel *m_pageTitle = nullptr;
    QLabel *m_pageSubtitle = nullptr;
    QPushButton *m_overviewNav = nullptr;
    QPushButton *m_allTasksNav = nullptr;
    QStackedWidget *m_pages = nullptr;
    QString m_dataPath;

private slots:
    void showOverview();
    void showAllTasks();
    void refreshTable();
    void addTask();
    void editTask();
    void deleteTask();
    void completeTask();
};
