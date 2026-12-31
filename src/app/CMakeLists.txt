target_sources(dr_app PRIVATE local_game.cpp remote_game.cpp)
dr_module_tests(app tests/local_game_test.cpp tests/remote_game_test.cpp)

add_executable(dead_reckoning_server dedicated_server.cpp)
target_link_libraries(dead_reckoning_server PRIVATE dr_options dr_server dr_net dr_sim dr_world)

if(WIN32)
    add_executable(dead_reckoning dead_reckoning.cpp)
    target_link_libraries(dead_reckoning
        PRIVATE dr_options dr_app dr_client dr_server dr_render dr_scene dr_net dr_sim dr_world)

    add_test(NAME level_has_no_holes COMMAND dead_reckoning --check-holes)
    set_tests_properties(level_has_no_holes PROPERTIES TIMEOUT 120)

    # Flies the script while Direct3D checks every call, and fails on any warning. The renderer only turns the checks
    # on in debug builds, and SDL only prints what they find when SDL_LOGGING asks for it.
    if(CMAKE_BUILD_TYPE STREQUAL "Debug")
        add_test(NAME direct3d_validation COMMAND dead_reckoning --screenshot direct3d_validation.png)
        set_tests_properties(direct3d_validation PROPERTIES
            ENVIRONMENT "SDL_LOGGING=gpu=verbose"
            TIMEOUT 60
            # Without this, a computer that lacks the Direct3D debug layer would pass without checking anything.
            PASS_REGULAR_EXPRESSION "Validation layers enabled"
            # CTest ignores the exit code once PASS_REGULAR_EXPRESSION is set. "dead_reckoning:" starts our own errors.
            FAIL_REGULAR_EXPRESSION "D3D12 (WARNING|ERROR|CORRUPTION)|dead_reckoning:")
    endif()
endif()
