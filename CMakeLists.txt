CMAKE_MINIMUM_REQUIRED(VERSION 3.1.15)
PROJECT(A8mini)

set(CMAKE_CXX_FLAGS "-lstdc++ -pthread" )
# set(CMAKE_BUILD_TYPE Release)
#set(CMAKE_BUILD_TYPE Debug)
# set(CMAKE_CXX_FLAGS "-std=c++17 -Wall")
# set(CMAKE_CXX_FLAGS_RELEASE  "-std=c++17 -O3")

find_package(yaml-cpp REQUIRED)
find_package(OpenCV REQUIRED)

IF(NOT WIN32)
    add_definitions(-Wno-format-extra-args)
    SET(SPECIAL_OS_LIBS "pthread" "X11")
ENDIF()

include_directories(include)
include_directories(${OpenCV_INCLUDE_DIRS})

FILE(GLOB_RECURSE SRC_FILES src/*.cpp)
FILE(GLOB_RECURSE HDR_FILES include/*.hpp)

add_executable(run main.cpp ${HDR_FILES} ${SRC_FILES})
add_definitions(-std=c++14 -O2)

target_link_libraries(run yaml-cpp ${OpenCV_LIBS})
