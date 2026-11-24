cmake_minimum_required(VERSION 3.16)

project(leitor_arquivo_txt C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_executable(leitor_arquivo_txt
    src/principal.c
    src/arquivo.c
    src/lexico.c
)

target_include_directories(leitor_arquivo_txt PRIVATE include)

if(MSVC)
    target_compile_options(leitor_arquivo_txt PRIVATE /W4)
else()
    target_compile_options(leitor_arquivo_txt PRIVATE -Wall -Wextra -Wpedantic)
endif()
