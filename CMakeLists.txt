cmake_minimum_required(VERSION 3.10.0)
cmake_policy(SET CMP0167 NEW)
project(aocbridge VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)

find_package(PkgConfig REQUIRED)

# cli11 (command line argument parsing)
pkg_check_modules(CLI11 REQUIRED IMPORTED_TARGET CLI11)
list(APPEND LIBRARIES PkgConfig::CLI11)

# Boost::lockfree (lock-free data structures)
find_package(Boost REQUIRED)
list(APPEND LIBRARIES Boost::headers)

# libsbc (SBC encoding)
pkg_check_modules(sbc REQUIRED IMPORTED_TARGET sbc)
list(APPEND LIBRARIES PkgConfig::sbc)

# libserialport (cross-platform serial port library)
pkg_check_modules(SERIALPORT REQUIRED IMPORTED_TARGET libserialport)
list(APPEND LIBRARIES PkgConfig::SERIALPORT)

# PortAudio (cross-platform audio I/O)
pkg_check_modules(PORTAUDIO REQUIRED IMPORTED_TARGET portaudio-2.0)
list(APPEND LIBRARIES PkgConfig::PORTAUDIO)

# Source files
file(GLOB_RECURSE SOURCES "src/*.cpp")

add_executable(aocbridge ${SOURCES})
target_link_libraries(aocbridge PRIVATE ${LIBRARIES})

