cmake_minimum_required(VERSION 3.16)

project(leitor_arquivo_txt C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_executable(leitor_arquivo_txt
    src/principal.c
    src/arquivo.c
    src/lexico.c
    src/sintatico.c
    src/semantico.c
)

target_include_directories(leitor_arquivo_txt PRIVATE include)

if(MSVC)
    target_compile_options(leitor_arquivo_txt PRIVATE /W4)
else()
    target_compile_options(leitor_arquivo_txt PRIVATE -Wall -Wextra -Wpedantic)
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(teste_sintatico
        tests/teste_sintatico.c
        src/lexico.c
        src/sintatico.c
    )
    target_include_directories(teste_sintatico PRIVATE include)
    add_test(NAME sintatico_api COMMAND teste_sintatico
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/conformidade/unidade_valida.dart"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/conformidade/unidade_invalida.dart")
    add_executable(teste_semantico
        tests/teste_semantico.c
        src/lexico.c
        src/sintatico.c
        src/semantico.c
    )
    target_include_directories(teste_semantico PRIVATE include)
    if(MSVC)
        target_compile_options(teste_semantico PRIVATE /W4)
    else()
        target_compile_options(teste_semantico PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME semantico_api COMMAND teste_semantico)
    add_test(NAME sintatico_cli COMMAND ${CMAKE_COMMAND}
        -DPROGRAMA=$<TARGET_FILE:leitor_arquivo_txt>
        -DPASTA=${CMAKE_CURRENT_BINARY_DIR}
        -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/teste_cli.cmake)
endif()
