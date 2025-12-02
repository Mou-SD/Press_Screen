cmake_minimum_required (VERSION 3.8)

project ("Press_screen_test")

message(STATUS "########## Press_screen_test ##########")

add_compile_definitions(LINUX)


set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Wall -Werror=return-type  -Wno-unused-but-set-variable -Wno-unused-variable -O0")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Werror=return-type -Wno-unused-but-set-variable -Wno-unused-variable -O0") 

add_subdirectory ("core")
add_subdirectory ("comm")

add_subdirectory ("Press")


