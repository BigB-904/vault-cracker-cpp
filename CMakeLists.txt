cmake_minimum_required(VERSION 3.14)
project(vault_cracker LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MSVC)
    add_compile_options(/W4 /utf-8)
else()
    add_compile_options(-Wall -Wextra -pedantic)
endif()

# Game rules, shared by the game and the tests
add_library(vault_core src/Code.cpp)
target_include_directories(vault_core PUBLIC src)

add_executable(vault-cracker src/main.cpp src/Terminal.cpp)
target_link_libraries(vault-cracker PRIVATE vault_core)

enable_testing()
add_executable(run_tests tests/tests.cpp)
target_link_libraries(run_tests PRIVATE vault_core)
add_test(NAME unit_tests COMMAND run_tests)
