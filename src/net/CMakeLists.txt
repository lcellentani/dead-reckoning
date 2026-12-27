target_sources(dr_net PRIVATE byte_stream.cpp fake_link.cpp messages.cpp)
dr_module_tests(net tests/fake_link_test.cpp tests/messages_test.cpp)
