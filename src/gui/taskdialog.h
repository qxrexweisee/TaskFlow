#pragma once

#include "models/task.h"
#include <QDialog>

class QLineEdit;
class QTextEdit;
class QComboBox;
class QDateEdit;

class TaskDialog : public QDialog {
    Q_OBJECT

public:
    explicit TaskDialog(QWidget *parent = nullptr);
    void setTask(const Task &task);
    Task task() const;

private:
    QLineEdit *m_title;
    QTextEdit *m_description;
    QComboBox *m_priority;
    QComboBox *m_status;
    QDateEdit *m_dueDate;
    Task m_task;

private slots:
    void validateAndAccept();
};
