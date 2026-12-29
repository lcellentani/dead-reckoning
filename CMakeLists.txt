cmake_minimum_required(VERSION 3.28)
project(dead_reckoning LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
# We use headers, not C++20 modules. Looking for modules in every file would only slow the build down.
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
# All programs end up directly in build/<preset>/.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})

# Set by the linux-asan and linux-tsan presets, for example "address,undefined".
set(DR_SANITIZE "" CACHE STRING "Sanitizers to build with, as given to -fsanitize=")
if(DR_SANITIZE)
    add_compile_options(-fsanitize=${DR_SANITIZE} -fno-sanitize-recover=all -fno-omit-frame-pointer)
    add_link_options(-fsanitize=${DR_SANITIZE})
endif()

enable_testing()
include(cmake/dependencies.cmake)
include(cmake/dr_module.cmake)

# The dependency rule from docs/ARCHITECTURE.md. This block is the only place it is written in the build.
# A module can include the headers of the modules it USES and no others.
dr_module(world)
dr_module(scene)
dr_module(sim    USES world)
dr_module(net    USES sim)
dr_module(server USES net sim world)
if(WIN32)
    dr_module(render USES scene world)
    dr_module(client USES render scene net sim world)
    dr_module(app    USES client server render scene net sim world)
else()
    # Linux is headless: no `render`, no SDL, and `client` and `app` without their window. See decision 15.
    dr_module(client USES scene net sim world)
    dr_module(app    USES client server scene net sim world)
endif()

# Not a module: nothing above may use it.
add_subdirectory(lab/netcode)
