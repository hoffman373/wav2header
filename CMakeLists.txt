cmake_minimum_required(VERSION 3.16)
project(wav2header VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(PkgConfig REQUIRED)
pkg_check_modules(SAMPLERATE REQUIRED samplerate)

add_executable(wav2header
    src/main.cpp
    src/wav_converter.cpp
)

target_include_directories(wav2header
    PRIVATE
    include
    ${SAMPLERATE_INCLUDE_DIRS}
)

target_link_libraries(wav2header
    PRIVATE
    ${SAMPLERATE_LIBRARIES}
)

target_compile_options(wav2header
    PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)
