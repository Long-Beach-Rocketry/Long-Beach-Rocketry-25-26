find_package(Eigen3 QUIET)

if(NOT Eigen3_FOUND)
    message(STATUS "Skipping kalman_test: Eigen3 was not found")
    return()
endif()


add_library(kalman_bsp STATIC
    h723_board.cc
)

target_include_directories(kalman_bsp PUBLIC 
  .
  ../
  ${CMAKE_SOURCE_DIR}/common/core/periph/bno055
  ${CMAKE_SOURCE_DIR}/common/core/periph/ms561101ba03
  ${CMAKE_SOURCE_DIR}/common/drivers/utils
  ${CMAKE_SOURCE_DIR}/common/drivers/clock
  ${CMAKE_SOURCE_DIR}/common/core/math
)

target_link_libraries(kalman_bsp PUBLIC
  driver
  core
  Eigen3::Eigen
)

