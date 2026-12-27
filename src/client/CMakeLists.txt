target_sources(dr_client PRIVATE scripted_input.cpp session.cpp tick_clock.cpp write_scene.cpp)
dr_module_tests(client tests/session_test.cpp tests/tick_clock_test.cpp)
