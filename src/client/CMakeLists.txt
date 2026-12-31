target_sources(dr_client PRIVATE client.cpp controls.cpp flight_meter.cpp lap_pilot.cpp mouse_motion.cpp notices.cpp
    player_settings.cpp scripted_input.cpp session.cpp tick_clock.cpp write_hud.cpp write_scene.cpp)
set(tests tests/controls_test.cpp tests/flight_meter_test.cpp tests/lap_pilot_test.cpp tests/mouse_motion_test.cpp
    tests/notices_test.cpp tests/player_settings_test.cpp tests/session_test.cpp tests/tick_clock_test.cpp)

if(WIN32)
    target_sources(dr_client PRIVATE device_input.cpp window.cpp)
    target_link_libraries(dr_client PRIVATE SDL3::SDL3)
    list(APPEND tests tests/device_input_test.cpp)
endif()
dr_module_tests(client ${tests})
