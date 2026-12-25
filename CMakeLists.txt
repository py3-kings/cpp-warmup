cmake_minimum_required(VERSION 3.20)

project(ToolchainCheck LANGUAGES CXX)
find_package(Threads REQUIRED)

add_executable(
    toolchain_check
    labs/w01/toolchain.cpp
)

target_compile_features(
    toolchain_check
    PRIVATE
    cxx_std_17
)

enable_testing()

add_test(
    NAME toolchain_check
    COMMAND toolchain_check
)

add_executable(
    lifetime
    labs/w01/lifetime.cpp
)

target_compile_features(
   lifetime
   PRIVATE
   cxx_std_17
)

add_test(
    NAME lifetime
    COMMAND lifetime
)

# W2: STL word counter
add_executable(
    w2_word_count
    labs/w02/word_count.cpp
)

target_compile_features(
    w2_word_count
    PRIVATE
    cxx_std_17
)
# W2: normal word count test
add_test(
    NAME w2_word_count_normal
    COMMAND w2_word_count
            "${CMAKE_SOURCE_DIR}/data/words.txt"
)

set_tests_properties(
    w2_word_count_normal
    PROPERTIES
    TIMEOUT 15
)

# W2: exact output verification
add_test(
    NAME w2_word_count_normal_exact
    COMMAND bash
        "${CMAKE_SOURCE_DIR}/tests/w02/check_normal.sh"
        "$<TARGET_FILE:w2_word_count>"
        "${CMAKE_SOURCE_DIR}/data/words.txt"
        "${CMAKE_SOURCE_DIR}/tests/w02/normal.expected"
)

set_tests_properties(
    w2_word_count_normal_exact
    PROPERTIES
    TIMEOUT 15
)

# W2: empty file exact output test
add_test(
    NAME w2_word_count_empty_exact
    COMMAND bash
        "${CMAKE_SOURCE_DIR}/tests/w02/check_normal.sh"
        "$<TARGET_FILE:w2_word_count>"
        "${CMAKE_SOURCE_DIR}/data/w2-cpp-1-empty.txt"
        "${CMAKE_SOURCE_DIR}/tests/w02/empty.expected"
)

set_tests_properties(
    w2_word_count_empty_exact
    PROPERTIES
    TIMEOUT 15
)

# W2: missing file error test
add_test(
    NAME w2_word_count_missing
    COMMAND bash
        "${CMAKE_SOURCE_DIR}/tests/w02/check_missing.sh"
        "$<TARGET_FILE:w2_word_count>"
        "${CMAKE_SOURCE_DIR}/data/w2-cpp-1-nonexistent.txt"
)

set_tests_properties(
    w2_word_count_missing
    PROPERTIES
    TIMEOUT 20
)

# W2: case normalization exact output test
add_test(
    NAME w2_word_count_case_exact
    COMMAND bash
        "${CMAKE_SOURCE_DIR}/tests/w02/check_normal.sh"
        "$<TARGET_FILE:w2_word_count>"
        "${CMAKE_SOURCE_DIR}/data/w2-cpp-1-case.txt"
        "${CMAKE_SOURCE_DIR}/tests/w02/case.expected"
)

set_tests_properties(
    w2_word_count_case_exact
    PROPERTIES
    TIMEOUT 15
)

# W2-C++-2: smart pointer experiments
add_executable(
    w2_smart_pointer
    labs/w02/smart_pointer.cpp
)

target_compile_features(
    w2_smart_pointer
    PRIVATE cxx_std_17
)

# W2-C++-2: independent FileGuard variant
add_executable(
    w2_file_guard_variant
    labs/w02/file_guard_variant.cpp
)

target_compile_features(
    w2_file_guard_variant
    PRIVATE cxx_std_17
)

# Runtime file paths are relative to the build directory.
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/artifacts")

add_test(
    NAME w2_cpp_2_smart_pointer
    COMMAND $<TARGET_FILE:w2_smart_pointer>
)

add_test(
    NAME w2_cpp_2_file_guard_variant
    COMMAND $<TARGET_FILE:w2_file_guard_variant>
)

set_tests_properties(
    w2_cpp_2_smart_pointer
    w2_cpp_2_file_guard_variant
    PROPERTIES
    TIMEOUT 15
)


# W2-C++-3: movable file ownership experiment
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/artifacts")

add_executable(
    w2_movable_file
    labs/w02/movable_file.cpp
)

target_compile_features(
    w2_movable_file
    PRIVATE cxx_std_17
)

add_test(
    NAME w2_cpp_3_movable_file
    COMMAND $<TARGET_FILE:w2_movable_file>
)

set_tests_properties(
    w2_cpp_3_movable_file
    PROPERTIES
    TIMEOUT 15
)

# W2-C++-4: exception-path resource ownership tests
add_executable(
    w2_resource_cases
    tests/resource_cases.cpp
)

target_compile_features(
    w2_resource_cases
    PRIVATE
    cxx_std_17
)

add_test(
    NAME w2_cpp_4_resource_cases
    COMMAND $<TARGET_FILE:w2_resource_cases>
)

set_tests_properties(
    w2_cpp_4_resource_cases
    PROPERTIES
    TIMEOUT 15
    WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
)

# W3-C++-1: mutex and thread experiment
add_executable(
    w3_counter
    labs/w03/counter.cpp
)

target_compile_features(
    w3_counter
    PRIVATE
    cxx_std_17
)

target_link_libraries(
    w3_counter
    PRIVATE
    Threads::Threads
)

add_test(
    NAME w3_cpp_1_counter
    COMMAND $<TARGET_FILE:w3_counter>
)

set_tests_properties(
    w3_cpp_1_counter
    PROPERTIES
    TIMEOUT 15
)


# W3-C++-2: bounded blocking queue

add_executable(
    w3_queue_test
    labs/w03/queue_test.cpp
)

target_compile_features(
    w3_queue_test
    PRIVATE
    cxx_std_17
)

target_include_directories(
    w3_queue_test
    PRIVATE
    "${CMAKE_SOURCE_DIR}/include"
)

target_link_libraries(
    w3_queue_test
    PRIVATE
    Threads::Threads
)

add_test(
    NAME w3_cpp_2_bounded_queue
    COMMAND $<TARGET_FILE:w3_queue_test>;
)

set_tests_properties(
    w3_cpp_2_bounded_queue
    PROPERTIES
    TIMEOUT 30
)


# W3-C++-3: bounded queue stop and wakeup tests

add_executable(
    w3_queue_stop_test
    labs/w03/queue_stop_test.cpp
)

target_compile_features(
    w3_queue_stop_test
    PRIVATE
    cxx_std_17
)

target_include_directories(
    w3_queue_stop_test
    PRIVATE
    "${CMAKE_SOURCE_DIR}/include"
)

target_link_libraries(
    w3_queue_stop_test
    PRIVATE
    Threads::Threads
)

add_test(
    NAME w3_cpp_3_queue_stop
    COMMAND $<TARGET_FILE:w3_queue_stop_test>
)

set_tests_properties(
    w3_cpp_3_queue_stop
    PROPERTIES
    TIMEOUT 10
)

# W3-C++-4: multi-producer multi-consumer stress test

add_executable(
    w3_queue_stress
    labs/w03/queue_stress.cpp
)

target_compile_features(
    w3_queue_stress
    PRIVATE
    cxx_std_17
)

target_include_directories(
    w3_queue_stress
    PRIVATE
    "${CMAKE_SOURCE_DIR}/include"
)

target_link_libraries(
    w3_queue_stress
    PRIVATE
    Threads::Threads
)

set_target_properties(
    w3_queue_stress
    PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/artifacts"
)

add_test(
    NAME w3_cpp_4_queue_stress
    COMMAND $<TARGET_FILE:w3_queue_stress>
)

set_tests_properties(
    w3_cpp_4_queue_stress
    PROPERTIES
    TIMEOUT 15
)

# W4-C++-2: time base conversion experiment
add_executable(
    w4_timebase
    labs/w04/timebase.cpp
)

target_compile_features(
    w4_timebase
    PRIVATE
    cxx_std_17
)

add_test(
    NAME w4_cpp_2_timebase
    COMMAND $<TARGET_FILE:w4_timebase>
)

set_tests_properties(
    w4_cpp_2_timebase
    PROPERTIES
    TIMEOUT 15
)
