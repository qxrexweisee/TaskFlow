#pragma once

#include "models/task.h"
#include <QString>
#include <QVector>

class TaskStorage {
public:
    static bool save(const QString &filePath, const QVector<Task> &tasks, QString *error = nullptr);
    static QVector<Task> load(const QString &filePath, QString *error = nullptr);
};
