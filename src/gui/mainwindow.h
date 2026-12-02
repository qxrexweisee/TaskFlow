#pragma once

#include "core/task_manager.h"
#include <QMainWindow>

class QTableWidget;
class QLineEdit;
class QComboBox;
class QLabel;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private:
    void createUi();
    void refreshStatistics();
    int selectedTaskId() const;
    void saveTasks();

private slots:
    void refreshTable();
    void addTask();
    void editTask();
    void deleteTask();
    void completeTask();

    TaskManager m_manager;
    QTableWidget *m_table = nullptr;
    QLineEdit *m_search = nullptr;
    QComboBox *m_filter = nullptr;
    QLabel *m_totalLabel = nullptr;
    QLabel *m_activeLabel = nullptr;
    QLabel *m_completedLabel = nullptr;
    QString m_dataPath;
};
