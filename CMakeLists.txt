
cmake_minimum_required(VERSION 3.16)
project(swe380 C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(.)

# All the skill evaluators, built once and shared by every program below.
add_library(skill_evaluators STATIC
        evaluations/shared/markdown_utils.cpp
        evaluations/completeness/completeness_evaluator.cpp
        evaluations/examples/example_evaluator.cpp
        evaluations/length/length_evaluator.cpp
        evaluations/readability/readability_evaluator.cpp
        evaluations/reuse/reuse_evaluator.cpp
        evaluations/change/change_evaluator.cpp
        evaluations/tools/tool_evaluator.cpp
        dependencies/sqlite3.c
)
target_include_directories(skill_evaluators PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

# Main program: survival analysis, or the test suite with  ./swe380 --test
add_executable(swe380
        main.cpp
        test/test.cpp
        test/check.cpp
        test/impl/change/change_test.cpp
        test/impl/completeness/completeness_test.cpp
        test/impl/examples/examples_test.cpp
        test/impl/length/length_test.cpp
        test/impl/readability/readability_test.cpp
        test/impl/reuse/reuse_test.cpp
        test/impl/tools/tool_test.cpp
)
target_link_libraries(swe380 PRIVATE skill_evaluators)

# RQ2: export length and example measurements for every skill
add_executable(quality_export tools/quality_export.cpp)
target_link_libraries(quality_export PRIVATE skill_evaluators)

# Issue #9: compare old and new versions of skills (see tools/fetch_skill_history.py)
add_executable(change_export tools/change_export.cpp
        test/impl/tools/tool_test.h
        test/impl/tools/tool_test.cpp)
target_link_libraries(change_export PRIVATE skill_evaluators)

# Tests:  ctest --test-dir build --output-on-failure
# They run from the repository folder so the reuse tests can find agent_skills_sample.db
# (without it, those tests are reported as skipped instead of failing).
include(CTest)
if(BUILD_TESTING)
        add_test(NAME all_tests
                COMMAND swe380 --test
                WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
endif()
