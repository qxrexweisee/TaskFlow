#include "storage/task_storage.h"
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

namespace {
QString priorityName(Task::Priority value) { return Task::priorityToString(value); }
QString statusName(Task::Status value) { return Task::statusToString(value); }

Task::Priority parsePriority(const QString &value)
{
    if (value == QStringLiteral("Высокий")) return Task::Priority::High;
    if (value == QStringLiteral("Низкий")) return Task::Priority::Low;
    return Task::Priority::Medium;
}

Task::Status parseStatus(const QString &value)
{
    if (value == QStringLiteral("В процессе")) return Task::Status::InProgress;
    if (value == QStringLiteral("Выполнена")) return Task::Status::Completed;
    return Task::Status::New;
}
}

bool TaskStorage::save(const QString &filePath, const QVector<Task> &tasks, QString *error)
{
    QJsonArray array;
    for (const Task &task : tasks) {
        QJsonObject object;
        object[QStringLiteral("id")] = task.id;
        object[QStringLiteral("title")] = task.title;
        object[QStringLiteral("description")] = task.description;
        object[QStringLiteral("priority")] = priorityName(task.priority);
        object[QStringLiteral("status")] = statusName(task.status);
        object[QStringLiteral("dueDate")] = task.dueDate.isValid()
            ? task.dueDate.toString(Qt::ISODate) : QString();
        array.append(object);
    }

    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        if (error) *error = file.errorString();
        return false;
    }
    file.write(QJsonDocument(array).toJson(QJsonDocument::Indented));
    return true;
}

QVector<Task> TaskStorage::load(const QString &filePath, QString *error)
{
    QFile file(filePath);
    if (!file.exists()) return {};
    if (!file.open(QIODevice::ReadOnly)) {
        if (error) *error = file.errorString();
        return {};
    }

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isArray()) {
        if (error) *error = QStringLiteral("Файл задач повреждён или имеет неверный формат.");
        return {};
    }

    QVector<Task> result;
    for (const QJsonValue &value : document.array()) {
        if (!value.isObject()) continue;
        const QJsonObject object = value.toObject();
        Task task;
        task.id = object.value(QStringLiteral("id")).toInt(-1);
        task.title = object.value(QStringLiteral("title")).toString();
        task.description = object.value(QStringLiteral("description")).toString();
        task.priority = parsePriority(object.value(QStringLiteral("priority")).toString());
        task.status = parseStatus(object.value(QStringLiteral("status")).toString());
        task.dueDate = QDate::fromString(object.value(QStringLiteral("dueDate")).toString(), Qt::ISODate);
        if (task.id >= 0 && !task.title.trimmed().isEmpty()) result.push_back(task);
    }
    return result;
}
