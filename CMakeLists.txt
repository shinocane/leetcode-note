cmake_minimum_required(VERSION 3.16)

project(leetcode_note LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(leetcode-note leetcode-note.cpp)
add_executable(leetcode-note-gui WIN32 leetcode-note-gui.cpp)
target_link_libraries(leetcode-note-gui PRIVATE comctl32)
