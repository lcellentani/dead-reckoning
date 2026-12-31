target_sources(dr_net PRIVATE byte_stream.cpp fake_link.cpp messages.cpp udp_link.cpp)

# See net/game_version.h.
set(src ${PROJECT_SOURCE_DIR}/src)
file(GLOB_RECURSE versioned_files CONFIGURE_DEPENDS
    ${src}/world/*.h ${src}/world/*.cpp ${src}/sim/*.h ${src}/sim/*.cpp
    ${src}/net/*.h ${src}/net/*.cpp ${src}/server/*.h ${src}/server/*.cpp)
list(FILTER versioned_files EXCLUDE REGEX "/tests/")
add_custom_command(
    OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/game_version.cpp
    COMMAND ${CMAKE_COMMAND} "-DFILES=${versioned_files}" -DOUTPUT=${CMAKE_CURRENT_BINARY_DIR}/game_version.cpp
        -P ${PROJECT_SOURCE_DIR}/cmake/game_version.cmake
    DEPENDS ${versioned_files} ${PROJECT_SOURCE_DIR}/cmake/game_version.cmake
    COMMENT "Working out the game version"
    VERBATIM)
# dr_net is declared in another folder, so it needs a target to know that this file gets made.
add_custom_target(dr_game_version DEPENDS ${CMAKE_CURRENT_BINARY_DIR}/game_version.cpp)
add_dependencies(dr_net dr_game_version)
target_sources(dr_net PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/game_version.cpp)

target_link_libraries(dr_net PRIVATE enet)
dr_module_tests(net tests/fake_link_test.cpp tests/messages_test.cpp tests/udp_link_test.cpp)
