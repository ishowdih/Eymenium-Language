cmake_minimum_required(VERSION 3.10)

project(eymenium
    VERSION 1.0.0
    DESCRIPTION "Eymenium language interpreter"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(eym
    main.cpp
    lexer.cpp
    parser.cpp
    interpreter.cpp
    builtins.cpp
)

target_include_directories(eym PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

if(MSVC)
    target_compile_options(eym PRIVATE /O2 /W3 /EHsc)
else()
    target_compile_options(eym PRIVATE -O2 -Wall)
endif()

install(TARGETS eym RUNTIME DESTINATION bin)
