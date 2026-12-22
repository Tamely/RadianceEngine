-- Paths are absolute so each subproject can use the same public headers.
local root = path.getabsolute(_SCRIPT_DIR .. "/..")
local opt = (os.isdir("/opt/homebrew") and "/opt/homebrew" or "/usr/local") .. "/opt/"
local vendor = root .. "/vendor/"

local imgui = vendor .. "imgui/"
includedirs { imgui, imgui .. "backends" }

includedirs { opt .. "vulkan-headers/include" }
includedirs { vendor .. "vk-bootstrap/src" }
includedirs { vendor .. "spdlog/include" }
includedirs { vendor .. "json/single_include" }
includedirs { vendor .. "glm" }
includedirs { vendor .. "stb" }

-- Only final executables need the native libraries and third-party implementations.
function UseDependencies()
    local qt = opt .. "qtbase/"

    includedirs {
        qt .. "include",
        qt .. "include/QtWidgets",
        qt .. "include/QtGui",
        qt .. "include/QtCore"
    }

    buildoptions { "-F" .. qt .. "lib" }
    defines { "QT_NO_KEYWORDS" }

    linkoptions {
        "-F" .. qt .. "lib",
        "-Wl,-rpath," .. qt .. "lib",
        "-framework QtWidgets",
        "-framework QtGui",
        "-framework QtCore"
    }

    libdirs { opt .. "vulkan-loader/lib" }
    links { "vulkan" }
    linkoptions { "-Wl,-rpath," .. opt .. "vulkan-loader/lib" }

    files { vendor .. "vk-bootstrap/src/VkBootstrap.cpp" }

    -- The Qt viewport supplies platform input for the ImGui Vulkan backend.
    files {
        imgui .. "imgui*.cpp",
        imgui .. "backends/imgui_impl_vulkan.cpp",
    }
end
