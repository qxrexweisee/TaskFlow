#include "core/task_manager.h"
#include <algorithm>

int TaskManager::addTask(Task task)
{
    task.id = m_nextId++;
    m_tasks.push_back(task);
    return task.id;
}

bool TaskManager::updateTask(const Task &task)
{
    for (Task &current : m_tasks) {
        if (current.id == task.id) {
            current = task;
            return true;
        }
    }
    return false;
}

bool TaskManager::removeTask(int id)
{
    const auto it = std::find_if(m_tasks.begin(), m_tasks.end(),
                                 [id](const Task &task) { return task.id == id; });
    if (it == m_tasks.end()) return false;
    m_tasks.erase(it);
    return true;
}

bool TaskManager::setStatus(int id, Task::Status status)
{
    for (Task &task : m_tasks) {
        if (task.id == id) {
            task.status = status;
            return true;
        }
    }
    return false;
}

std::optional<Task> TaskManager::findTask(int id) const
{
    for (const Task &task : m_tasks)
        if (task.id == id) return task;
    return std::nullopt;
}

QVector<Task> TaskManager::tasks() const { return m_tasks; }

QVector<Task> TaskManager::filteredTasks(const QString &query, int statusFilter) const
{
    QVector<Task> result;
    for (const Task &task : m_tasks) {
        const bool matchesText = query.trimmed().isEmpty()
            || task.title.contains(query, Qt::CaseInsensitive)
            || task.description.contains(query, Qt::CaseInsensitive);
        const bool matchesStatus = statusFilter == 0
            || (statusFilter == 1 && task.status == Task::Status::New)
            || (statusFilter == 2 && task.status == Task::Status::InProgress)
            || (statusFilter == 3 && task.status == Task::Status::Completed);
        if (matchesText && matchesStatus) result.push_back(task);
    }
    return result;
}

int TaskManager::totalCount() const { return m_tasks.size(); }

int TaskManager::completedCount() const
{
    return std::count_if(m_tasks.begin(), m_tasks.end(), [](const Task &task) {
        return task.status == Task::Status::Completed;
    });
}

int TaskManager::activeCount() const { return totalCount() - completedCount(); }

void TaskManager::replaceTasks(const QVector<Task> &tasks)
{
    m_tasks = tasks;
    m_nextId = 1;
    for (const Task &task : m_tasks) m_nextId = qMax(m_nextId, task.id + 1);
}
