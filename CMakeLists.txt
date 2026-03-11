cmake_minimum_required(VERSION 3.26)
project(gstreamtest)

set(CMAKE_CXX_STANDARD 17)

find_package(PkgConfig REQUIRED)
pkg_check_modules(GST REQUIRED gstreamer-1.0)

add_executable(gstreamtest main.cpp)
target_include_directories(gstreamtest PRIVATE ${GST_INCLUDE_DIRS})
target_link_libraries(gstreamtest ${GST_LIBRARIES})
