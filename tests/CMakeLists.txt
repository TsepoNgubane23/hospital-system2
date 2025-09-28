add_executable(banking_tests test_accounts.cpp)
target_include_directories(banking_tests PRIVATE ${CMAKE_SOURCE_DIR}/include)
target_link_libraries(banking_tests PRIVATE banking_lib)

add_test(NAME banking_tests COMMAND banking_tests)
