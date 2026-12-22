#include "Qt.h"
#include "MainWindow.h"
#include "Support/Log.h"

#include <QApplication>
#include <QCoreApplication>

int app::runQt(int argc, char** argv)
{
    // QApplication must outlive every widget.
    QApplication application(argc, argv);

    MainWindow window;
    window.show();

    configureLog();

    QObject::connect(&application, &QCoreApplication::aboutToQuit, []() {
        spdlog::warn("Quitting!!!");
    });

    return application.exec();
}
