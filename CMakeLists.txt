cmake_minimum_required(VERSION 3.16)

project(KursovRabotaTheme9 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(KursovRabotaTheme9
    Metering.cpp
    NoiseNorms.cpp
    observer.cpp
    ConsoleUI.cpp
    Sensor.cpp
    City.cpp
    NoiseModel.cpp
    Monitoring.cpp
    main.cpp
)

target_compile_options(KursovRabotaTheme9 PRIVATE -Wall -Wextra -Wpedantic)

install(TARGETS KursovRabotaTheme9 RUNTIME DESTINATION bin)
