target_sources(dr_sim PRIVATE step.cpp spawn.cpp)
dr_module_tests(sim tests/step_test.cpp)
