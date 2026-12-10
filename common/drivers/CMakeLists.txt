if (TARGET_DEVICE MATCHES "^(STM32L4)[0-9]+")
    add_subdirectory(platform/stm32l4)
endif()

if (TARGET_DEVICE MATCHES "^(STM32H7)[0-9]+")
    add_subdirectory(platform/stm32h7)
endif()

add_subdirectory(utils)

add_library(driver INTERFACE)

target_include_directories(driver INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/bus
    ${CMAKE_CURRENT_SOURCE_DIR}/io 
    ${CMAKE_CURRENT_SOURCE_DIR}/checksum
    ${CMAKE_CURRENT_SOURCE_DIR}/time
    ${CMAKE_CURRENT_SOURCE_DIR}/clock
)

target_link_libraries(driver INTERFACE
    hal
    driver_utils
)