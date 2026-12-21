cmake_minimum_required(VERSION 3.16)
project(PageForgeLite VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(ENABLE_ASAN "Enable AddressSanitizer (Linux/macOS/Clang/GCC)" OFF)
option(BUILD_TESTS "Build unit and verification tests" ON)

# Compiler warnings
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wpedantic)
elseif(MSVC)
    add_compile_options(/W4)
endif()

# Avoid MinGW/UCRT64 libstdc++ DLL ABI mismatches on Windows
if(MINGW)
    add_link_options(-static-libgcc -static-libstdc++)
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

# Core library: buffer pool, trace reader, all 4 replacement policies, and both indexes
add_library(pageforge_core STATIC
    src/trace_reader.cpp
    src/buffer_pool.cpp
    src/lru_policy.cpp
    src/lru2_policy.cpp
    src/clock_policy.cpp
    src/arc_policy.cpp
    src/extendible_hash.cpp
    src/bplus_tree.cpp
)
target_include_directories(pageforge_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")

# Buffer pool simulator CLI (./sim)
add_executable(sim src/sim_main.cpp)
target_link_libraries(sim PRIVATE pageforge_core)

# Index simulator CLI (./index_sim)
add_executable(index_sim src/index_sim_main.cpp)
target_link_libraries(index_sim PRIVATE pageforge_core)

# Unit and integration tests
if(BUILD_TESTS)
    include(CTest)
    enable_testing()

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

    # GoogleTest suite (BufferPool, TraceReader, LRU, LRU-2, Clock, B+Tree, ARC integration)
    add_executable(pageforge_tests
        tests/test_sim_lru_lru2.cpp
        tests/test_clock_btree.cpp
    )
    target_link_libraries(pageforge_tests PRIVATE pageforge_core GTest::gtest_main)
    target_compile_definitions(pageforge_tests PRIVATE
        PROJECT_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
    )

    include(GoogleTest)
    gtest_discover_tests(pageforge_tests
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    )

    # Standalone assertion-based verification suite (ARC & Extendible Hash)
    add_executable(test_arc_hash tests/test_arc_hash.cpp)
    target_link_libraries(test_arc_hash PRIVATE pageforge_core)
    add_test(
        NAME ArcAndExtendibleHashTests
        COMMAND test_arc_hash
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    )
endif()
