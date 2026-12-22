#pragma once

#include <spdlog/spdlog.h>

namespace app
{
    // Configure once at startup. Call spdlog::info("Loaded {}", path) where needed.
    inline void configureLog()
    {
        spdlog::set_pattern("[%T] [%^%l%$] %v");

#ifdef DEBUG
        spdlog::set_level(spdlog::level::debug);
#else
        spdlog::set_level(spdlog::level::info);
#endif
    }
}
