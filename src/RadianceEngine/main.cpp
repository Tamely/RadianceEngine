#include "Application.h"

#include <exception>
#include <iostream>

int main(int argc, char** argv)
{
    try
    {
        return app::run(argc, argv);
    }
    catch (const std::exception& error)
    {
        std::cerr << "RadianceEngine failed to start or run. " << error.what() << '\n';
        return 1;
    }
}
