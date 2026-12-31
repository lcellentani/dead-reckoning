target_sources(dr_sim PRIVATE flight.cpp spawn.cpp step.cpp wall_hit.cpp)
dr_module_tests(sim tests/flight_test.cpp tests/lap_test.cpp tests/spawn_test.cpp tests/step_test.cpp tests/wall_hit_test.cpp)
