#pragma once

namespace app
{
    // The executable owns argument parsing and the lifetime of its services.
    int run(int argc, char** argv);
}
