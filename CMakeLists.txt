cmake_minimum_required(VERSION 3.16)
project(PageForgeLite VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(ENABLE_ASAN "Enable AddressSanitizer (Linux/macOS/Clang/GCC)" OFF)
option(BUILD_TESTS "Build GoogleTest unit tests" ON)

# Compiler warnings
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wpedantic)
elseif(MSVC)
    add_compile_options(/W4)
endif()

# AddressSanitizer support
if(ENABLE_ASAN)
    if(MINGW)
        message(WARNING "AddressSanitizer is not bundled with MinGW GCC on Windows; skipping -fsanitize=address.")
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        add_compile_options(-fsanitize=address -fno-omit-frame-pointer -g)
        add_link_options(-fsanitize=address)
    elseif(MSVC)
        add_compile_options(/fsanitize=address)
    endif()
endif()

# Collect implemented core library sources incrementally as modules land
set(CORE_CANDIDATE_SOURCES
    src/trace_reader.cpp
    src/buffer_pool.cpp
    src/lru_policy.cpp
    src/lru2_policy.cpp
    src/clock_policy.cpp
    src/arc_policy.cpp
    src/extendible_hash.cpp
    src/bplus_tree.cpp
)

set(CORE_SOURCES "")
foreach(src_file ${CORE_CANDIDATE_SOURCES})
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${src_file}")
        list(APPEND CORE_SOURCES "${src_file}")
    endif()
endforeach()

if(CORE_SOURCES)
    add_library(pageforge_core STATIC ${CORE_SOURCES})
    target_include_directories(pageforge_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
endif()

# Buffer pool simulator CLI (./sim) — owned by Misbah
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/src/sim_main.cpp" AND TARGET pageforge_core)
    add_executable(sim src/sim_main.cpp)
    target_link_libraries(sim PRIVATE pageforge_core)
endif()

# Index simulator CLI (./index_sim) — owned by Raja Hamza
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/src/index_sim_main.cpp" AND TARGET pageforge_core)
    add_executable(index_sim src/index_sim_main.cpp)
    target_link_libraries(index_sim PRIVATE pageforge_core)
endif()

# Unit tests with GoogleTest
if(BUILD_TESTS)
    include(CTest)
    enable_testing()

    set(TEST_CANDIDATE_SOURCES
        tests/test_sim_lru_lru2.cpp
        tests/test_arc_hash.cpp
        tests/test_clock_btree.cpp
    )

    set(TEST_SOURCES "")
    foreach(test_file ${TEST_CANDIDATE_SOURCES})
        if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${test_file}")
            list(APPEND TEST_SOURCES "${test_file}")
        endif()
    endforeach()

    if(TEST_SOURCES AND TARGET pageforge_core)
        find_package(GTest QUIET)
        if(NOT GTest_FOUND)
            include(FetchContent)
            FetchContent_Declare(
                googletest
                GIT_REPOSITORY https://github.com/google/googletest.git
                GIT_TAG v1.14.0
                GIT_SHALLOW TRUE
            )
            # For Windows: prevent overriding parent project's compiler/linker settings
            set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
            FetchContent_MakeAvailable(googletest)
        endif()

        add_executable(pageforge_tests ${TEST_SOURCES})
        target_link_libraries(pageforge_tests PRIVATE pageforge_core GTest::gtest_main)
        target_compile_definitions(pageforge_tests PRIVATE
            PROJECT_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
        )

        include(GoogleTest)
        gtest_discover_tests(pageforge_tests)
    endif()
endif()
