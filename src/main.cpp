#include "gui/mainwindow.h"
#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("TaskFlowProject"));
    QCoreApplication::setApplicationName(QStringLiteral("TaskFlow"));
    MainWindow window;
    window.show();
    return app.exec();
}
