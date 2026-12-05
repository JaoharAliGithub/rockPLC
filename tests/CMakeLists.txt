add_executable(parser_test parser_test.cpp)
target_link_libraries(parser_test PRIVATE rockplc::lib)
rockplc_set_warnings(parser_test)
add_test(NAME parser_test COMMAND parser_test)

add_executable(linearize_test linearize_test.cpp)
target_link_libraries(linearize_test PRIVATE rockplc::lib)
rockplc_set_warnings(linearize_test)
add_test(NAME linearize_test COMMAND linearize_test)
