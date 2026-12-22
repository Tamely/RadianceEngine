#include "Application.h"

#include "Scene.h"
#include "Desktop/Qt.h"
#include "Support/Log.h"

#include <string_view>

int app::run(int argc, char** argv)
{
    configureLog();

    // The first argument selects a starter. Change the default here.
    const std::string_view mode = argc > 1 ? argv[1] : "vulkan";

    if (mode == "qt")
        return runQt(argc, argv);

    return runScene(mode, argv[0]);
}
