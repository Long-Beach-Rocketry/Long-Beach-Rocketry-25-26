find_package(Eigen3 QUIET)

if (NOT Eigen3_FOUND)
    message(STATUS "Skipping manager_test_bsp: Eigen3 was not found")
    return()
endif()

add_library(manager_test_bsp STATIC
    h723_board.cc
)

target_include_directories(manager_test_bsp PUBLIC
    .
    ..
)

target_link_libraries(manager_test_bsp PUBLIC
    driver
    core
    manager
)
