#pragma once

#include "models/task.h"
#include <QVector>
#include <optional>

class TaskManager {
public:
    int addTask(Task task);
    bool updateTask(const Task &task);
    bool removeTask(int id);
    bool setStatus(int id, Task::Status status);
    std::optional<Task> findTask(int id) const;

    QVector<Task> tasks() const;
    QVector<Task> filteredTasks(const QString &query, int statusFilter = 0) const;
    int totalCount() const;
    int completedCount() const;
    int activeCount() const;

    void replaceTasks(const QVector<Task> &tasks);

private:
    QVector<Task> m_tasks;
    int m_nextId = 1;
};
