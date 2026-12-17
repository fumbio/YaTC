cmake_minimum_required(VERSION 3.16)
project(Tetris LANGUAGES C)

find_package(SDL3 REQUIRED CONFIG)

add_executable(tetris main.c gameplay.c interface.c board.c tetromino.c)
target_compile_features(tetris PRIVATE c_std_11)
target_link_libraries(tetris PRIVATE SDL3::SDL3)

include(CTest)
if(BUILD_TESTING)
    add_executable(gameplay_tests tests/gameplay_tests.c gameplay.c interface.c board.c tetromino.c)
    target_compile_features(gameplay_tests PRIVATE c_std_11)
    target_include_directories(gameplay_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_link_libraries(gameplay_tests PRIVATE SDL3::SDL3)
    add_test(NAME gameplay COMMAND gameplay_tests)
endif()
