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
FetchContent_MakeAvailable(glm doctest)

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
endif()
