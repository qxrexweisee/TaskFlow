#include "core/task_manager.h"
#include <iostream>

namespace {
int failures = 0;
void check(bool condition, const char *name)
{
    if (condition) std::cout << "[PASS] " << name << '\n';
    else { std::cout << "[FAIL] " << name << '\n'; ++failures; }
}
}

int main()
{
    TaskManager manager;
    Task first;
    first.title = QStringLiteral("Подготовить проект");
    const int id = manager.addTask(first);
    check(id > 0 && manager.totalCount() == 1, "Добавление задачи");
    check(manager.findTask(id).has_value(), "Поиск задачи по ID");
    check(manager.setStatus(id, Task::Status::Completed), "Изменение статуса");
    check(manager.completedCount() == 1 && manager.activeCount() == 0, "Подсчёт статистики");

    Task second;
    second.title = QStringLiteral("Купить продукты");
    manager.addTask(second);
    check(manager.filteredTasks(QStringLiteral("проект")).size() == 1, "Поиск по названию");
    check(manager.filteredTasks(QString(), 3).size() == 1, "Фильтрация по статусу");
    check(manager.removeTask(id) && manager.totalCount() == 1, "Удаление задачи");

    std::cout << "\nРезультат: " << (7 - failures) << "/7 тестов пройдено.\n";
    return failures == 0 ? 0 : 1;
}
