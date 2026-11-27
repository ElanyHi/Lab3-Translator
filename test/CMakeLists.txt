include_directories(../gtest)
include_directories(../include)

set(TEST_FILES
    test_main.cpp
    test_translator.cpp
)

add_executable(tests ${TEST_FILES})
target_link_libraries(tests gtest)

add_test(NAME AllTests COMMAND tests)