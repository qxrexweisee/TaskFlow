#include "models/task.h"

QString Task::priorityToString(Priority priority)
{
    switch (priority) {
    case Priority::Low: return QStringLiteral("Низкий");
    case Priority::Medium: return QStringLiteral("Средний");
    case Priority::High: return QStringLiteral("Высокий");
    }
    return QStringLiteral("Средний");
}

QString Task::statusToString(Status status)
{
    switch (status) {
    case Status::New: return QStringLiteral("Новая");
    case Status::InProgress: return QStringLiteral("В процессе");
    case Status::Completed: return QStringLiteral("Выполнена");
    }
    return QStringLiteral("Новая");
}
