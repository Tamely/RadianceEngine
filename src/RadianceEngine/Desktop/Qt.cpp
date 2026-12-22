#include "Qt.h"
#include "MainWindow.h"

#include <QApplication>

int app::runQt(int argc, char** argv)
{
    // QApplication must outlive every widget.
    QApplication application(argc, argv);

    MainWindow window;
    window.show();

    return application.exec();
}
