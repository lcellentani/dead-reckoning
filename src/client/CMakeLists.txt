target_sources(dr_client PRIVATE mouse_motion.cpp scripted_input.cpp session.cpp tick_clock.cpp write_scene.cpp)
dr_module_tests(client tests/mouse_motion_test.cpp tests/session_test.cpp tests/tick_clock_test.cpp)

if(WIN32)
    target_sources(dr_client PRIVATE device_input.cpp window.cpp)
    target_link_libraries(dr_client PRIVATE SDL3::SDL3)
endif()
