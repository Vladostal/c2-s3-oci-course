cmake_minimum_required(VERSION 3.16)
project(c2_s3_oci_course LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(c2_s3_oci_course src/main.cpp src/config.cpp src/graph.cpp)

enable_testing()
foreach(test jobs serial limit cycle disconnected deadlock invalid error cancel stress)
    add_test(NAME ${test} COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/tests/check.sh"
             $<TARGET_FILE:c2_s3_oci_course> "${CMAKE_CURRENT_SOURCE_DIR}/examples" ${test})
    set_tests_properties(${test} PROPERTIES TIMEOUT 10)
endforeach()
