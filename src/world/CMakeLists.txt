target_sources(dr_world PRIVATE collision.cpp level.cpp level_builder.cpp test_level.cpp)
dr_module_tests(world tests/collision_test.cpp tests/level_builder_test.cpp tests/test_level_test.cpp)
