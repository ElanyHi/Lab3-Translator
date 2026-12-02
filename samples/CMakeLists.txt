include_directories(../include)
add_executable(sample_translator sample_translator.cpp)

add_executable(win_translator WIN32 win_translator.cpp)
target_include_directories(win_translator PRIVATE ${CMAKE_SOURCE_DIR}/include)