cmake_minimum_required(VERSION 3.16)
project(Tetris LANGUAGES C)

find_package(SDL3 REQUIRED CONFIG)

if(WIN32)
    add_executable(yatc WIN32 main.c gameplay.c interface.c board.c tetromino.c)
    if(TARGET SDL3::SDL3-shared)
        add_custom_command(TARGET yatc POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                $<TARGET_FILE:SDL3::SDL3-shared>
                $<TARGET_FILE_DIR:yatc>
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "$<TARGET_FILE_DIR:SDL3::SDL3-shared>/libiconv-2.dll"
                $<TARGET_FILE_DIR:yatc>
        )
    endif()
else()
    add_executable(yatc main.c gameplay.c interface.c board.c tetromino.c)
endif()

target_compile_features(yatc PRIVATE c_std_11)
target_link_libraries(yatc PRIVATE SDL3::SDL3)

include(CTest)
if(BUILD_TESTING)
    add_executable(gameplay_tests tests/gameplay_tests.c gameplay.c interface.c board.c tetromino.c)
    target_compile_features(gameplay_tests PRIVATE c_std_11)
    target_include_directories(gameplay_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_link_libraries(gameplay_tests PRIVATE SDL3::SDL3)
    add_test(NAME gameplay COMMAND gameplay_tests)
endif()
