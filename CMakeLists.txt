cmake_minimum_required(VERSION 3.20)
project(MotorGrafico C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# El ejecutable queda en bin/ (igual que antes, para no tocar launch.json)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/bin)

# Todos los .cpp y .c de src/ (CONFIGURE_DEPENDS detecta archivos nuevos)
file(GLOB FUENTES CONFIGURE_DEPENDS
    ${CMAKE_SOURCE_DIR}/src/*.cpp
    ${CMAKE_SOURCE_DIR}/src/*.c
)

add_executable(motor ${FUENTES})
set_target_properties(motor PROPERTIES OUTPUT_NAME main)

# Equivale a -Iinclude
target_include_directories(motor PRIVATE ${CMAKE_SOURCE_DIR}/include)

# Equivale a -lglfw3 y -lopenal
find_package(glfw3 REQUIRED)
find_package(OpenAL REQUIRED)
target_link_libraries(motor PRIVATE glfw OpenAL::OpenAL)
