# Third-party libraries, at pinned versions. Adding one needs an entry in docs/DECISIONS.md first.
# SYSTEM keeps their warnings out of our build, where warnings are errors.
include(FetchContent)

FetchContent_Declare(glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG 1.0.3
    GIT_SHALLOW TRUE
    SYSTEM EXCLUDE_FROM_ALL)
FetchContent_Declare(doctest
    GIT_REPOSITORY https://github.com/doctest/doctest.git
    GIT_TAG v2.5.3
    GIT_SHALLOW TRUE
    SYSTEM EXCLUDE_FROM_ALL)
FetchContent_Declare(enet
    GIT_REPOSITORY https://github.com/lsalzman/enet.git
    GIT_TAG v1.3.18
    GIT_SHALLOW TRUE
    SYSTEM EXCLUDE_FROM_ALL)
FetchContent_MakeAvailable(glm doctest enet)
# Its own CMake files leave these to whoever uses it.
target_include_directories(enet SYSTEM INTERFACE ${enet_SOURCE_DIR}/include)
if(WIN32)
    target_link_libraries(enet INTERFACE winmm ws2_32)
endif()
if(DR_SANITIZE MATCHES "undefined")
    # ENet is old C, with habits that these checks report but that do no harm: it finds the offset of a field through a
    # null pointer, and shifts a bit into the sign. The address sanitizer stays on, so a real bad access still shows.
    target_compile_options(enet PRIVATE -fno-sanitize=undefined)
endif()

if(WIN32)
    # Static, so the game is one .exe with no DLL to copy next to it.
    set(SDL_STATIC ON)
    set(SDL_SHARED OFF)
    FetchContent_Declare(SDL3
        GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
        GIT_TAG release-3.4.22
        GIT_SHALLOW TRUE
        SYSTEM EXCLUDE_FROM_ALL)
    FetchContent_MakeAvailable(SDL3)

    # Has no CMake files of its own.
    FetchContent_Declare(imgui
        GIT_REPOSITORY https://github.com/ocornut/imgui.git
        GIT_TAG v1.93.1
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(imgui)
    add_library(imgui STATIC
        ${imgui_SOURCE_DIR}/imgui.cpp
        ${imgui_SOURCE_DIR}/imgui_draw.cpp
        ${imgui_SOURCE_DIR}/imgui_tables.cpp
        ${imgui_SOURCE_DIR}/imgui_widgets.cpp
        # The game draws through SDL's GPU API. The netcode lab uses the other two: a mouse for its sliders, and SDL's
        # simple 2D renderer.
        ${imgui_SOURCE_DIR}/backends/imgui_impl_sdlgpu3.cpp
        ${imgui_SOURCE_DIR}/backends/imgui_impl_sdl3.cpp
        ${imgui_SOURCE_DIR}/backends/imgui_impl_sdlrenderer3.cpp)
    target_include_directories(imgui SYSTEM PUBLIC ${imgui_SOURCE_DIR} ${imgui_SOURCE_DIR}/backends)
    target_link_libraries(imgui PUBLIC SDL3::SDL3)
endif()
