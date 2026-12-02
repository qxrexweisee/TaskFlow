#include "gui/taskdialog.h"

#include <QComboBox>
#include <QDateEdit>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QMessageBox>
#include <QTextEdit>
#include <QVBoxLayout>

TaskDialog::TaskDialog(QWidget *parent) : QDialog(parent)
{
    setWindowTitle(QStringLiteral("Задача TaskFlow"));
    setMinimumWidth(460);
    setStyleSheet(R"(
        QDialog { background: #f7f8fc; }
        QLabel { color: #344158; font-weight: 600; }
        QLineEdit, QTextEdit, QComboBox, QDateEdit { background: white; border: 1px solid #dfe5ef; border-radius: 8px; padding: 9px; color: #263248; }
        QLineEdit:focus, QTextEdit:focus, QComboBox:focus, QDateEdit:focus { border: 1px solid #7095ed; }
        QPushButton { background: white; border: 1px solid #dfe5ef; border-radius: 8px; padding: 9px 16px; color: #43516a; font-weight: 600; }
        QPushButton:hover { background: #f0f4fc; }
    )");

    m_title = new QLineEdit(this);
    m_title->setPlaceholderText(QStringLiteral("Например, подготовить презентацию"));
    m_description = new QTextEdit(this);
    m_description->setPlaceholderText(QStringLiteral("Дополнительная информация..."));
    m_description->setFixedHeight(110);
    m_priority = new QComboBox(this);
    m_priority->addItems({QStringLiteral("Низкий"), QStringLiteral("Средний"), QStringLiteral("Высокий")});
    m_status = new QComboBox(this);
    m_status->addItems({QStringLiteral("Новая"), QStringLiteral("В процессе"), QStringLiteral("Выполнена")});
    m_dueDate = new QDateEdit(QDate::currentDate(), this);
    m_dueDate->setCalendarPopup(true);
    m_dueDate->setDisplayFormat(QStringLiteral("dd.MM.yyyy"));

    auto *form = new QFormLayout;
    form->setSpacing(12);
    form->setContentsMargins(18, 18, 18, 10);
    form->addRow(QStringLiteral("Название *"), m_title);
    form->addRow(QStringLiteral("Описание"), m_description);
    form->addRow(QStringLiteral("Приоритет"), m_priority);
    form->addRow(QStringLiteral("Статус"), m_status);
    form->addRow(QStringLiteral("Срок выполнения"), m_dueDate);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &TaskDialog::validateAndAccept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto *layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(buttons);
}

void TaskDialog::setTask(const Task &task)
{
    m_task = task;
    m_title->setText(task.title);
    m_description->setPlainText(task.description);
    m_priority->setCurrentIndex(task.priority == Task::Priority::Low ? 0
                                : task.priority == Task::Priority::Medium ? 1 : 2);
    m_status->setCurrentIndex(task.status == Task::Status::New ? 0
                              : task.status == Task::Status::InProgress ? 1 : 2);
    m_dueDate->setDate(task.dueDate.isValid() ? task.dueDate : QDate::currentDate());
}

Task TaskDialog::task() const
{
    Task result = m_task;
    result.title = m_title->text().trimmed();
    result.description = m_description->toPlainText().trimmed();
    result.priority = m_priority->currentIndex() == 0 ? Task::Priority::Low
        : m_priority->currentIndex() == 1 ? Task::Priority::Medium : Task::Priority::High;
    result.status = m_status->currentIndex() == 0 ? Task::Status::New
        : m_status->currentIndex() == 1 ? Task::Status::InProgress : Task::Status::Completed;
    result.dueDate = m_dueDate->date();
    return result;
}


void TaskDialog::validateAndAccept()
{
    if (m_title->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("Не заполнено название"),
                             QStringLiteral("Введите название задачи."));
        return;
    }
    accept();
}
