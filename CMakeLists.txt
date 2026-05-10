cmake_minimum_required(VERSION 3.20)
project(SCEND C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

if(MSVC)
    add_compile_options(/W3)
else()
    add_compile_options(-Wall -Wextra -Wno-unused-parameter)
endif()

add_executable(${PROJECT_NAME}
    main.c
    algoTEA/ttea.c
    algoSalsa/salsa20.c
    algoRSA/rsa.c
    algoRSA/maths.c
)

target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}/algoTEA
    ${CMAKE_SOURCE_DIR}/algoSalsa
    ${CMAKE_SOURCE_DIR}/algoRSA
)
