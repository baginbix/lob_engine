cmake_minimum_required(VERSION 3.20)
project(LOB-Engine LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
# add_compile_options(-O3 -march=native)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

option(ENABLE_TSAN "Enable ThreadSanitizer for concurrent testing" OFF)

find_package(Threads REQUIRED)

add_library(lob_core STATIC 
        src/itch_parser.cpp
        src/order_book.cpp
        include/lobs/ring_buffer.hpp
        include/lobs/types.hpp 
)
target_include_directories(lob_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(lob_core INTERFACE Threads::Threads)

if(MSVC)
    string(REGEX REPLACE "/RTC[1csu]+" "" CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG}")
    target_compile_options(lob_core INTERFACE
        /W4 /permissive-
        $<$<CONFIG:Release>:/O2 /arch:AVX2 /DNDEBUG>
        $<$<CONFIG:Debug>:/fsanitize=address;/Zi>
    )

    target_link_options(lob_core INTERFACE 
        $<$<CONFIG:Debug>:/INCREMENTAL:NO>
    )
    get_filename_component(MSVC_BIN_DIR "${CMAKE_CXX_COMPILER}" DIRECTORY)
    file(GLOB ASAN_DLLS "${MSVC_BIN_DIR}/clang_rt.asan*.dll")
else()
    target_compile_options(lob_core INTERFACE
        -Wall -Wextra -Wpedantic
        $<$<CONFIG:Release>:-O3 -march=native -DNDEBUG>
        $<$<CONFIG:RelWithDebInfo>:-O3 -march=native -g>
    )
    if(ENABLE_TSAN)
        target_compile_options(lob_core INTERFACE -fsanitize=thread -g -fno-omit-frame-pointer)
        target_link_options(lob_core INTERFACE -fsanitize=thread)
    else()
        target_compile_options(lob_core INTERFACE
            $<$<CONFIG:Debug>:-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer>
        )
        target_link_options(lob_core INTERFACE
            $<$<CONFIG:Debug>:-fsanitize=address,undefined>
        )
    endif()
endif()

Include(FetchContent)

add_executable(lob_engine    
    src/main.cpp
)
target_link_libraries(lob_engine PRIVATE lob_core)

FetchContent_Declare(
  Catch2
  GIT_REPOSITORY https://github.com/catchorg/Catch2.git
  GIT_TAG        v3.8.1 # or a later release
)

FetchContent_MakeAvailable(Catch2)

enable_testing()
add_executable(lob_tests
    tests/test_matching.cpp
    tests/test_order_book.cpp
)

target_link_libraries(lob_tests PRIVATE lob_core Catch2::Catch2WithMain)

if(MSVC AND ASAN_DLLS)
    foreach(target_name lob_engine lob_tests)
        add_custom_command(TARGET ${target_name} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E $<IF:$<CONFIG:Debug>,copy_if_different,true>
                ${ASAN_DLLS} $<TARGET_FILE_DIR:${target_name}>
            VERBATIM
        )
    endforeach()
endif()

include(Catch)
catch_discover_tests(lob_tests)
