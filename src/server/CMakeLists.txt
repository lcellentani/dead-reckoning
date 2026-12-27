target_sources(dr_server PRIVATE server.cpp)
dr_module_tests(server tests/server_test.cpp)
