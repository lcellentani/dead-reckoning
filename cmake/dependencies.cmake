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
