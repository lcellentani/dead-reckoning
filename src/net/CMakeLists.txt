target_sources(dr_net PRIVATE byte_stream.cpp fake_link.cpp messages.cpp udp_link.cpp)
target_link_libraries(dr_net PRIVATE enet)
dr_module_tests(net tests/fake_link_test.cpp tests/messages_test.cpp tests/udp_link_test.cpp)
