target_sources(dr_app PRIVATE local_game.cpp)
dr_module_tests(app tests/local_game_test.cpp)

if(WIN32)
    add_executable(dead_reckoning dead_reckoning.cpp)
    target_link_libraries(dead_reckoning
        PRIVATE dr_options dr_app dr_client dr_server dr_render dr_scene dr_net dr_sim dr_world)
endif()
