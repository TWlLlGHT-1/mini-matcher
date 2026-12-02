cmake_minimum_required(VERSION 3.16)
project(mini_matcher LANGUAGES CXX)

add_compile_options(-Wall -Wextra -Werror)

add_library(matching_rule STATIC src/matching_rule.cpp)
target_include_directories(matching_rule PUBLIC include)

add_executable(rule_test tests/matching_rule_test.cpp)
target_link_libraries(rule_test PRIVATE matching_rule)

enable_testing()
add_test(NAME matching_rule_test COMMAND rule_test)
