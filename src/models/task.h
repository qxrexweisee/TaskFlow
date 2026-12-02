#pragma once

#include <QDate>
#include <QString>

struct Task {
    enum class Priority { Low, Medium, High };
    enum class Status { New, InProgress, Completed };

    int id = -1;
    QString title;
    QString description;
    Priority priority = Priority::Medium;
    Status status = Status::New;
    QDate dueDate;

    static QString priorityToString(Priority priority);
    static QString statusToString(Status status);
};
