#include "Application.h"

#include "Desktop/MainWindow.h"
#include "Support/Log.h"

#include <QApplication>

int app::run(int argc, char** argv)
{
    configureLog();

    // QApplication must outlive the window and its embedded Vulkan viewport.
    QApplication application(argc, argv);
    MainWindow window;

    QObject::connect(&application, &QApplication::aboutToQuit, [] {
        spdlog::info("Closing RadianceEngine");
    });

    window.show();
    return application.exec();
}
