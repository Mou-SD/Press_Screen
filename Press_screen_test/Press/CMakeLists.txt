cmake_minimum_required (VERSION 3.8)
set(PROJECT_NAME Press)
set(PROJECT_VERSION "1.0.0" CACHE STRING "默认版本号")
project (${PROJECT_NAME} LANGUAGES CXX C)

include_directories(. ./TEST ../Lib)

aux_source_directory(. DIR_SRCS)

add_executable(${PROJECT_NAME} ${DIR_SRCS} PressTest.cc ./TEST/NET_C.c ./TEST/USB1.cc  ./TEST/RTC.cc ./TEST/USB2.cc ./TEST/MIPI.c)


target_link_libraries(${PROJECT_NAME} Core  Comm)


install(CODE "MESSAGE(\"Press exe install message.\")")


