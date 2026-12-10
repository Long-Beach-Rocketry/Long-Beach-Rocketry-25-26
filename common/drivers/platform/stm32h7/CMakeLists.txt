add_library(hal STATIC
    st_gpio.cc
    st_i2c.cc
    st_pwm.cc
    st_usart.cc
    st_crc.cc
    st_spi.cc
    st_sysclk.cc
    st_timebase.cc
    st_rcc.cc
)

target_include_directories(hal PUBLIC
    .
    ${CMAKE_SOURCE_DIR}/common/core/utils
    #bus #why this? i dont think needed
)

target_link_libraries(hal PUBLIC
    st_h7_support
    core #i dont see why needed
)