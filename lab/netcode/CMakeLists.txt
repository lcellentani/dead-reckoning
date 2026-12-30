# The netcode lab: a small program for learning, next to the game and not part of it. It may use the game's modules, but
# none of them may use it. What needs no window is a library, so that it is also tested on Linux.
add_library(netcode_lab_core STATIC client.cpp dots.cpp interpolate.cpp lab.cpp messages.cpp reconcile.cpp remote_player.cpp server.cpp)
target_include_directories(netcode_lab_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(netcode_lab_core PUBLIC dr_net dr_sim PRIVATE dr_options)

add_executable(netcode_lab_tests tests/interpolate_test.cpp tests/lab_test.cpp tests/messages_test.cpp tests/prediction_test.cpp tests/reconcile_test.cpp)
target_link_libraries(netcode_lab_tests PRIVATE dr_options netcode_lab_core doctest::doctest_with_main)
add_test(NAME netcode_lab COMMAND netcode_lab_tests)

if(WIN32)
    add_executable(netcode_lab netcode_lab.cpp draw_lab.cpp)
    # dr_client only for its TickClock.
    target_link_libraries(netcode_lab PRIVATE dr_options netcode_lab_core dr_client imgui SDL3::SDL3)
endif()
