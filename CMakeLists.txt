cmake_minimum_required(VERSION 3.16)
project(mini_matcher LANGUAGES CXX)

add_compile_options(-Wall -Wextra -Werror)

add_library(matching_rule STATIC src/matching_rule.cpp)
target_include_directories(matching_rule PUBLIC include)

add_executable(rule_test tests/matching_rule_test.cpp)
target_link_libraries(rule_test PRIVATE matching_rule)

enable_testing()
add_test(NAME matching_rule_test COMMAND rule_test)


add_library(slot_pool STATIC src/slot_pool.cpp)
target_include_directories(slot_pool PUBLIC include)
target_compile_features(slot_pool PUBLIC cxx_std_17)

add_executable(slot_pool_test tests/slot_pool_test.cpp)
target_link_libraries(slot_pool_test PRIVATE slot_pool)
add_test(NAME slot_pool_test COMMAND slot_pool_test)


add_library(order_pool STATIC src/order_pool.cpp)
target_link_libraries(order_pool PUBLIC slot_pool)

add_executable(order_pool_test tests/order_pool_test.cpp)
target_link_libraries(order_pool_test PRIVATE order_pool)
add_test(NAME order_pool_test COMMAND order_pool_test)

add_library(spsc_ring_buffer STATIC src/spsc_ring_buffer.cpp)
target_include_directories(spsc_ring_buffer PUBLIC include)
target_compile_features(spsc_ring_buffer PUBLIC cxx_std_17)

find_package(Threads REQUIRED)

add_executable(spsc_ring_buffer_test tests/spsc_ring_buffer_test.cpp)
target_link_libraries(spsc_ring_buffer_test PRIVATE spsc_ring_buffer Threads::Threads)
add_test(NAME spsc_ring_buffer_test COMMAND spsc_ring_buffer_test)



add_library(order_book STATIC src/order_book.cpp)
target_link_libraries(order_book PUBLIC order_pool)

add_executable(order_book_test tests/order_book_test.cpp)
target_link_libraries(order_book_test PRIVATE order_book)

add_test(NAME order_book_test COMMAND order_book_test)

add_library(matching_engine STATIC src/matching_engine.cpp)
target_link_libraries(matching_engine PUBLIC order_book matching_rule)

add_library(csv_parser STATIC src/csv_parser.cpp)
target_link_libraries(csv_parser PUBLIC matching_engine)

add_executable(replay apps/replay.cpp)

target_link_libraries(replay PRIVATE csv_parser matching_engine)